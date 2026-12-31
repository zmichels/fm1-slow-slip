/* Slow Slip: tuned microfractures, hollow regional pulses and a slowly
 * breathing aggregate. Process oscillators at 44.1 kHz, effects at 22.05 kHz.
 * All delay storage is fixed. A reset invalidates old samples in constant time. */
#include "synth.h"
#include "plat.h"
#include "fastmath.h"

enum {
    GRAINS = 6, PULSES = 3, PADS = 4, TABLE = 1024, LINES = 8,
    ECHOLEN = 24900, ROOMLEN = 9230, SCATTER = 1336
};
static PLAT_POOL float echo_line[ECHOLEN], room_line[ROOMLEN], ap_line[SCATTER];
static float sin_table[TABLE+1], pad_table[TABLE+1];
/* Band-limited colors shared by struck voices and the four quadrants. */
static float reed[TABLE+1], pulse[TABLE+1], bow[TABLE+1];
static const uint16_t lengths[LINES] = {733,809,947,1103,1217,1319,1459,1637};
static const float positions[PADS] = {-.53f,.32f,-.22f,.58f};

typedef struct {
    uint32_t phase, mod, ring, step, mstep, rstep;
    float amp, decay, shine, loss, attack, attack_rate, bend;
    float l, r, last, velocity;
} Hit;

typedef struct {
    uint32_t a, b, lfo, astep, bstep;
    float rate, goal, level, gain, breath, gate;
} Bed;

typedef struct {
    float grain, domain, whole, warmth, decay, echo, space, comp;
    unsigned tap,step;
    int sound;
} Control;

typedef struct {
    Hit hit[GRAINS+PULSES];
    Bed pad[PADS];
    float stolen[2], master, layer[3], wet, repeat, color, peak, trim;
    float damp[LINES], lp[2], dc[2], filter[2];
    float prev[2], fx[2];
    unsigned idx[LINES], apidx[4], write, valid, tick;
    unsigned tap, next;
    float blend, delay_lp, delay_hp;
    int sound;
    float fade;
    struct {
        unsigned noise,metal,ring;
        float level,decay,attack,low,smooth,pan;
    } hat;
} Engine;
static Control target;
static Engine e;

/* Unsigned fixed-point phase keeps pitch accurate and wraps without branches. */
static inline float osc(const float *wave, uint32_t phase)
{
    unsigned i = phase >> 22;
    float f = (float)(phase & 4194303u) * (1.0f/4194304.0f);
    return wave[i] + f*(wave[i+1]-wave[i]);
}

static float pitch(int midi)
{
    return (440.0f * 4294967296.0f / 44100.0f)
         * fm_exp2f(((float)clamp(midi,20,99)-69.0f)*(1.0f/12.0f));
}

static float percent(int value)
{
    return (float)clamp(value,0,100)*.01f;
}

void synth_sound(int sound){target.sound=clamp(sound,0,SOUND_COUNT-1);}
void synth_step(unsigned step,float comp){target.step=step;target.comp=comp;}

/* The hat owns a noise stream. No draws from the field or pitch RNG. */
void synth_hat(float strength, float air)
{
    e.hat.level=.39f*strength;
    e.hat.attack=1;
    e.hat.decay=fm_expf(-6.91f/(44100.f*(.083f+.67f*air*air)));
    e.hat.pan=(e.hat.noise&1u)?.13f:-.13f;
}
static inline float hat_sample(void)
{
    e.hat.noise=1664525u*e.hat.noise+1013904223u;
    float n=(float)(e.hat.noise>>8)*(1.f/8388608.f)-1;
    e.hat.metal+=572854913u;
    e.hat.ring+=882590731u;
    float metal=osc(sin_table,e.hat.metal)*osc(sin_table,e.hat.ring);
    e.hat.low+=.52f*(n-e.hat.low);
    float x=n-e.hat.low+.23f*metal;
    e.hat.smooth+=.82f*(x-e.hat.smooth);
    float out=e.hat.smooth*e.hat.level*(1-e.hat.attack);
    e.hat.attack*=.91f;
    e.hat.level*=e.hat.decay;
    return out;
}

void synth_params(int grain, int domain, int whole, int warmth, int decay,
                  int echo, int space, int bpm)
{
    target.grain = percent(grain);
    target.domain = percent(domain);
    target.whole = percent(whole);
    target.warmth = percent(warmth);
    target.decay = percent(decay);
    target.echo = percent(echo);
    target.space = percent(space);
    unsigned rate = (unsigned)clamp(bpm,40,180);
    target.tap = (992250u + rate/2) / rate; /* dotted eighth at half rate */
}

void synth_reset(void)
{
    __builtin_memset(&e,0,sizeof e);
    e.sound=target.sound;
    e.fade=1;
    e.hat.noise=47367u;
    e.tap = e.next = target.tap;
    e.trim = 1;
    e.layer[0] = target.grain;
    e.layer[1] = target.domain;
    e.layer[2] = target.whole;
    e.color = target.warmth;
    e.wet = target.space;
    e.repeat = target.echo;
    for (unsigned i=0;i<PADS;i++) {
        e.pad[i].lfo = 994366327u*i;
        e.pad[i].a = 641723987u*i;
        e.pad[i].b = 1893723792u+1025301997u*i;
    }
}

void synth_init(void)
{
    target.sound=SLIP;
    target.comp=1.f;
    for (unsigned i=0;i<TABLE;i++) {
        float a = (float)i*(FM_TWO_PI/TABLE);
        sin_table[i] = fm_sinf(a);
        pad_table[i] = sin_table[i]+.29f*fm_sinf(2*a+.48f)
                     +.18f*fm_sinf(3*a-1.23f)+.065f*fm_sinf(4*a);
        bow[i]=sin_table[i]+.32f*fm_sinf(3*a+.7f)+.12f*fm_sinf(5*a);
        reed[i]=pulse[i]=0;
        for(int h=1;h<=7;h++){
            float partial=fm_sinf(a*h)/h;
            reed[i]+=partial;
            if(h&1)pulse[i]+=partial;
        }
    }
    sin_table[TABLE] = sin_table[0];
    pad_table[TABLE] = pad_table[0];
    reed[TABLE]=reed[0];pulse[TABLE]=pulse[0];bow[TABLE]=bow[0];
    synth_params(75,68,60,51,56,38,48,84);
    synth_reset();
}

void synth_pad(const int notes[4], const float amplitudes[4])
{
    for(unsigned i=0;i<PADS;i++) {
        Bed *b=&e.pad[i];
        b->gain=fm_clampf(amplitudes[i],0,1);
        if (notes[i]<0) { b->gain=0; continue; }
        b->goal=pitch(notes[i]);
        if (!b->rate || b->level<.001f) b->rate=b->goal;
    }
}

/* Retune partials and envelopes, preserving root frequency and phase.
 * Rings already in progress receive the new decay without a new attack. */
static void color_hit(Hit *h,int layer,float f)
{
    float v=h->velocity,d=target.decay;
    float mod=layer?1.997f:2.006f+.026f*v,ring=layer?3.113f:3.96f+.17f*v;
    float tail=layer?.30f+1.30f*d*d:.50f+3.46f*d*d;
    h->loss=layer?.99945f:.99974f-.00009f*(1-d);
    h->attack_rate=layer?.990f:.983f;
    switch(e.sound){
        case KNOCK:
            mod=layer?1.51f:2.71f;ring=layer?2.03f:5.21f;
            tail=layer?.14f+.46f*d:.06f+.37f*d*d;
            h->loss=.9972f;h->attack_rate=.92f;break;
        case BLOOM:
            mod=.994f;ring=1.009f;tail=layer?1.5f+2.6f*d:2.3f+5.5f*d;
            h->attack_rate=layer?.99965f:.99987f;h->loss=.99996f;break;
        case GRIND:
            mod=1.012f;ring=.5f;tail=layer?.21f+.92f*d:.14f+.98f*d*d;
            h->loss=.99923f;h->attack_rate=.971f;break;
        case GLASS:
            mod=layer?1.001f:2.756f;ring=layer?2.017f:4.086f;
            tail=layer?.86f+1.68f*d:1.23f+4.21f*d;
            h->loss=.99989f;h->attack_rate=.972f;break;
        case CHIP:
            mod=2.f;ring=.5f;tail=layer?.18f+.5f*d:.085f+.48f*d;
            h->attack_rate=.955f;break;
    }
    h->mstep=(uint32_t)(f*mod);
    h->rstep=(uint32_t)(f*ring);
    h->decay=fm_expf(-6.907755f/(44100.0f*tail));
}
void synth_strike(int layer, int midi, float energy, float pan)
{
    if ((unsigned)layer>1 || energy<=0 || midi<0) return;
    float v=fm_minf(1,energy), f=pitch(midi);
    unsigned k=layer?GRAINS:0, end=layer?GRAINS+PULSES:GRAINS;
    for (unsigned i=k+1;i<end;i++) if (e.hit[i].amp<e.hit[k].amp) k=i;
    Hit *h=&e.hit[k];
    /* Carry the instantaneous value of a stolen voice into a short fade. */
    e.stolen[0]+=h->last*h->l*e.layer[layer];
    e.stolen[1]+=h->last*h->r*e.layer[layer];
    h->last=0;
    h->phase=h->mod=h->ring=0;
    h->step=(uint32_t)f;
    h->velocity=v;
    color_hit(h,layer,f);
    h->amp=(layer?.45f:.242f)*(.13f+.87f*fm_sqrtf(v));
    if (!layer && midi>65) h->amp*=fm_exp2f(-.024f*(float)(midi-65));
    h->attack=1;
    h->shine=(.36f+.64f*v)*(1.15f-.60f*target.warmth);
    h->bend=layer?.36f+.48f*v:.011f;
    if(e.sound==KNOCK)h->bend=layer?2.7f:.095f;
    if(e.sound==BLOOM||e.sound==GLASS||e.sound==CHIP)h->bend=0;
    pan=fm_clampf(pan,-1,1)*(layer?.38f:.88f);
    h->l=fm_sqrtf(.5f-.5f*pan);
    h->r=fm_sqrtf(.5f+.5f*pan);
}

static inline float hit_sample(Hit *h,unsigned bass)
{
    float x=h->shine,s;
    switch(e.sound){
        case KNOCK:
            s=(bass?1.38f:1.70f)*(osc(sin_table,h->phase)+x*(
              .74f*osc(sin_table,h->mod)+.42f*osc(sin_table,h->ring)));break;
        case BLOOM:
            s=.66f*osc(bow,h->phase)+.44f*osc(sin_table,h->mod)+.48f*osc(sin_table,h->ring);break;
        case GRIND:{
            float y=osc(reed,h->phase)+.56f*osc(reed,h->mod)+.7f*osc(sin_table,h->ring);
            s=.77f*fm_clampf(y*(1.12f+2.4f*x),-1.f,1.f);break;
        }
        case GLASS:
            s=bass?.74f*osc(sin_table,h->phase)+.5f*osc(sin_table,h->mod):
                .62f*osc(sin_table,2u*h->phase)+x*(.61f*osc(sin_table,h->mod)+.39f*osc(sin_table,h->ring));
            break;
        case CHIP:
            s=bass?1.24f*osc(sin_table,h->phase)-.18f*osc(sin_table,3u*h->phase):
                osc(pulse,h->phase)+.36f*osc(pulse,h->mod);break;
        default:{
            uint32_t pm=(uint32_t)(int32_t)(x*osc(sin_table,h->mod)*778000000.0f);
            s=osc(sin_table,h->phase+pm) + (.26f*x)*osc(sin_table,h->ring);
        }
    }
    h->phase+=h->step+(uint32_t)((float)h->step*h->bend);
    h->mod+=h->mstep;
    h->ring+=h->rstep;
    h->last=s*h->amp*(1-h->attack);
    h->attack*=h->attack_rate;
    h->amp*=h->decay;
    h->shine*=h->loss;
    h->bend*=bass?.9971f:.995f;
    return h->last;
}

/* 688 Hz control lane. Incommensurate swells, small slow detunings and
 * different stereo positions give each band of the field its own motion. */
static void pad_motion(void)
{
    for (unsigned i=0;i<PADS;i++) {
        Bed *b=&e.pad[i];
        b->lfo+=384197u+143671u*i;
        float w=osc(sin_table,b->lfo);
        b->level+=.0048f*(b->gain-b->level);
        b->rate+=.019f*(b->goal-b->rate);
        b->astep=(uint32_t)(b->rate*(.99864f+.0009f*w));
        b->bstep=(uint32_t)(b->rate*(1.00184f-.00058f*w));
        b->breath=b->level*(.069f+.015f*w);
        float gate=1.f;
        switch(e.sound){
            case KNOCK:
                b->bstep*=2u;gate=.29f;break;
            case BLOOM:
                b->astep=(uint32_t)(b->rate*(.495f+.002f*w));
                b->bstep=(uint32_t)(b->rate*(1.003f-.002f*w));
                gate=1.36f;break;
            case GRIND:
                b->bstep=(uint32_t)(b->rate*1.014f);
                gate=(0x4949u>>target.step)&1u?1.25f:.12f;break;
            case GLASS:
                b->astep*=2u;b->bstep*=4u;gate=.75f;break;
            case CHIP:
                /* One quadrant at a time, across a four-beat cycle. */
                gate=(target.step&3u)==i?2.32f:0;
                b->astep*=2u;b->bstep=0;break;
        }
        b->gate+=.135f*(gate-b->gate);
        if(e.sound!=SLIP)b->breath*=b->gate;
    }
    static const float room[]={1,.24f,1.45f,.43f,1.29f,.20f};
    static const float delay[]={1,.25f,1.22f,.53f,1.46f,.3f};
    e.wet+=.05f*(fm_minf(1,target.space*room[e.sound])-e.wet);
    e.repeat+=.05f*(fm_minf(1,target.echo*delay[e.sound])-e.repeat);
    e.color+=.05f*(target.warmth-e.color);
}

static inline float diffuse(float x,unsigned offset,unsigned len,unsigned lane)
{
    unsigned j=e.apidx[lane];
    float a=e.valid<len?0:ap_line[offset+j];
    float y=a-.62f*x;
    ap_line[offset+j]=x+.62f*y;
    e.apidx[lane]=++j==len?0:j;
    return y;
}

static inline float delay_read(unsigned frames)
{
    unsigned j=e.write;
    if (e.valid<frames) return 0;
    return echo_line[(j<frames?j+ECHOLEN:j)-frames];
}

/* Damped crossfeed echo and an eight-line Householder feedback network.
 * A short crossfade moves the two read heads when tempo changes. */
static void effects(float l,float r)
{
    if (e.tap==e.next && e.tap!=target.tap) {
        e.next=target.tap;
        e.blend=0;
    }
    float a=delay_read(e.tap), b=delay_read((2*e.tap)/3);
    if (e.tap!=e.next) {
        e.blend+=1.0f/1024;
        a+=e.blend*(delay_read(e.next)-a);
        b+=e.blend*(delay_read((2*e.next)/3)-b);
        if (e.blend>=1) e.tap=e.next;
    }
    e.delay_lp+=.44f*(a-e.delay_lp);
    e.delay_hp+=.025f*(e.delay_lp-e.delay_hp);
    echo_line[e.write]=.5f*(l+r)+(.18f+.47f*e.repeat)*(e.delay_lp-e.delay_hp);
    if (++e.write==ECHOLEN) e.write=0;
    float dl=e.repeat*(.66f*b+.23f*a),dr=e.repeat*(.76f*a+.16f*b);
    float x=diffuse(diffuse(l+dl,0,157,0),157,479,1);
    float y=diffuse(diffuse(r+dr,636,193,2),829,503,3);
    float sum=0,wl=0,wr=0;
    unsigned start=0;
    for(unsigned i=0;i<LINES;i++) {
        unsigned size=lengths[i];
        float tap=e.valid<size?0:room_line[start+e.idx[i]];
        float u=e.damp[i]+.53f*(tap-e.damp[i]);
        e.damp[i]=fm_flush(u);
        sum+=u;
        wl+=(i&2)?u:-u;
        wr+=(i&4)?u:-u;
        start+=size;
    }
    /* The reflection matrix has unit norm and the feedback stays below 1. */
    sum*=.25f;
    start=0;
    for (unsigned i=0;i<LINES;i++) {
        unsigned size=lengths[i],j=e.idx[i];
        float send=(i&1)?y:x;
        room_line[start+j]=(.66f+.245f*e.wet)*(sum-e.damp[i])
            + ((i==1||i==2||i==4||i==7)?-.27f:.27f)*send;
        e.idx[i]=++j==size?0:j;
        start+=size;
    }
    if (e.valid<ECHOLEN) e.valid++;
    e.fx[0]=dl+.83f*e.wet*wl;
    e.fx[1]=dr+.83f*e.wet*wr;
}

static inline float out_channel(unsigned k,float in)
{
    /* Warmth also rolls off the glass attack and the highest harmonics. */
    float g=.87f-.66f*e.color;
    e.filter[k]+=g*(in-e.filter[k]);
    e.dc[k]+=.0026f*(e.filter[k]-e.dc[k]);
    float x=1.19f*(e.filter[k]-e.dc[k]);
    float a=fm_fabsf(x);
    if (a<=.56f) return x;
    float over=a-.56f;
    float sat=.56f+.39f*over/(.39f+over);
    return x<0?-sat:sat;
}

void synth_render(int32_t *lr,unsigned n,unsigned master_q12)
{
    float master=fm_minf(4096,(float)master_q12)*(8388607.0f/4096.0f);
    static const float balance[SOUND_COUNT]={1,1.30f,.76f,1.24f,1,1};
    for (unsigned i=0;i<n;i++) {
        /* Change waveforms at zero dry gain. The delay, room, clock and
         * pressure recorder carry through the short handoff. */
        if(e.sound!=target.sound){
            e.fade-=1.f/192.f;
            if(e.fade<=0){
                e.fade=0;e.sound=target.sound;
                for(unsigned j=0;j<GRAINS+PULSES;j++){
                    Hit *h=&e.hit[j];
                    if(h->amp>.000005f)color_hit(h,j>=GRAINS,(float)h->step);
                }
            }
        }else if(e.fade<1)e.fade=fm_minf(1,e.fade+1.f/384.f);
        if (!(e.tick&63u)) pad_motion();
        e.layer[0]+=.003f*(target.grain-e.layer[0]);
        e.layer[1]+=.003f*(target.domain-e.layer[1]);
        e.layer[2]+=.003f*(target.whole*target.comp-e.layer[2]);
        float l=e.stolen[0],r=e.stolen[1];
        e.stolen[0]*=.976f;
        e.stolen[1]*=.976f;
        for (unsigned j=0;j<GRAINS+PULSES;j++) {
            Hit *h=&e.hit[j];
            if (h->amp<.000005f) continue;
            unsigned bass=j>=GRAINS;
            float v=hit_sample(h,bass)*e.layer[bass];
            l+=v*h->l;
            r+=v*h->r;
        }
        for (unsigned j=0;j<PADS;j++) {
            Bed *b=&e.pad[j];
            if (b->breath<.000001f) continue;
            b->a+=b->astep;
            b->b+=b->bstep;
            const float *table=e.sound==BLOOM?bow:e.sound==GRIND?reed:
                e.sound==CHIP?pulse:e.sound==SLIP?pad_table:sin_table;
            float center=osc(table,b->a),side=e.sound==CHIP?center:osc(table,b->b);
            float gain=b->breath*e.layer[2];
            float mono=(center+side)*gain,stereo=(center-side)*gain*.48f+positions[j]*mono;
            l+=mono-stereo;
            r+=mono+stereo;
        }
        float dry=e.fade*balance[e.sound];
        l*=dry;r*=dry;
        if(e.hat.level>.00001f){
            float h=hat_sample();
            l+=h*(1.f-e.hat.pan);
            r+=h*(1.f+e.hat.pan);
        }
        /* Low-pass before downsampling. Interpolate the wet return. */
        e.lp[0]+=.47f*(l-e.lp[0]);
        e.lp[1]+=.47f*(r-e.lp[1]);
        if (e.tick&1u) {
            float old_l=e.fx[0], old_r=e.fx[1];
            effects(.5f*(e.lp[0]+e.prev[0]),.5f*(e.lp[1]+e.prev[1]));
            l+=.5f*(old_l+e.fx[0]);
            r+=.5f*(old_r+e.fx[1]);
        } else {
            e.prev[0]=e.lp[0];
            e.prev[1]=e.lp[1];
            l+=e.fx[0];
            r+=e.fx[1];
        }
        /* Linked peak follower. Leave sparse transients intact, make room
         * for the sustained energy of cascades without moving the image. */
        e.peak=fm_maxf(e.peak*.99988f,fm_maxf(fm_fabsf(l),fm_fabsf(r)));
        if (!(e.tick&15u)) {
            float headroom=1/(1+1.54f*fm_maxf(0,e.peak-.43f));
            e.trim+=.16f*(headroom-e.trim);
        }
        e.master+=.004f*(master-e.master);
        lr[2*i]=(int32_t)(out_channel(0,l*e.trim)*e.master);
        lr[2*i+1]=(int32_t)(out_channel(1,r*e.trim)*e.master);
        e.tick++;
    }
}
