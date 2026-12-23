#include "input.h"
#include <math.h>
#include <string.h>

/* 0.1.4: one line per control, split at " | " by the HUD. -/+ do nothing in play. */
const char input_help_text[] = "B HOLD, SWING BACK & FORWARD, LET GO | SWING HARDER FOR MORE POWER | SWING LEFT/RIGHT TO AIM | TWIST TO CURL | D-PAD UP/DOWN KOBE-NORMAL-SLIDER | D-PAD LEFT/RIGHT MOVE | A SURFACE | 2 RESET | 1 HELP | HOME PAUSE";
/* Leave the entire 4:3 throwing lane clear, even before B is held. */
const char input_help_compact[] = "HOLD B, SWING BACK | LET GO GOING FORWARD | HARDER = MORE POWER | AIM BY SWINGING L/R | TWIST TO CURL | UP/DOWN HEIGHT | LEFT/RIGHT MOVE | A SURFACE   2 RESET | 1 HELP   HOME PAUSE";

static double bound(double v, double lo, double hi) { return fmax(lo, fmin(hi,v)); }
static void emit(Input *i, InputAction action, unsigned ch, double value, SwingResult toss) {
    InputEvent event = {action, i->active_slot, ch, value, toss};
    if (i->sink) i->sink(i->user, &event);
}
static void action(Input *i, InputAction a, unsigned ch, double value) {
    emit(i,a,ch,value,(SwingResult){0});
}
static void menu_action(Input *i, InputAction action, unsigned ch) {
    unsigned slot=i->active_slot;
    if (ch!=input_menu_channel(i,slot) && ch==input_menu_channel(i,1-slot)) slot=1-slot;
    InputEvent event={.action=action,.slot=slot,.channel=ch};
    if (i->sink) i->sink(i->user,&event);
}
static unsigned first_connected(const Input *i, unsigned except) {
    for (unsigned ch=0;ch<INPUT_CHANNELS;++ch)
        if (ch!=except && i->connected[ch]) return ch;
    return INPUT_CHANNELS;
}
static unsigned primary_channel(const Input *i) {
    if (i->connected[i->channels[0]]) return i->channels[0];
    unsigned ch=first_connected(i,INPUT_CHANNELS);
    return ch<INPUT_CHANNELS ? ch : i->channels[0];
}
static void wait_for_wiimote(Input *i, unsigned slot) {
    if (i->disconnect_pause && i->missing_slot==slot) return;
    i->missing_slot=slot;
    i->paused=i->disconnect_pause=true;
    InputEvent e={.action=INPUT_CONNECT_REMOTE,.slot=slot,.channel=i->channels[slot],.value=slot+1};
    if (i->sink) i->sink(i->user,&e);
}
void input_init(Input *i, InputSink sink, void *user) {
    memset(i,0,sizeof(*i));
    i->sink=sink; i->user=user; i->context=INPUT_PLAY;
    i->channels[1]=1;
    for (unsigned s=0;s<2;++s) { i->slots[s].profile=swing_default_profile(); i->slots[s].height=1; }
    swing_reset(&i->detector,true);
}
void input_connection(Input *i, unsigned ch, bool connected) {
    if (ch>=INPUT_CHANNELS || i->connected[ch]==connected) return;
    i->connected[ch]=connected;
    i->held[ch]=0;
    i->debug_holding[ch]=i->debug_latched[ch]=false;
    /* Unknown B state cannot satisfy the resume gate. */
    i->b_held[ch]=true;
    if (connected && !i->primary_selected) {
        i->channels[0]=ch;
        i->primary_selected=true;
    }
    if (connected || i->disconnect_pause) return;
    unsigned slot=i->active_slot;
    if (ch!=i->channels[slot]) {
        slot=1-slot;
        if (!i->two_player || ch!=i->channels[slot]) return;
    }
    if (!i->two_player && i->context!=INPUT_PLAY) return;
    input_report_loss(i);
    wait_for_wiimote(i,slot);
}
static void rejected(Input *i, bool was_armed) {
    if (was_armed && i->detector.phase==SWING_READY && !i->calibrating)
        emit(i,INPUT_SWING_REJECTED,i->channels[i->active_slot],0,
             (SwingResult){.reject=i->detector.last_reject});
}
void input_expire(Input *i, uint64_t now_ms) {
    bool resolving=i->detector.phase==SWING_RESOLVE;
    swing_expire(&i->detector,now_ms);
    rejected(i,resolving);
}
void input_report_loss(Input *i) {
    if (i->calibrating && (swing_armed(&i->detector) || i->calibration.count)) {
        i->calibration.count=0;
        action(i,INPUT_CAL_RETRY,i->channels[i->active_slot],0);
    }
    i->debug_holding[i->channels[i->active_slot]]=false;
    bool armed=swing_armed(&i->detector);
    swing_report_gap(&i->detector);
    rejected(i,armed);
}
void input_start_match(Input *i) {
    i->two_player=i->shared=false;
    i->channels[0]=primary_channel(i);
    i->channels[1]=input_menu_channel(i,1);
    i->active_slot=0;
    i->paused=i->disconnect_pause=false;
    i->opening_turn=true;
    input_cancel_calibration(i);
}
bool input_has_second(const Input *i) {
    return first_connected(i,primary_channel(i))<INPUT_CHANNELS;
}
bool input_start_two_player(Input *i, bool shared) {
    if (!shared && !input_has_second(i)) return false;
    input_start_match(i);
    i->two_player=true;
    i->shared=shared;
    if (shared) i->channels[1]=i->channels[0];
    return true;
}
static void set_active_slot(Input *i, unsigned slot, bool fresh_grip) {
    if (slot!=i->active_slot) input_cancel_calibration(i);
    i->active_slot=slot;
    unsigned ch=i->channels[slot];
    /* A held or unknown B from the menu cannot grip the opening bag. Later turns
     * can use a B pressed during bag flight or a turn change. */
    swing_cancel(&i->detector,(i->opening_turn || fresh_grip) && i->b_held[ch]);
}
void input_set_active_slot(Input *i, unsigned slot) {
    if (slot>=2) return;
    if (!i->two_player && i->context==INPUT_MENU)
        i->channels[slot]=input_menu_channel(i,slot);
    set_active_slot(i,slot,true);
}
void input_next_turn(Input *i, unsigned slot) {
    if (slot>=2) return;
    bool joined=false;
    if (slot==1 && i->two_player && i->shared && !i->disconnect_pause &&
        i->connected[i->channels[0]]) {
        unsigned ch=first_connected(i,i->channels[0]);
        if (ch<INPUT_CHANNELS) {
            i->channels[1]=ch;
            i->shared=false;
            joined=true;
        }
    }
    set_active_slot(i,slot,joined);
    unsigned ch=i->channels[slot];
    if (joined) action(i,INPUT_WIIMOTE_JOINED,ch,0);
    if (!i->connected[ch] && !i->disconnect_pause) wait_for_wiimote(i,slot);
}
void input_set_context(Input *i, InputContext context) {
    i->context=context;
    i->hand_option=false;
    if (context==INPUT_DISABLED && i->detector.phase==SWING_SPENT) return;
    swing_cancel(&i->detector,context!=INPUT_PLAY || i->paused ||
                (i->b_held[i->channels[i->active_slot]] &&
                 (i->opening_turn || i->detector.require_b_up)));
}
bool input_share_wiimote(Input *i) {
    if (!i->two_player || !i->disconnect_pause) return false;
    unsigned ch=i->channels[1-i->missing_slot];
    if (!i->connected[ch]) return false;
    i->channels[i->missing_slot]=ch;
    i->shared=true;
    return true;
}
bool input_resume(Input *i) {
    bool reconnecting=i->disconnect_pause;
    if (reconnecting) {
        unsigned slot=i->missing_slot;
        unsigned ch=i->channels[slot];
        if (!i->connected[ch]) {
            unsigned except=i->two_player && !i->shared ? i->channels[1-slot] : INPUT_CHANNELS;
            ch=first_connected(i,except);
        }
        if (ch==INPUT_CHANNELS || i->b_held[ch]) return false;
        i->channels[slot]=ch;
        if (i->two_player && i->shared) i->channels[1-slot]=ch;
        if (i->two_player && !i->connected[i->channels[1-slot]]) {
            wait_for_wiimote(i,1-slot);
            return false;
        }
    }
    unsigned ch=i->channels[i->active_slot];
    if (!i->connected[ch] || (!reconnecting && i->b_held[ch])) return false;
    i->paused=i->disconnect_pause=false;
    i->hand_option=false;
    swing_cancel(&i->detector,i->b_held[ch]); /* an unaffected Wiimote must release a canceled grip */
    return true;
}
bool input_set_profile(Input *i, unsigned slot, SwingProfile p) {
    if (slot>=2 || !isfinite(p.effort_scale) || p.effort_scale<SWING_MIN_EFFORT || p.effort_scale>SWING_MAX_EFFORT ||
        !isfinite(p.spin_strength) || p.spin_strength<0 || p.spin_strength>1) return false;
    i->slots[slot].profile=p;
    if (slot==i->active_slot) swing_cancel(&i->detector,true);
    return true;
}
void input_begin_calibration(Input *i) {
    i->calibration=(SwingCalibration){0};
    i->calibrating=true;
    swing_cancel(&i->detector,true);
}
void input_cancel_calibration(Input *i) {
    i->calibrating=false;
    i->calibration=(SwingCalibration){0};
    swing_cancel(&i->detector,true);
}
double input_stance(const Input *i, unsigned slot, uint64_t now) {
    if (slot>=2) return 0;
    const InputSlot *s=&i->slots[slot];
    double t=now>=s->stance_ms ? bound((double)(now-s->stance_ms)/SWING_STEP_EASE_MS,0,1) : 0;
    return s->stance_from+(s->stance-s->stance_from)*t;
}
bool input_focus_hand(Input *i, unsigned slot) {
    if (slot>=2 || (i->context!=INPUT_MENU && !i->paused) || i->disconnect_pause) return false;
    i->hand_option=true; i->hand_slot=slot;
    return true;
}
void input_blur_hand(Input *i) { i->hand_option=false; }
unsigned input_menu_channel(const Input *i, unsigned slot) {
    if (i->two_player && slot<2) return i->channels[slot];
    unsigned primary=primary_channel(i);
    if (slot==1) {
        unsigned second=first_connected(i,primary);
        if (second<INPUT_CHANNELS) return second;
    }
    /* With one Wiimote, players can still set up both profiles. */
    return primary;
}
static void debug_chord(Input *i, unsigned ch, const InputSample *p, uint32_t *pressed) {
    const uint32_t chord=INPUT_ONE|INPUT_TWO;
    if ((p->buttons&(chord|INPUT_B))!=chord) {
        i->debug_holding[ch]=i->debug_latched[ch]=false;
        return;
    }
    *pressed&=~chord;
    if (ch!=i->channels[i->active_slot]) return;
    uint64_t now=p->motion.ms;
    if (!i->debug_holding[ch] || now<i->debug_hold_ms[ch]) {
        i->debug_holding[ch]=true;
        i->debug_hold_ms[ch]=now;
    }
    if (!i->debug_latched[ch] && now-i->debug_hold_ms[ch]>=2000) {
        i->debug_visible=!i->debug_visible;
        i->debug_latched[ch]=true;
    }
}
static void track_stats(Input *i, const InputSample *p) {
    InputStats *st=&i->stats;
    uint64_t now=p->motion.ms;
    if (st->have_last && now>st->last_ms) {
        unsigned gap=(unsigned)fmin((double)(now-st->last_ms),99999);
        if (gap>st->window_gap_ms) st->window_gap_ms=gap;
    }
    if (!st->have_last || now<st->window_ms) { st->window_ms=now; st->window_count=0; }
    st->have_last=true;
    st->last_ms=now;
    ++st->window_count;
    uint64_t elapsed=now-st->window_ms;
    if (elapsed>=1000) {
        st->rate=(unsigned)lround(1000.0*(st->window_count-1)/(double)elapsed);
        st->window_count=1;
        st->window_ms=now;
        /* largest gap: published every other rate window (about 2 s) */
        if (++st->windows%2==0) { st->gap_ms=st->window_gap_ms; st->window_gap_ms=0; }
    }
}
unsigned input_largest_gap(const Input *i) {
    return i->stats.gap_ms>i->stats.window_gap_ms ? i->stats.gap_ms : i->stats.window_gap_ms;
}
void input_feed(Input *i, unsigned ch, const InputSample *p) {
    if (ch>=INPUT_CHANNELS || !i->connected[ch]) return;
    if (ch==i->channels[i->active_slot]) track_stats(i,p);
    uint32_t pressed=0;
    if (p->buttons_valid) {
        pressed=p->buttons & ~i->held[ch];
        i->held[ch]=p->buttons;
        i->b_held[ch]=(p->buttons & INPUT_B)!=0;
        debug_chord(i,ch,p,&pressed);
    }
    /* Menus (strap, title, pause): A or 2 confirms, from any connected remote. No IR required. */
    if (i->context==INPUT_MENU || i->paused || i->disconnect_pause) {
        if (i->two_player && !i->disconnect_pause && ch!=i->channels[0] && ch!=i->channels[1]) return;
        if (!i->disconnect_pause && i->hand_option && (pressed & (INPUT_LEFT|INPUT_RIGHT))) {
            unsigned slot_index=i->hand_slot;
            if (ch==input_menu_channel(i,slot_index)) {
                SwingProfile profile=i->slots[slot_index].profile;
                profile.left_handed=(pressed & INPUT_LEFT)!=0;
                (void)input_set_profile(i,slot_index,profile);
                input_cancel_calibration(i);
                InputEvent event={.action=INPUT_PROFILE_CHANGED,.slot=slot_index,.channel=ch,
                                  .value=profile.left_handed};
                if (i->sink) i->sink(i->user,&event);
            }
            pressed &= ~(INPUT_LEFT|INPUT_RIGHT);
        }
        if (pressed & (INPUT_A|INPUT_TWO)) menu_action(i,INPUT_CONFIRM,ch);
        const uint32_t masks[]={INPUT_B,INPUT_UP,INPUT_DOWN,INPUT_LEFT,INPUT_RIGHT,INPUT_MINUS,INPUT_PLUS};
        const InputAction actions[]={INPUT_BACK,INPUT_NAV_UP,INPUT_NAV_DOWN,
                                    INPUT_NAV_LEFT,INPUT_NAV_RIGHT,INPUT_ADJUST_MINUS,INPUT_ADJUST_PLUS};
        for (unsigned n=0;n<sizeof(masks)/sizeof(masks[0]);++n)
            if (pressed & masks[n]) menu_action(i,actions[n],ch);
        if (pressed & INPUT_HOME) {
            i->paused=true;
            swing_cancel(&i->detector,true);
            menu_action(i,INPUT_PAUSE,ch);
        }
        if (i->disconnect_pause) return;
        if (ch!=i->channels[i->active_slot] || (pressed & INPUT_HOME)) return;
    }
    if (ch!=i->channels[i->active_slot]) return;
    InputSlot *slot=&i->slots[i->active_slot];
    if (pressed & INPUT_HOME) {
        i->paused=true;
        swing_cancel(&i->detector,true);
        action(i,INPUT_PAUSE,ch,0);
        return;
    }
    if (pressed & INPUT_ONE) { i->help=!i->help; action(i,INPUT_HELP,ch,i->help); }
    if (i->context==INPUT_DISABLED && !i->paused) return;
    if (i->context==INPUT_MENU || i->paused) return;
    /* A report without valid buttons cannot move B. */
    if (!p->buttons_valid) return;
    bool armed=swing_armed(&i->detector);
    bool b=i->b_held[ch];
    /* Keep the opening gate until play sees a release or can accept a fresh grip. */
    if (!b || !i->detector.require_b_up) i->opening_turn=false;
    if (i->detector.phase==SWING_SPENT) return;
    if (!armed && !b) {
        /* -/+ are not gameplay controls (0.1.4): they neither aim nor reset the swing. */
        uint32_t changes=pressed & (INPUT_A|INPUT_UP|INPUT_DOWN|INPUT_LEFT|INPUT_RIGHT|INPUT_TWO);
        if (changes) {
            if (changes & INPUT_A) { slot->sticky=!slot->sticky; action(i,INPUT_SURFACE,ch,slot->sticky); }
            if (changes & (INPUT_UP|INPUT_DOWN)) {
                slot->height=(int)bound(slot->height+((changes&INPUT_UP)?1:0)-((changes&INPUT_DOWN)?1:0),0,2);
                action(i,INPUT_HEIGHT,ch,slot->height);
            }
            if (changes & (INPUT_LEFT|INPUT_RIGHT)) {
                slot->stance_from=input_stance(i,i->active_slot,p->motion.ms);
                slot->stance=bound(slot->stance+((changes&INPUT_RIGHT)?SWING_STEP:0)-
                                   ((changes&INPUT_LEFT)?SWING_STEP:0),-SWING_STEP_CLAMP,SWING_STEP_CLAMP);
                slot->stance_ms=p->motion.ms;
                action(i,INPUT_STEP,ch,slot->stance);
            }
            if (changes & INPUT_TWO) {
                slot->stance=slot->stance_from=0;
                action(i,INPUT_RESET_BAG,ch,0);
            }
            swing_cancel(&i->detector,true);
            return;
        }
    }
    SwingSample motion=p->motion;
    motion.b=b;
    SwingResult r=swing_feed(&i->detector,&motion,&slot->profile,slot->height);
    if (r.reject!=SWING_REJECT_NONE && !i->calibrating) emit(i,INPUT_SWING_REJECTED,ch,0,r);
    if (r.thrown) {
        i->stats.last_toss=r;
        i->stats.have_toss=true;
        if (i->calibrating) {
            SwingCalibrationStatus status=swing_calibrate(&i->calibration,&r,&slot->profile);
            InputAction a=status==SWING_CAL_DONE ? INPUT_CAL_DONE : status==SWING_CAL_MORE ? INPUT_CAL_MORE : INPUT_CAL_RETRY;
            emit(i,a,ch,i->calibration.count,r);
            if (status==SWING_CAL_DONE) i->calibrating=false;
            swing_cancel(&i->detector,true);
        } else emit(i,INPUT_THROW,ch,r.power,r);
    }
}
