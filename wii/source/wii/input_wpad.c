#include "input_wpad.h"
#include <math.h>
#include <string.h>

_Static_assert(INPUT_A==WPAD_BUTTON_A && INPUT_B==WPAD_BUTTON_B &&
               INPUT_ONE==WPAD_BUTTON_1 && INPUT_TWO==WPAD_BUTTON_2 &&
               INPUT_HOME==WPAD_BUTTON_HOME && INPUT_MINUS==WPAD_BUTTON_MINUS &&
               INPUT_PLUS==WPAD_BUTTON_PLUS && INPUT_LEFT==WPAD_BUTTON_LEFT &&
               INPUT_RIGHT==WPAD_BUTTON_RIGHT && INPUT_UP==WPAD_BUTTON_UP &&
               INPUT_DOWN==WPAD_BUTTON_DOWN, "WPAD button map changed");

/* libogc's synchronous ReadPending callback has no user context. */
static InputWpad *polling_wpad;

static void collect_report(int32_t ch, const WPADData *report) {
    InputWpad *w=polling_wpad;
    unsigned n=w->batch_count[ch];
    if (n<INPUT_WPAD_EVENTS) {
        w->batch[ch][n]=*report;
        w->batch_count[ch]=n+1;
    }
}

int input_wpad_init(InputWpad *w, Input *input, InputWpadTraceSink trace, void *user) {
    memset(w,0,sizeof(*w));
    w->input=input; w->trace=trace; w->trace_user=user;
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch)
        for (unsigned axis=0;axis<3;++axis) w->raw_high[ch][axis]=1023;
    return WPAD_Init();
}
bool input_wpad_set_rails(InputWpad *w, unsigned ch, const uint16_t lo[3], const uint16_t hi[3]) {
    if (ch>=INPUT_CHANNELS) return false;
    for (unsigned a=0;a<3;++a) if (hi[a]<=lo[a]+4 || hi[a]>1023) return false;
    memcpy(w->raw_low[ch],lo,sizeof(w->raw_low[ch]));
    memcpy(w->raw_high[ch],hi,sizeof(w->raw_high[ch]));
    if (ch==w->input->channels[w->input->active_slot]) swing_cancel(&w->input->detector,true);
    return true;
}
static int register_channel(InputWpad *w, unsigned ch) {
    /* ACC mode requests a continuous stream of buttons and accelerometer reports. */
    int rc=WPAD_SetDataFormat((int)ch,WPAD_FMT_BTNS_ACC);
    if (rc<0) return rc;
    rc=WPAD_SetIdleThresholds((int)ch,WPAD_THRESH_ANY,WPAD_THRESH_IGNORE,WPAD_THRESH_ANY,
                            WPAD_THRESH_IGNORE,WPAD_THRESH_IGNORE,WPAD_THRESH_IGNORE);
    if (rc<0) return rc;
    return WPAD_SetEventBufs((int)ch,w->events[ch],INPUT_WPAD_EVENTS);
}
static void lost_channel(InputWpad *w, unsigned ch) {
    /* WPAD_Data can retain the last session's buttons and acceleration. Once
     * a registered channel drops, require a fresh queued report on rejoin. */
    if (w->registered[ch]) w->snapshot_suppressed[ch]=true;
    w->registered[ch]=w->have_sample[ch]=false;
    w->batch_count[ch]=0;
    w->latest[ch]=(InputSample){0};
}
static void feed_report(InputWpad *w, unsigned ch, WPADData *d, unsigned n, unsigned drops,
                        uint64_t sample_ms, uint64_t now) {
    Input *i=w->input;
    InputSample sample={0};
    sample.motion.ms=sample_ms;
    sample.motion.g=(SwingVector){d->gforce.x,d->gforce.y,d->gforce.z};
    bool clean=d->err==WPAD_ERR_NONE;
    /* Honor an explicit data_present mask. If the mask is empty (some ScanPads
     * snapshots), accept accel when g-force or raw axes are actually filled. */
    if (d->data_present)
        sample.motion.accel_valid=clean && (d->data_present&WPAD_DATA_ACCEL)!=0;
    else
        sample.motion.accel_valid=clean && (d->gforce.x!=0 || d->gforce.y!=0 ||
            d->gforce.z!=0 || d->accel.x || d->accel.y || d->accel.z);
    sample.buttons_valid=clean;
    sample.buttons=d->btns_h;
    sample.motion.b=(sample.buttons&INPUT_B)!=0;
    sample.motion.dropped=n==0 ? drops : 0;
    const uint16_t raw[]={d->accel.x,d->accel.y,d->accel.z};
    for (unsigned a=0;a<3;++a)
        if (raw[a]<=w->raw_low[ch][a]+2 || raw[a]>=w->raw_high[ch][a]-2)
            sample.motion.clipped=true;
    w->latest[ch]=sample;
    InputSample controls=sample;
    if (w->button_filter)
        controls.buttons&=~(w->button_filter(ch,&sample)&~INPUT_B);
    input_feed(i,ch,&controls);
    if (w->trace) {
        InputWpadTrace row={ch,n,i->active_slot,now,sample.motion.ms,
            sample.motion.dropped,true,d,&sample,&i->detector};
        w->trace(w->trace_user,&row);
    }
}
void input_wpad_poll(InputWpad *w, uint64_t now) {
    Input *i=w->input;
    unsigned dropped[INPUT_CHANNELS]={0};
    bool snapshot[INPUT_CHANNELS]={0};
    polling_wpad=w;
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch) {
        int rc=WPAD_Probe((int)ch,NULL);
        w->status[ch]=rc;
        if (rc<0) { lost_channel(w,ch); continue; }
        if (!w->registered[ch]) {
            rc=register_channel(w,ch);
            w->status[ch]=rc;
            if (rc<0) { lost_channel(w,ch); continue; }
            w->registered[ch]=true;
        }

        /* ScanPads is ReadPending with a null callback. It already drains the
         * queue and coalesces button edges. Read each report before coalescing
         * so the B state and acceleration stay paired. */
        w->batch_count[ch]=0;
        rc=WPAD_ReadPending((int)ch,collect_report);
        if (rc<0) { w->status[ch]=rc; lost_channel(w,ch); continue; }
        if (w->batch_count[ch]) w->snapshot_suppressed[ch]=true;
        else if (!w->snapshot_suppressed[ch]) {
            const WPADData *cur=WPAD_Data((int)ch);
            if (cur && cur->err==WPAD_ERR_NONE && cur->data_present) {
                w->batch[ch][0]=*cur;
                w->batch_count[ch]=1;
                snapshot[ch]=true;
            }
        }
        int drops=WPAD_DroppedEvents((int)ch);
        if (drops<0) { w->status[ch]=drops; lost_channel(w,ch); continue; }
        dropped[ch]=(unsigned)drops;
    }
    polling_wpad=NULL;

    /* Cancel an in-progress swing before feeding any release from this poll,
     * even if the disconnected Wiimote has a higher channel number. */
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch)
        if (!w->registered[ch]) input_connection(i,ch,false);
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch) {
        if (!w->registered[ch]) continue;
        if (i->disconnect_pause && !i->connected[ch]) {
            /* A replacement on a new channel also needs a report from its current session. */
            w->snapshot_suppressed[ch]=true;
            if (snapshot[ch]) w->batch_count[ch]=0;
        }
        input_connection(i,ch,true);
    }
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch) {
        if (!w->registered[ch]) continue;

        /* WPAD reports arrive without timestamps. Partition the observed
         * interval across the batch instead of subtracting a fixed 10 ms per
         * report from the end of a ~17 ms video frame. After a stall, place
         * the batch at no more than SWING_GAP_MS spacing ending now, so the
         * detector sees the real hole (it bridges or restarts as needed).
         * 0.1.3: no batch is ever rejected and a late or missing report never
         * cancels the swing; real Wiimotes via a DolphinBar are bursty. */
        unsigned count=w->batch_count[ch];
        w->dropped[ch]+=dropped[ch];
        w->reports[ch]+=count;
        uint64_t nominal=(uint64_t)count*INPUT_WPAD_REPORT_MS;
        uint64_t start=now>=nominal ? now-nominal : 0;
        if (w->have_sample[ch]) start=w->last_sample_ms[ch];
        uint64_t span=(uint64_t)count*SWING_GAP_MS;
        if (count && now>start+span) start=now-span;
        uint64_t elapsed=now>start ? now-start : 0;
        if (!count && w->have_sample[ch] && now-w->last_sample_ms[ch]>SWING_GAP_MS) {
            ++w->empty_polls[ch];
            w->latest[ch].motion.accel_valid=false;
            w->latest[ch].buttons_valid=false;
        }
        for (unsigned n=0;n<count;++n)
            feed_report(w,ch,&w->batch[ch][n],n,dropped[ch],start+(n+1)*elapsed/count,now);
        if (count) {
            w->have_sample[ch]=true;
            w->last_sample_ms[ch]=now;
        }
    }
}
