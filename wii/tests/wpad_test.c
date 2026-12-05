#include "../source/wii/input_wpad.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "bowling_trace.h"

typedef struct {
    bool connected;
    WPADData queue[128], snapshot;
    unsigned count, read, registrations, drops, drains, probes;
    int fail_stage, format;
    WPADData *registered_buffer;
} FakeRemote;
static unsigned throws;
static bool scan_consumes;
static SwingResult shot;
static InputEvent last_event;
static FakeRemote remotes[INPUT_CHANNELS];
static unsigned tests, traced, pauses, joins;
static uint64_t trace_ms[512];
static InputWpadTrace last_trace;
static InputSample last_sample;
static int init_status;

int32_t WPAD_Init(void) { return init_status; }
int32_t WPAD_Probe(int32_t ch, uint32_t *type) {
    assert(ch>=0 && ch<INPUT_CHANNELS); if (type) *type=0;
    ++remotes[ch].probes;
    return remotes[ch].connected ? 0 : WPAD_ERR_NO_CONTROLLER;
}
int32_t WPAD_SetDataFormat(int32_t ch, int32_t format) {
    assert(format==WPAD_FMT_BTNS_ACC);
    remotes[ch].format=format;
    return remotes[ch].fail_stage==1 ? -3 : 0;
}
/* In libogc 3.2.1 ScanPads is ReadPending(ALL, NULL). Its drain
 * runs the callback before coalescing the frame-level held state. */
int32_t WPAD_ReadPending(int32_t ch, void (*callback)(int32_t, const WPADData *)) {
    FakeRemote *r=&remotes[ch];
    ++r->drains;
    unsigned count=0;
    uint32_t held=r->snapshot.btns_h, previous=held, edges=0;
    int32_t rc;
    while ((rc=WPAD_ReadEvent(ch,&r->snapshot))>=0) {
        if (callback) callback(ch,&r->snapshot);
        uint32_t current=r->snapshot.btns_h;
        uint32_t changed=(current^previous)&~edges;
        held=(held&~changed)|(current&changed);
        edges|=changed;
        previous=current;
        ++count;
    }
    r->snapshot.btns_h=held;
    return rc==WPAD_ERR_QUEUE_EMPTY ? (int32_t)count : rc;
}
int32_t WPAD_ScanPads(void) {
    for (int ch=0;ch<INPUT_CHANNELS;++ch) {
        if (scan_consumes && remotes[ch].connected) WPAD_ReadPending(ch,NULL);
    }
    return 0;
}
WPADData *WPAD_Data(int ch) {
    assert(ch>=0 && ch<INPUT_CHANNELS);
    return remotes[ch].connected ? &remotes[ch].snapshot : NULL;
}
uint32_t WPAD_ButtonsHeld(int ch) {
    assert(ch>=0 && ch<INPUT_CHANNELS);
    return remotes[ch].snapshot.btns_h;
}
int32_t WPAD_SetIdleThresholds(int32_t ch, int32_t btn, int32_t ir, int32_t acc,
                               int32_t js, int32_t wb, int32_t mp) {
    assert(btn==0 && ir==-1 && acc==0 && js==-1 && wb==-1 && mp==-1);
    return remotes[ch].fail_stage==3 ? -3 : 0;
}
int32_t WPAD_SetEventBufs(int32_t ch, WPADData *buf, uint32_t count) {
    assert(count==64 && buf);
    if (remotes[ch].fail_stage==4) return -3;
    remotes[ch].registered_buffer=buf; ++remotes[ch].registrations;
    remotes[ch].read=remotes[ch].count=0; /* WPAD_SetEventBufs resets the queue. */
    return 0;
}
int32_t WPAD_ReadEvent(int32_t ch, WPADData *data) {
    FakeRemote *r=&remotes[ch];
    if (r->fail_stage==5) return WPAD_ERR_TRANSFER;
    if (r->read==r->count) return WPAD_ERR_QUEUE_EMPTY;
    *data=r->queue[r->read++]; return 0;
}
int32_t WPAD_DroppedEvents(int32_t ch) {
    if (remotes[ch].fail_stage==6) return WPAD_ERR_TRANSFER;
    unsigned n=remotes[ch].drops; remotes[ch].drops=0; return (int32_t)n;
}
static void event(void *user, const InputEvent *e) {
    (void)user;
    last_event=*e;
    if (e->action==INPUT_CONNECT_REMOTE) ++pauses;
    if (e->action==INPUT_WIIMOTE_JOINED) ++joins;
    if (e->action==INPUT_THROW) { ++throws; shot=e->toss; }
}
static void trace(void *user, const InputWpadTrace *row) {
    (void)user;
    assert(row->raw && row->sample && row->detector && row->timestamp_estimated);
    assert(traced<512); trace_ms[traced++]=row->estimated_ms;
    last_trace=*row; last_trace.raw=NULL; last_trace.sample=NULL; last_trace.detector=NULL;
    last_sample=*row->sample;
}
static void setup_connected(Input *i, InputWpad *w, unsigned mask) {
    memset(remotes,0,sizeof(remotes));
    last_event=(InputEvent){0};
    traced=pauses=throws=joins=0; scan_consumes=false; init_status=0;
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch) {
        remotes[ch].connected=(mask & (1u<<ch))!=0;
        remotes[ch].snapshot.err=WPAD_ERR_NO_CONTROLLER;
    }
    input_init(i,event,NULL); assert(input_wpad_init(w,i,trace,NULL)==0);
    input_wpad_poll(w,1000);
}
static void setup(Input *i, InputWpad *w, bool two) {
    setup_connected(i,w,two ? 3 : 1);
    if (two) assert(input_start_two_player(i,false));
    else input_start_match(i);
}
static void queue(unsigned ch, unsigned count, uint32_t buttons) {
    FakeRemote *r=&remotes[ch]; r->count=count; r->read=0;
    for (unsigned n=0;n<count;++n) r->queue[n]=(WPADData){
        .data_present=WPAD_DATA_BUTTONS|WPAD_DATA_ACCEL,.btns_h=buttons,
        .accel={500,500,700},.gforce={0,0,1}};
}
static void both_channels_drained_in_order(void) {
    Input i; InputWpad w; setup(&i,&w,true);
    assert(remotes[0].registered_buffer==w.events[0] && remotes[1].registered_buffer==w.events[1]);
    queue(0,2,0); queue(1,2,0); input_wpad_poll(&w,1020);
    assert(traced==4 && remotes[0].read==2 && remotes[1].read==2);
    assert(trace_ms[0]==1010 && trace_ms[1]==1020 && trace_ms[2]==1010 && trace_ms[3]==1020);
    assert(w.reports[0]==2 && w.reports[1]==2);
    assert(!i.b_held[0] && !i.b_held[1]);
    assert(remotes[0].drains==2 && remotes[1].drains==2 && remotes[0].format==WPAD_FMT_BTNS_ACC);
}
static void probes_all_channels_and_selects_second_wiimote(void) {
    Input i; InputWpad w;
    setup_connected(&i,&w,1);
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch) assert(remotes[ch].probes==1);
    assert(!input_has_second(&i) && !input_start_two_player(&i,false));

    for (unsigned second=1;second<INPUT_CHANNELS;++second) {
        setup_connected(&i,&w,1u | (1u<<second));
        assert(remotes[second].registered_buffer==w.events[second]);
        assert(input_has_second(&i) && input_start_two_player(&i,false));
        assert(i.channels[0]==0 && i.channels[1]==second);
        input_next_turn(&i,1);
        queue(second,1,0); input_wpad_poll(&w,1010);
        queue(second,1,INPUT_B); input_wpad_poll(&w,1020);
        assert(swing_armed(&i.detector));
    }

    setup_connected(&i,&w,(1u<<INPUT_CHANNELS)-1u);
    assert(input_start_two_player(&i,false));
    assert(i.channels[0]==0 && i.channels[1]==1);
}
static void reconnect_registers_persistent_buffer(void) {
    Input i; InputWpad w; setup(&i,&w,true); input_next_turn(&i,1);
    i.detector.phase=SWING_GRIP;
    remotes[1].connected=false; input_wpad_poll(&w,1010);
    assert(pauses==1 && i.paused && !swing_armed(&i.detector) && !w.registered[1]);
    remotes[1].connected=true; input_wpad_poll(&w,1020);
    assert(remotes[1].registrations==2 && remotes[1].registered_buffer==w.events[1]);
    assert(!input_resume(&i));
    queue(1,1,INPUT_B); input_wpad_poll(&w,1030); assert(!input_resume(&i));
    queue(1,1,0); input_wpad_poll(&w,1040); assert(input_resume(&i));
}
static void check_registration_and_read_errors(void) {
    const int failures[]={1,3,4,5,6};
    for (unsigned n=0;n<sizeof(failures)/sizeof(failures[0]);++n) {
        int failure=failures[n];
        Input i; InputWpad w; setup(&i,&w,false);
        w.registered[0]=false; remotes[0].fail_stage=failure; input_wpad_poll(&w,1010);
        assert(w.status[0]==WPAD_ERR_TRANSFER && !w.registered[0] && !i.connected[0]);
    }
    Input i; InputWpad w; input_init(&i,NULL,NULL); init_status=-2;
    assert(input_wpad_init(&w,&i,NULL,NULL)==-2); init_status=0;
}
/* 0.1.3: dropped reports are counted, and the batch is still fed: the grip survives. */
static void dropped_events_are_counts_not_cumulative(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    queue(0,1,0); input_wpad_poll(&w,1010);
    queue(0,2,INPUT_B); remotes[0].drops=3; input_wpad_poll(&w,1020);
    assert(traced==3 && w.dropped[0]==3 && swing_armed(&i.detector));
    queue(0,1,INPUT_B); input_wpad_poll(&w,1030);
    assert(w.dropped[0]==3 && swing_armed(&i.detector));
}
static void stall_and_packet_gap_keep_grip(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    queue(0,1,0); input_wpad_poll(&w,1005);
    queue(0,1,INPUT_B); input_wpad_poll(&w,1010); assert(swing_armed(&i.detector));
    queue(0,1,INPUT_B); input_wpad_poll(&w,1050);
    assert(swing_armed(&i.detector) && trace_ms[traced-1]==1050);
    queue(0,0,0); input_wpad_poll(&w,1080); input_wpad_poll(&w,1110);
    assert(swing_armed(&i.detector) && w.empty_polls[0]==2);
    queue(0,1,0); input_wpad_poll(&w,1120); /* B up ends the stationary grip. */
    assert(throws==0 && i.detector.phase==SWING_READY);
}
static void invalid_data_and_clipping_flags(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    const uint16_t lo[]={10,20,30}, hi[]={900,910,920};
    assert(input_wpad_set_rails(&w,0,lo,hi));
    assert(input_wpad_set_rails(&w,3,lo,hi));
    assert(!input_wpad_set_rails(&w,INPUT_CHANNELS,lo,hi));
    queue(0,1,0); input_wpad_poll(&w,1005); /* new rails: B must be seen up before a grip */
    queue(0,1,INPUT_B); remotes[0].queue[0].accel.x=899;
    input_wpad_poll(&w,1010); assert(last_sample.motion.clipped);
    assert(swing_armed(&i.detector));
    queue(0,1,0); remotes[0].queue[0].data_present=WPAD_DATA_BUTTONS;
    input_wpad_poll(&w,1020);
    /* A buttons-only B-up still cancels the stationary grip. */
    assert(!last_sample.motion.accel_valid && !swing_armed(&i.detector) && throws==0 && i.detector.phase==SWING_READY);
    queue(0,1,INPUT_A); remotes[0].queue[0].err=WPAD_ERR_TRANSFER;
    input_wpad_poll(&w,1030); assert(!last_sample.buttons_valid && !i.slots[0].sticky);
}
static void batched_reports_fit_poll_window_and_full_buffer_is_fed(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    queue(0,1,0); input_wpad_poll(&w,1010);
    queue(0,3,INPUT_B); input_wpad_poll(&w,1020);
    assert(trace_ms[1]==1013 && trace_ms[2]==1016 && trace_ms[3]==1020);
    queue(0,4,INPUT_B); input_wpad_poll(&w,1060);
    assert(trace_ms[4]==1030 && trace_ms[7]==1060);
    /* After a stall the batch keeps at most SWING_GAP_MS spacing, ending now. */
    queue(0,2,INPUT_B); input_wpad_poll(&w,1400);
    assert(trace_ms[8]==1375 && trace_ms[9]==1400 && swing_armed(&i.detector));
    /* A full 64-report buffer is fed, not rejected. */
    setup(&i,&w,false); queue(0,1,0); input_wpad_poll(&w,1010);
    queue(0,64,INPUT_B); input_wpad_poll(&w,1020);
    assert(traced==65 && swing_armed(&i.detector));
}

static void snapshot_fallback_accepts_buttons_without_accel(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    input_set_context(&i,INPUT_MENU);
    /* With an empty queue, an available frame snapshot can still deliver A. */
    remotes[0].snapshot=(WPADData){.err=WPAD_ERR_NONE,
        .data_present=WPAD_DATA_BUTTONS,.btns_h=INPUT_A};
    unsigned before=traced;
    input_wpad_poll(&w,1010);
    assert(traced==before+1 && last_sample.buttons_valid && last_sample.buttons==INPUT_A);
    assert(!w.snapshot_suppressed[0] && !last_sample.motion.accel_valid);
}
static void event_path_does_not_replay_stale_snapshot(void) {
    /* Once ReadEvent works, an empty queue is a gap, not a WPAD_Data replay. */
    Input i; InputWpad w; setup(&i,&w,false);
    queue(0,1,INPUT_B); remotes[0].snapshot=remotes[0].queue[0];
    input_wpad_poll(&w,1010);
    assert(w.snapshot_suppressed[0] && last_sample.buttons==INPUT_B);
    unsigned before=traced;
    input_wpad_poll(&w,1020);
    assert(traced==before);
}
static void reconnect_does_not_replay_snapshot_only_channel(void) {
    Input i; InputWpad w; setup(&i,&w,true);
    remotes[1].snapshot=(WPADData){.err=WPAD_ERR_NONE,
        .data_present=WPAD_DATA_BUTTONS,.btns_h=0};
    queue(0,1,0);
    input_wpad_poll(&w,1010);
    assert(!w.snapshot_suppressed[1] && w.latest[1].buttons_valid);

    remotes[1].connected=false;
    input_wpad_poll(&w,1020);
    unsigned before=traced;
    remotes[1].connected=true;
    input_wpad_poll(&w,1030);
    assert(w.snapshot_suppressed[1] && !w.latest[1].buttons_valid);
    assert(traced==before && !input_resume(&i));
    queue(1,1,0); input_wpad_poll(&w,1040);
    assert(input_resume(&i));
}
/* libogc provides raw counts and calculates gforce from those same counts. */
static WPADData accel_report(SwingVector g, uint32_t buttons, uint32_t *seed) {
    uint16_t x=seed ? bowling_raw_axis(g.x,false,seed) : lround(512+104*g.x);
    uint16_t y=seed ? bowling_raw_axis(g.y,true,seed) : (lround(512+104*g.y)&~1L);
    uint16_t z=seed ? bowling_raw_axis(g.z,true,seed) : (lround(512+104*g.z)&~1L);
    return (WPADData){.data_present=WPAD_DATA_BUTTONS|WPAD_DATA_ACCEL,
        .btns_h=buttons,.accel={x,y,z},
        .gforce={(x-512.f)/104.f,(y-512.f)/104.f,(z-512.f)/104.f}};
}

static WPADData bowling_report(const BowlingTrace *trace, double s, uint32_t *seed) {
    return accel_report(bowling_force(trace,s),bowling_button(trace,s) ? INPUT_B : 0,seed);
}

static void play_stroke(InputWpad *w, unsigned ch, uint64_t start, const BowlingTrace *stroke) {
    uint32_t seed=7;
    for (unsigned ms=10;ms<=2100;ms+=10) {
        queue(ch,1,0);
        remotes[ch].queue[0]=bowling_report(stroke,ms/1000.0,&seed);
        input_wpad_poll(w,start+ms);
        if (ch!=w->input->channels[w->input->active_slot])
            assert(w->input->detector.phase==SWING_READY);
    }
}

static void two_player_turns_and_handedness(void) {
    Input i; InputWpad w; setup_connected(&i,&w,(1u<<2)|(1u<<3));
    assert(input_start_two_player(&i,false));
    w.trace=NULL;
    SwingProfile left=swing_default_profile(); left.left_handed=true;
    assert(input_set_profile(&i,1,left));
    BowlingTrace stroke=bowling_trace(); stroke.twist_deg=40; stroke.lateral_g=.08;

    play_stroke(&w,3,1000,&stroke);
    assert(!throws);
    play_stroke(&w,2,3100,&stroke);
    assert(throws==1 && last_event.slot==0 && last_event.channel==2);
    SwingResult right_shot=shot;
    assert(fabs(right_shot.spin)>.01);

    input_next_turn(&i,1);
    play_stroke(&w,2,5200,&stroke);
    assert(throws==1);
    play_stroke(&w,3,7300,&stroke);
    assert(throws==2 && last_event.slot==1 && last_event.channel==3);
    assert(fabs(shot.spin+right_shot.spin)<1e-9 && fabs(shot.aim-right_shot.aim)<1e-9);
    assert(fabs(shot.power-right_shot.power)<1e-9);
}

static void single_player_uses_only_the_first_connected_wiimote(void) {
    Input i; InputWpad w; setup_connected(&i,&w,(1u<<2)|(1u<<3));
    input_start_match(&i);
    w.trace=NULL;
    BowlingTrace stroke=bowling_trace();
    play_stroke(&w,3,1000,&stroke);
    assert(!throws && !pauses && !joins);
    remotes[3].connected=false;
    input_wpad_poll(&w,3110);
    assert(!pauses);
    play_stroke(&w,2,3110,&stroke);
    assert(throws==1 && last_event.slot==0 && last_event.channel==2);
}

static void second_remote_menus_and_calibration(void) {
    Input i; InputWpad w; setup_connected(&i,&w,1u|(1u<<2));
    assert(input_start_two_player(&i,false));
    input_set_context(&i,INPUT_MENU);
    queue(2,1,INPUT_DOWN); input_wpad_poll(&w,1010);
    assert(last_event.action==INPUT_NAV_DOWN && last_event.slot==1 && last_event.channel==2);
    assert(input_focus_hand(&i,1));
    queue(0,1,INPUT_LEFT); input_wpad_poll(&w,1020);
    assert(!i.slots[1].profile.left_handed);
    queue(2,1,INPUT_LEFT); input_wpad_poll(&w,1030);
    assert(last_event.action==INPUT_PROFILE_CHANGED && last_event.slot==1 && last_event.channel==2);
    assert(i.slots[1].profile.left_handed && !i.slots[0].profile.left_handed);
    queue(2,1,INPUT_A); input_wpad_poll(&w,1040);
    assert(last_event.action==INPUT_CONFIRM && last_event.slot==1 && last_event.channel==2);

    input_next_turn(&i,1); input_set_context(&i,INPUT_PLAY); input_begin_calibration(&i);
    BowlingTrace stroke=bowling_trace(); stroke.forward_s=.65;
    play_stroke(&w,0,1040,&stroke);
    assert(!throws && i.calibration.count==0);
    play_stroke(&w,2,3140,&stroke);
    assert(!throws && i.calibration.count==1);
    assert(last_event.action==INPUT_CAL_MORE && last_event.slot==1 && last_event.channel==2);
}

static void late_join_waits_for_the_next_p2_turn(void) {
    Input i; InputWpad w; setup_connected(&i,&w,1);
    assert(input_start_two_player(&i,true));
    input_next_turn(&i,1);
    queue(0,1,0); input_wpad_poll(&w,1010);
    queue(0,1,INPUT_B); input_wpad_poll(&w,1020);
    assert(i.channels[1]==0 && swing_armed(&i.detector));
    remotes[3].connected=true;
    input_wpad_poll(&w,1030);
    queue(3,1,0); input_wpad_poll(&w,1040);
    assert(i.channels[1]==0 && swing_armed(&i.detector) && !joins && !pauses);
    input_next_turn(&i,0);
    assert(i.channels[1]==0 && !joins);
    input_next_turn(&i,1);
    assert(i.channels[1]==3 && joins==1 && !pauses);
    assert(last_event.action==INPUT_WIIMOTE_JOINED && last_event.slot==1 && last_event.channel==3);
}

static void reconnect_either_player_on_same_or_different_channel(void) {
    for (unsigned slot=0;slot<2;++slot) {
        for (unsigned moved=0;moved<2;++moved) {
            Input i; InputWpad w; setup(&i,&w,true);
            input_next_turn(&i,slot);
            queue(slot,1,0); input_wpad_poll(&w,1010);
            queue(slot,1,INPUT_B); input_wpad_poll(&w,1020);
            assert(swing_armed(&i.detector));

            remotes[slot].connected=false;
            input_wpad_poll(&w,1030);
            assert(pauses==1 && i.disconnect_pause && !swing_armed(&i.detector));
            assert(last_event.action==INPUT_CONNECT_REMOTE && last_event.slot==slot);
            assert(i.channels[1-slot]==1-slot && remotes[1-slot].registrations==1);

            unsigned channel=moved ? 3 : slot;
            /* A retained B-up snapshot must not satisfy the resume gate on any channel. */
            remotes[channel].snapshot=(WPADData){.data_present=WPAD_DATA_BUTTONS};
            remotes[channel].connected=true;
            unsigned before=traced;
            input_wpad_poll(&w,1040);
            assert(traced==before && !w.latest[channel].buttons_valid && !input_resume(&i));
            queue(channel,1,0); input_wpad_poll(&w,1050);
            assert(input_resume(&i) && i.channels[slot]==channel && i.channels[1-slot]==1-slot);
            assert(!throws && i.detector.phase==SWING_READY);
            w.trace=NULL;
            BowlingTrace stroke=bowling_trace();
            play_stroke(&w,channel,1050,&stroke);
            assert(throws==1 && last_event.slot==slot && last_event.channel==channel);
        }
    }
}

static void disconnect_cancels_swing_before_other_channel_release(void) {
    Input i; InputWpad w; setup_connected(&i,&w,1u|(1u<<3));
    assert(input_start_two_player(&i,false));
    BowlingTrace stroke=bowling_trace();
    unsigned release_ms=10*(unsigned)ceil(100*bowling_release(&stroke));
    for (unsigned ms=10;ms<release_ms;ms+=10) {
        queue(0,1,0);
        remotes[0].queue[0]=bowling_report(&stroke,ms/1000.0,NULL);
        input_wpad_poll(&w,1000+ms);
    }
    assert(swing_armed(&i.detector));
    for (unsigned ms=release_ms;ms<=release_ms+200;ms+=10) {
        queue(0,1,0);
        remotes[0].queue[0]=bowling_report(&stroke,ms/1000.0,NULL);
        remotes[3].fail_stage=5;
        input_wpad_poll(&w,1000+ms);
    }
    assert(pauses==1 && last_event.slot==1 && !throws && !swing_armed(&i.detector));
    assert(input_share_wiimote(&i) && i.channels[0]==0 && i.channels[1]==0);
}

static void static_poses_through_wpad(void) {
    const struct {
        SwingVector g;
        double pitch, face;
        bool right_roll, rotate_to_flat;
    } poses[]={
        {{0,-1,0},90,90,false,false}, {{0,0,1},0,0,false,false},
        {{0,1,0},-90,-90,false,false}, {{1,0,0},0,0,true,false},
        {{0,-.8660254,.5},60,60,false,false}, {{0,-.8660254,-.5},60,120,false,false},
        {{0,-1,0},0,0,false,true}
    };
    for (unsigned n=0;n<sizeof poses/sizeof poses[0];++n) {
        for (unsigned batched=0;batched<2;++batched) {
            Input i; InputWpad w; setup(&i,&w,false);
            uint32_t seed=2026+n;
            unsigned report=1, frame=1;
            WPADData previous={0};
            bool saw_grip=false, saw_batch=false;
            /* 100 Hz source, with jitter, duplicates and 60 Hz drains in the second run. */
            int at=10;
            while (report<=200) {
                unsigned elapsed=batched ? frame++*50/3 : report*10;
                FakeRemote *r=&remotes[0];
                r->read=r->count=0;
                while (report<=200 && at<=(int)elapsed) {
                    unsigned ms=report*10;
                    SwingVector g=poses[n].g;
                    if (poses[n].rotate_to_flat) {
                        double angle=SWING_PI/2*(1-bowling_fraction((ms-700.0)/300));
                        g=(SwingVector){0,-sin(angle),cos(angle)};
                    }
                    uint32_t buttons=ms>=(poses[n].rotate_to_flat ? 600u : 1000u) && ms<1500 ? INPUT_B : 0;
                    WPADData row=accel_report(g,buttons,batched ? &seed : NULL);
                    if (batched && report%7==0 && buttons==previous.btns_h) row=previous;
                    r->queue[r->count++]=previous=row;
                    ++report;
                    at=(int)report*10;
                    if (batched) at+=(int)(bowling_uniform(&seed)*7)-3;
                }
                saw_batch |= r->count>1;
                input_wpad_poll(&w,1000+elapsed);
                if (last_sample.buttons&INPUT_B) {
                    saw_grip=true;
                    assert(i.detector.phase==SWING_GRIP);
                }
            }
            const Swing *s=&i.detector;
            double tolerance=batched ? 3.0 : 1.0; /* Count quantization loses the Y/Z LSB. */
            assert(saw_grip && saw_batch==(batched!=0) && traced==200);
            assert(s->pitch_static && fabs(s->pitch-poses[n].pitch)<tolerance);
            if (poses[n].right_roll) assert(fabs(s->roll-90)<tolerance);
            else assert(fabs(s->face_pitch-poses[n].face)<tolerance);
            assert(s->phase==SWING_READY && !s->have_axis && !throws && s->last_reject==SWING_REJECT_NO_SWING);
        }
    }
    puts("  14 static-pose and rotation replays via WPAD");
}

static unsigned replay_realistic(const BowlingTrace *trace, bool left, bool batched) {
    Input i; InputWpad w; setup(&i,&w,false);
    i.slots[0].profile.left_handed=left;
    scan_consumes=batched;
    unsigned time=0, poll=0;
    uint32_t seed=7;
    while (time<290) {
        unsigned elapsed=batched ? (++poll*50)/3 : (time+1)*10;
        /* At 60 Hz the 100 Hz stream arrives in one- and two-report batches. */
        unsigned reports=elapsed/10-time;
        queue(0,reports,0);
        for (unsigned n=0;n<reports;++n)
            remotes[0].queue[n]=bowling_report(trace,(time+n+1)*.010,&seed);
        time+=reports;
        input_wpad_poll(&w,1000+elapsed);
    }
    if (throws) {
        assert(shot.release==SWING_B_UP);
        assert(fabs(shot.release_ms-(1000+1000*bowling_release(trace)))<25);
    } else {
        assert(i.detector.phase==SWING_READY && i.detector.last_reject!=SWING_REJECT_NONE);
    }
    return throws;
}

static void pending_drain_preserves_edges_and_motion(void) {
    Input i; InputWpad w; setup(&i,&w,false);
    scan_consumes=true;
    queue(0,1,0);
    input_wpad_poll(&w,1017);
    unsigned before=traced;
    queue(0,2,0);
    remotes[0].queue[0].btns_h=INPUT_B;
    remotes[0].queue[0].gforce.z=1.2f;
    input_wpad_poll(&w,1034);
    assert(traced==before+2 && !i.b_held[0]);
    assert(trace_ms[before]>1017 && trace_ms[before+1]==1034);
}
static const struct {
    const char *name;
    double forward_s, release_deg;
    bool left, tap, expect_throw;
} realistic_cases[]={
    {"normal",.55,15,false,false,true}, {"gentle",.65,15,false,false,true},
    {"fast",.46,15,false,false,true}, {"left hand",.55,15,true,false,true},
    {"end of forward pass",.55,40,false,false,true},
    {"leg on return",.45,-20,false,false,false}, {"B tap",.45,15,false,true,false}
};

static BowlingTrace realistic_trace(unsigned n) {
    BowlingTrace t=bowling_trace();
    t.forward_s=realistic_cases[n].forward_s;
    t.release_deg=realistic_cases[n].release_deg;
    t.lateral_g=.55;
    t.still=realistic_cases[n].tap;
    if (t.still) t.release_s=.55;
    return t;
}

static void dump_realistic_traces(void) {
    puts("trace,hand,time_ms,b_held,raw_x,raw_y,raw_z,g_x,g_y,g_z");
    for (unsigned n=0;n<sizeof realistic_cases/sizeof realistic_cases[0];++n) {
        BowlingTrace t=realistic_trace(n);
        uint32_t seed=7;
        for (unsigned tick=10;tick<=2900;tick+=10) {
            WPADData p=bowling_report(&t,tick/1000.0,&seed);
            printf("%s,%s,%u,%u,%u,%u,%u,%.5f,%.5f,%.5f\n",
                   realistic_cases[n].name,realistic_cases[n].left ? "left" : "right",tick,
                   (p.btns_h&INPUT_B)!=0,p.accel.x,p.accel.y,p.accel.z,p.gforce.x,p.gforce.y,p.gforce.z);
        }
    }
}

static void realistic_wiimote_releases(void) {
    double powers[sizeof realistic_cases/sizeof realistic_cases[0]];
    for (unsigned n=0;n<sizeof realistic_cases/sizeof realistic_cases[0];++n) {
        BowlingTrace t=realistic_trace(n);
        unsigned uniform=replay_realistic(&t,realistic_cases[n].left,false);
        unsigned batched=replay_realistic(&t,realistic_cases[n].left,true);
        powers[n]=batched==1 ? shot.power : 0;
        printf("trace %s: %u uniform, %u batched throws (power %.3f)\n",
               realistic_cases[n].name,uniform,batched,powers[n]);
        fflush(stdout);
        assert(uniform==realistic_cases[n].expect_throw && batched==uniform);
        if (batched==1) assert(shot.aim<0);
    }
    assert(powers[1]<powers[0] && powers[0]<powers[2]);
    assert(powers[0]==powers[3]);
}
/* Wii 0.1.3: the remote-up Bowling trace delivered the way libogc hands it over on a
 * DolphinBar: 60 Hz polls with frame hitches (33 and 50 ms), bursts, a poll with two
 * reports lost (WPAD_DroppedEvents 2) and a 45 ms Bluetooth stall with no reports at all.
 * 0.1.2 rejected such batches or called input_report_loss, so the swing never threw. */
static unsigned replay_bowling_frames(unsigned rate_hz, bool hitches) {
    Input i; InputWpad w; setup(&i,&w,false);
    BowlingTrace t=bowling_trace();
    t.tremor_deg=.08;
    uint32_t seed=60+rate_hz;
    WPADData reports[400]; uint64_t at[400]; unsigned total=0;
    for (unsigned k=0;k<rate_hz*3;++k) {
        double ms=fmax(0,k*(1000.0/rate_hz)+(bowling_uniform(&seed)*2-1)*2);
        reports[total]=bowling_report(&t,ms/1000,&seed);
        at[total++]=1000+(uint64_t)llround(ms);
    }
    unsigned next=0, frame=0;
    uint64_t now=1000;
    while (next<total) {
        unsigned step=17;
        if (hitches && (frame==20 || frame==61)) step=33;
        if (hitches && frame==45) step=50;
        now+=step; ++frame;
        unsigned n=0; remotes[0].read=0;
        bool stall=hitches && now>=1700 && now<1745;
        bool lose=hitches && frame==70;
        while (!stall && next<total && at[next]<=now) {
            if (lose && n==0 && remotes[0].drops<2) { ++remotes[0].drops; ++next; continue; }
            remotes[0].queue[n++]=reports[next++];
        }
        remotes[0].count=n;
        input_wpad_poll(&w,now);
    }
    for (unsigned k=0;k<40;++k) { now+=17; queue(0,1,0); input_wpad_poll(&w,now); }
    printf("  bowling via WPAD %u Hz%s: %u throws power %.3f\n",
           rate_hz,hitches ? " with hitches/drops/stall" : "",throws,shot.power);
    if (throws==1 && shot.speed<swing_speed(.3)) return 98;
    return throws;
}
static void bowling_through_jittery_wpad(void) {
    assert(replay_bowling_frames(100,false)==1);
    assert(replay_bowling_frames(60,false)==1);
    assert(replay_bowling_frames(100,true)==1);
    assert(replay_bowling_frames(60,true)==1);
}
#define TEST(fn) do { fn(); ++tests; printf("ok %u - %s\n",tests,#fn); } while (0)
int main(int argc, char **argv) {
    if (argc==2 && strcmp(argv[1],"realistic")==0) { realistic_wiimote_releases(); return 0; }
    if (argc==2 && strcmp(argv[1],"pending")==0) { pending_drain_preserves_edges_and_motion(); return 0; }
    if (argc==2 && strcmp(argv[1],"dump-realistic")==0) { dump_realistic_traces(); return 0; }
    TEST(both_channels_drained_in_order); TEST(reconnect_registers_persistent_buffer);
    TEST(probes_all_channels_and_selects_second_wiimote);
    TEST(check_registration_and_read_errors); TEST(dropped_events_are_counts_not_cumulative);
    TEST(stall_and_packet_gap_keep_grip); TEST(invalid_data_and_clipping_flags);
    TEST(batched_reports_fit_poll_window_and_full_buffer_is_fed);
    TEST(snapshot_fallback_accepts_buttons_without_accel); TEST(event_path_does_not_replay_stale_snapshot);
    TEST(reconnect_does_not_replay_snapshot_only_channel);
    TEST(pending_drain_preserves_edges_and_motion); TEST(realistic_wiimote_releases);
    TEST(bowling_through_jittery_wpad); TEST(static_poses_through_wpad);
    TEST(two_player_turns_and_handedness); TEST(second_remote_menus_and_calibration);
    TEST(single_player_uses_only_the_first_connected_wiimote);
    TEST(late_join_waits_for_the_next_p2_turn);
    TEST(reconnect_either_player_on_same_or_different_channel);
    TEST(disconnect_cancels_swing_before_other_channel_release);
    printf("%u WPAD adapter tests passed\n",tests); return 0;
}
