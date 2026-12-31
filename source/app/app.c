/* Slow Slip / RHEO. One UI + audio application, linked by fm1-base's host or device unity build. */
#include "field.h"
#include "synth.h"

enum { TRANSECT, MATERIAL, MIX, RHYTHM, TONAL, MOTION, SPACE, SYSTEM, HATS, GROOVE, PAGES };
enum { ANGLE, OFFSET, WIDTH, FORCE, LOAD, CREEP, LINK, HEAL, GRAIN, DOMAIN_GAIN, WHOLE, SOLO,
       BPM, GRID, SWING, PULL, ROOT_NOTE, MODE, RANGE, GRAVITY, SWEEP, MIRROR, DRIVE, DENSITY,
       WARM, TAIL, ECHO, VERB, SEED, AMOUNT, DIVIDE, HOLD_TIME, PARAMS };
enum { PATCHES=5, USER=PATCHES, ONE=1000 };
static const char *const titles[PAGES]={"TRANSECT","MATERIAL","LAYERS","RHYTHM","HARMONY","MOTION","SPACE","FIELD","HATS","GROOVE"};
static const char *const feels[5]={"EVEN","SKIP","3+3+2","LIFT","AIRY"};
static const char *const sounds[SOUND_COUNT]={"SLIP","KNOCK","BLOOM","GRIND","GLASS","CHIP"};
static const char *const patchname[]={"RELAY","CREEP","RIFT","ORBIT","STILL","USER"};
static const uint8_t shortcut[]={B_HOME,B_ENV,B_EDIT,B_SEQ,B_ARP,B_LFO,B_FX,B_GLO,B_SEQ,B_SEQ};
static const char *const param_name[PARAMS+8]={
 "ANGLE","SHIFT","WIDTH","TOUCH", "LOAD","CREEP","LINK","HEAL",
 "GRAIN","DOMAIN","WHOLE","SOLO", "BPM","GRID","SWING","PULL",
 "ROOT","SCALE","SPAN","GRAV","SWEEP","MIRROR","PULSE","HITS",
 "WARM","DECAY","ECHO","SPACE","SEED","MASS","BASS","CHORD","LEVEL","RATE","GHOST","AIR",
 "HATS","COMP","DEPTH","VARY"};
static const int minima[PARAMS+8]={[OFFSET]=-100,[BPM]=40,[RANGE]=1,[SWEEP]=-30,[SEED]=1};
static const int maxima[PARAMS+8]={
 359,100,100,100, 100,100,100,100, 100,100,100,3, 180,3,100,100,
 11,6,4,100, 30,1,100,100, 100,100,100,100, 999,100,3,3, 100,3,100,100, 4,4,100,100};
static const int increment[PARAMS+8]={
 5,4,3,3, 2,2,2,2, 3,3,3,1, 1,1,3,3, 1,1,1,3, 1,1,2,3, 3,3,3,3, 1,2,1,1, 4,1,4,4, 1,1,4,4};
static const char *const tonics[]={"C","C#","D","EB","E","F","F#","G","AB","A","BB","B"};
static const char *const modes[]={"MIN P","DOR","MAJ P","MIN","LYD","MAJ","PHR"};
static const uint8_t degrees[][8]={
 {5,0,3,5,7,10},{7,0,2,3,5,7,9,10},{5,0,2,4,7,9},{7,0,2,3,5,7,8,10},
 {7,0,2,4,6,7,9,11},{7,0,2,4,5,7,9,11},{7,0,1,3,5,7,8,10}};
static const char *const grid_names[]={"1/4","1/8","1/8T","1/16"};
static const char *const solo_names[]={"ALL","GRAIN","DOM","WHOLE"};
static const char *const span_names[]={"1/2","1","2","4"};
static const char *const chord_names[]={"1","2","4","8"};

typedef struct {
    uint32_t magic;
    int v[PARAMS];
    int direction,octave,trace;
} Recipe;
#define SLIP_MAGIC 0x534C5031u
static const Recipe banks[PATCHES]={
 {SLIP_MAGIC,{335,0,22,72,44,44,68,25,75,68,60,0,84,3,16,64,7,0,3,28,0,0,8,84,51,56,38,48,417,48,0,1},330,0,0},
 {SLIP_MAGIC,{20,0,35,95,43,52,42,53,71,62,83,0,64,1,6,14,5,2,3,45,0,0,0,100,72,72,44,68,825,25,1,2},105,0,0},
 {SLIP_MAGIC,{145,10,18,74,51,49,89,33,64,83,51,0,103,3,37,91,2,1,3,44,0,0,31,67,48,40,37,36,214,64,0,1},310,0,1},
 {SLIP_MAGIC,{0,0,27,65,46,52,59,19,70,61,72,0,74,2,11,71,0,4,3,22,9,1,15,86,57,64,39,62,617,55,1,2},70,0,0},
 {SLIP_MAGIC,{0,0,24,86,0,35,54,32,80,68,43,0,90,3,0,0,9,0,3,0,0,0,0,100,44,58,30,49,381,28,0,1},0,0,0}
};
static Recipe edit,stored;
static int page,patch,has_save;
/* Live controls stay out of the dev 1 flash structure. */
static int sound,hat_on,hat[4];
static int groove_on,groove[4];
static int setting(int k){
    if(k<PARAMS)return edit.v[k];
    if(k<PARAMS+4)return hat[k-PARAMS];
    return groove[k-PARAMS-4];
}
static volatile int run_switch,reset_request,loop_command;
static volatile unsigned char fingers[NKEYS];
static volatile uint32_t front_edge;
static uint32_t prevbtn,prevkeys,lastdraw;
static uint32_t notice_end;
static char notice[36];
static Field rock;
static FieldParams slice;

typedef struct { int due, midi; float energy,pan; } Scheduled;
typedef struct {
    int live,seen,until,tick,credits,beat_count,phase,beat_samples,domain_left,chord_left;
    int sweep_acc,grain_count,domain_count,pad_count;
    int loop,loop_origin,loop_step;
    int hat_step,hat_hits,ghost_hits;
    float slips,hat_meter;
    unsigned int rng;
    uint32_t touched;
    unsigned char take[96][NKEYS];
    float sectors[6],recent[6],level[3];
    int midi[3],pad[4],strongest;
    Scheduled pool[18];
} Music;
static Music mu;
static unsigned int toss(void){
    mu.rng=1664525u*mu.rng+1013904223u;
    return mu.rng>>16;
}
static int wrapi(int x,int n){return (x%n+n)%n;}
static float limit1(float f){return f>1.f?1.f:f<0.f?0.f:f;}
static int keypitch(int pos,int base){
    const uint8_t *scale=degrees[edit.v[MODE]];
    int tonic=edit.v[ROOT_NOTE];
    int pitch=base+tonic+12*edit.octave+12*(pos/scale[0])+scale[1+pos%scale[0]];
    while(pitch>94)pitch-=12;
    while(pitch<26)pitch+=12;
    return pitch;
}
static int audible(int layer){return !edit.v[SOLO]||edit.v[SOLO]==layer+1;}
static void mixer(void){
    int *v=edit.v;
    synth_sound(sound);
    synth_params(audible(0)*v[GRAIN],audible(1)*v[DOMAIN_GAIN],audible(2)*v[WHOLE],v[WARM],v[TAIL],v[ECHO],v[VERB],v[BPM]);
}
static void start_field(void){
    int mark=reset_request;
    memset(&mu,0,sizeof mu);
    mu.seen=mark;
    mu.rng=(unsigned)edit.v[SEED];
    mu.credits=5;
    mu.hat_step=-1;
    field_init(&rock,mu.rng);
    mixer();synth_reset();
    mu.beat_samples=2646000/edit.v[BPM];
}
static void set_slice(void){
    const int *v=edit.v;
    slice=(FieldParams){.load=v[LOAD],.creep=v[CREEP],.coupling=v[LINK],.healing=v[HEAL],
        .direction=edit.direction,.angle=wrapi(v[ANGLE]+mu.sweep_acc/50,360),
        .offset=v[OFFSET],.width=v[WIDTH],.pressure=v[FORCE]};
}
static void strike(int layer,int note,float energy,float pan){
    if(!audible(layer)||!edit.v[GRAIN+layer])return;
    synth_strike(layer,note,energy,pan);
    mu.level[layer]=energy;mu.midi[layer]=note;
    if(layer==0)mu.grain_count++;else mu.domain_count++;
}
/* Eight positions per pattern. Move one accent to its neighbor on some
 * bars, preserving stroke count. Never consume the musical random stream. */
static unsigned rhythm_mask(int lane,int bar){
    static const unsigned masks[]={255u,181u,73u,170u,132u};
    int pattern=groove[lane];
    if(!groove_on||!pattern)return 255u;
    unsigned bits=masks[pattern];
    if(!bar||!groove[3])return bits;
    unsigned r=(unsigned)edit.v[SEED]+(unsigned)bar*7307u+lane*917u;
    r=r*1664525u+1013904223u;
    if((int)((r>>16)%100)<groove[3]){
        for(unsigned j=0;j<7;j++){
            unsigned k=((r>>8)+j)%7u;
            unsigned pair=(bits>>k)&3u;
            if(pair==1u||pair==2u){bits^=3u<<k;break;}
        }
    }
    return bits;
}
/* Swing delays the second eighth of each beat. The chord opens on the
 * selected eighths and breathes out midway to the next potential accent. */
static int comp_position(void){
    int beat=mu.beat_samples,off=beat/2+beat*edit.v[SWING]/440;
    int q=mu.phase<off?(mu.phase>=off/2):2+(mu.phase>=(beat+off)/2);
    return (mu.beat_count&3)*4+q;
}
/* A grain keeps its spatial pitch and pan. A new touch bypasses the stochastic
 * gate and timing pull. Cascades still enter the six neighboring regions. */
static void grain(FieldHit h,int direct){
    const int *v=edit.v;
    FieldCell *g=&rock.cell[h.id];
    const int area=clamp((int)(3*g->x),0,2)+3*(g->y>=.5f);
    mu.sectors[area]+=h.energy;
    mu.recent[area]=limit1(mu.recent[area]+.39f*h.energy);
    if(!direct&&(!mu.credits||(int)(toss()%100)>=v[DENSITY]))return;
    if(!direct)mu.credits--;
    const int nd=degrees[v[MODE]][0];
    int pos=(int)(g->x*nd*v[RANGE]+.5f);
    if((int)(toss()%100)<v[GRAVITY])pos=(pos+nd/2)/nd*nd;
    int note=keypitch(pos,48);
    float pan=g->x*2.f-1.f,energy=limit1(h.energy*(1.07f-.32f*g->y));
    const int per=v[GRID]+1;
    int delay=0;
    if(!direct){
        int beat=mu.beat_samples;
        for(int i=0;i<=per;i++){
            int at=i*beat/per;
            if(!(per&1)&&(i&1))at+=beat/per*v[SWING]/220;
            if(at>=mu.phase){delay=(at-mu.phase)*v[PULL]/100;break;}
        }
        if(groove_on&&groove[1]&&groove[2]){
            int q=comp_position(),bar=mu.beat_count/4;
            int slot=q/2;
            int next=(slot+1)&7;
            int here=(rhythm_mask(1,bar)>>slot)&1u;
            int ahead=(rhythm_mask(1,bar+(next==0))>>next)&1u;
            /* Draw pickups toward the next chord attack. Keep unaccented
             * notes in the texture and never defer a finger strike. */
            if(ahead&&(!here||(q&1))){
                int at=(slot&1)?beat:beat/2+beat*v[SWING]/440;
                delay+=((at-mu.phase-delay)*groove[2])/100;
            }else if(!here)energy*=1.f-.0075f*groove[2];
        }
    }
    if(delay<128){strike(0,note,energy,pan);return;}
    for(int i=0;i<18;i++)if(!mu.pool[i].due){
        mu.pool[i]=(Scheduled){delay,note,energy,pan};return;
    }
}
/* Six domains vie for one low voice on each window. Quiet windows stay quiet.
 * The field layer reads all cells, independent of grain gate or domain winner. */
static void region(void){
    int winner=0;
    for(int j=1;j<6;j++)if(mu.sectors[j]>mu.sectors[winner])winner=j;
    float sum=mu.sectors[winner];
    if(sum>.14f+.014f*edit.v[AMOUNT]){
        mu.strongest=winner;
        int pos=(winner%3)*2+(winner<3);
        strike(1,keypitch(pos,36),limit1(.31f+.31f*sum),.48f*((winner%3)-1));
    }
    for(int i=0;i<6;i++)mu.sectors[i]=0;
    mu.domain_left=1<<edit.v[DIVIDE];
}
static void aggregate(int change){
    int *v=edit.v;
    int n=degrees[v[MODE]][0];
    float half[4]={0};
    for(int k=0;k<F_COUNT;k++){
        FieldCell *g=&rock.cell[k];
        half[(g->x>=.5f)+2*(g->y>=.5f)]+=g->value*(4.f/F_COUNT);
    }
    if(change){
        float t=rock.stress+.34f*(half[1]+half[3]-half[2]-half[0]);
        int degree=t<.43f?0:t<.56f?2:t<.66f?3:n-1;
        for(int k=0;k<4;k++)mu.pad[k]=keypitch(degree+(k==3?n+1:2*k),36);
        mu.midi[2]=mu.pad[0];mu.chord_left=2<<v[HOLD_TIME];mu.pad_count++;
    }
    float amp[4],level=0;
    for(int k=0;k<4;k++){
        amp[k]=limit1(.06f+.64f*half[k]+.31f*rock.flow+.13f*rock.activity);
        level+=amp[k]*.25f;
    }
    mu.level[2]=audible(2)&&v[WHOLE]?level:0;
    synth_pad(mu.pad,amp);
}
/* REC records one bar of transect input (including key pressure), not rendered
 * samples. On playback the same forcing can have different consequences. */
static void advance_field(void){
    const int *v=edit.v;
    mu.tick++;
    mu.sweep_acc=(mu.sweep_acc+v[SWEEP])%18000;
    set_slice();
    if(v[DRIVE]&&mu.phase<mu.beat_samples/6)slice.load=clamp(slice.load+v[DRIVE],0,100);
    if(loop_command){
        mu.loop=mu.loop==0?1:0;mu.loop_origin=mu.beat_count*24+mu.phase*24/mu.beat_samples;
        mu.loop_step=-1;loop_command=0;
        if(mu.loop==1)memset(mu.take,0,sizeof mu.take);
    }
    int sub=mu.beat_count*24+mu.phase*24/mu.beat_samples-mu.loop_origin;
    if(sub<0)sub=0;
    if(mu.loop==1&&sub>=96){
        for(int j=mu.loop_step+1;j<96;j++)memcpy(mu.take[j],mu.take[mu.loop_step],NKEYS);
        mu.loop=2;
    }
    unsigned char key[NKEYS];uint32_t held=0;
    for(int i=0;i<NKEYS;i++){
        int value=fingers[i];
        if(v[MIRROR]&&fingers[26-i]>value)value=fingers[26-i];
        if(mu.loop==1)for(int j=mu.loop_step+1;j<=sub;j++)mu.take[j][i]=value;
        if(mu.loop==2&&mu.take[sub%96][i]>value)value=mu.take[sub%96][i];
        key[i]=(unsigned char)value;if(value)held|=1u<<i;
    }
    mu.loop_step=sub;
    mu.touched=held;
    FieldHit hits[24];
    int count=field_step(&rock,&slice,key,hits,24);
    mu.slips=limit1(.89f*mu.slips+.23f*count);
    if(mu.tick%4==0&&mu.credits<6)mu.credits++;
    for(int i=0;i<count;i++)grain(hits[i],hits[i].direct);
    for(int j=0;j<6;j++)mu.recent[j]*=.94f;
    if(!mu.pad_count||mu.tick%5==0)aggregate(!mu.pad_count||mu.chord_left<=0);
}
/* An independent clock subdivision. Accent the offbeat and let slips in
 * the preceding window leave a softer stroke between regular ticks. */
static void beat_texture(void){
    int divisions=hat[1]+1,steps=2*divisions;
    int phase=mu.phase*steps/mu.beat_samples;
    if(divisions==2||divisions==4){
        /* Delay the odd regular tick. Its adjacent ghosts stay halfway
         * between the retimed ticks. Triplets keep their even spacing. */
        int delay=edit.v[SWING]*mu.beat_samples/(220*divisions);
        int weight=(phase%4==2)?2:(phase&1);
        if(mu.phase<phase*mu.beat_samples/steps+weight*delay/2)phase--;
    }
    int at=(mu.beat_count&3)*8+phase;
    float gain=1.f;
    if(groove_on&&groove[1]&&groove[2]){
        int q=comp_position();
        int on=(rhythm_mask(1,mu.beat_count/4)>>(q/2))&1u;
        gain+=.01f*groove[2]*(on?((q&1)?-.53f:.26f):-.94f);
    }
    synth_step((mu.beat_count&3)*4+4*mu.phase/mu.beat_samples,gain);
    mu.hat_meter*=.92f;
    if(at==mu.hat_step)return;
    mu.hat_step=at;
    float recent=mu.slips;mu.slips=0;
    if(!hat_on||!hat[0]||edit.v[SOLO])return;
    int ghost=phase&1;
    int index=((mu.beat_count&7)*divisions+phase/2)&7;
    if(!(rhythm_mask(0,mu.beat_count/4)>>index&1u))return;
    if(ghost&&(!hat[2]||recent<.015f))return;
    float accent=ghost?(.21f+.52f*recent)*(.01f*hat[2]):(phase?.98f:.68f);
    float air=limit1(.006f*hat[3]+.42f*recent)*(ghost?.36f:1.f);
    mu.hat_meter=accent*.01f*hat[0];
    synth_hat(mu.hat_meter,air);
    if(ghost)mu.ghost_hits++;else mu.hat_hits++;
}
/* Fade the last stereo sample to zero at a transport or patch change. */
static int32_t last_pair[2];
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){
    int restart=mu.seen!=reset_request;
    if(restart){start_field();set_slice();}
    if(!run_switch){
        if(mu.live){synth_reset();mu.live=0;mu.touched=0;mu.level[0]=mu.level[1]=mu.level[2]=0;}
        for(uint32_t j=0;j<n*2;j++)lr[j]=j<256?last_pair[j&1]*(127-(int)(j/2))/128:0;
        last_pair[0]=last_pair[1]=0;
        return;
    }
    if(!mu.live){mu.live=1;mu.until=0;}
    int duration=2646000/edit.v[BPM];
    if(duration!=mu.beat_samples){
        mu.phase=(int)((float)mu.phase*duration/mu.beat_samples);
        if(mu.phase>=duration)mu.phase=duration-1;
        mu.beat_samples=duration;
    }
    if(mu.until<=0){
        mixer();advance_field();mu.until+=882;
    }
    mu.until-=(int)n;
    mu.level[0]*=.965f;mu.level[1]*=.979f;
    for(int j=0;j<18;j++)if(mu.pool[j].due){
        Scheduled *h=&mu.pool[j];h->due-=(int)n;
        if(h->due<=0){strike(0,h->midi,h->energy,h->pan);h->due=0;}
    }
    beat_texture();
    int was=2*mu.phase>=duration;
    mu.phase+=(int)n;
    int boundary=mu.phase>=duration;
    if(boundary){mu.phase-=duration;mu.beat_count++;}
    if(boundary||(!was&&2*mu.phase>=duration)){
        if(--mu.domain_left<=0)region();
        mu.chord_left--;
    }
    synth_render(lr,n,master_q12);
    if(restart)for(uint32_t j=0;j<256&&j<2*n;j++){
        int u=(int)(j/2)+1;
        lr[j]=(last_pair[j&1]*(128-u)+lr[j]*u)/128;
    }
    last_pair[0]=lr[2*n-2];last_pair[1]=lr[2*n-1];
}
void app_panic(void){run_switch=0;synth_reset();}


static void append_text(char *b,const char *s0){
    while(*b)b++;
    while(*s0)*b++=*s0++;
    *b=0;
}
static void digits(char *b,int i){
    char d[12];int n=0;
    if(i<0){*b++='-';i=-i;}
    do{d[n++]=(char)('0'+i%10);i/=10;}while(i);
    while(n)*b++=d[--n];
    *b=0;
}
void app_say(const char *a,const char *b){
    int j=0;
    while(a&&*a&&j<33)notice[j++]=*a++;
    if(b&&*b)notice[j++]=' ';
    while(b&&*b&&j<35)notice[j++]=*b++;
    notice[j]=0;notice_end=plat_ms()+880;
    if(ann_on())ann_say(notice,0,ANN_NOW);
}
static int valid_recipe(const Recipe *r){
    if(r->magic!=SLIP_MAGIC||r->direction<0||r->direction>=360||
       r->octave < -1||r->octave>1||r->trace<0||r->trace>1)return 0;
    for(int j=0;j<PARAMS;j++)if(r->v[j]<minima[j]||r->v[j]>maxima[j])return 0;
    return 1;
}
void app_init(void){
    groove_on=1;groove[0]=groove[1]=0;groove[2]=72;groove[3]=32;
    sound=SLIP;hat_on=0;hat[0]=44;hat[1]=1;hat[2]=68;hat[3]=40;
    has_save=plat_store_load(OBJ_SETTINGS,&stored,sizeof stored)==(int)sizeof stored&&valid_recipe(&stored);
    patch=has_save?USER:0;
    edit=has_save?stored:banks[0];
    page=TRANSECT;run_switch=loop_command=0;prevkeys=prevbtn=0;
    reset_request=1;
    synth_init();start_field();set_slice();
}
/* fm1-base A/B object layout (device/storage.c). Leave both sectors alone
 * if either contains anything other than erased space or our own record. */
static int save_area_ours(void){
    for(unsigned slot=0;slot<2;slot++){
        const uint8_t *p=plat_data(SLIP_SETTINGS_OFF+4096u*slot);
        if(!p)return 0;
        unsigned i=0;
        while(i<4096&&p[i]==0xff)i++;
        if(i==4096)continue;
        uint32_t header[8];
        Recipe prior;
        memcpy(header,p,sizeof header);
        memcpy(&prior,p+256,sizeof prior);
        if(header[0]!=0x30583058u||header[1]!=((slot<<16)|OBJ_SETTINGS)
           ||header[3]!=sizeof prior||!valid_recipe(&prior))return 0;
        for(i=sizeof header;i<256;i++)if(p[i]!=0xff)return 0;
        for(i=256+sizeof prior;i<4096;i++)if(p[i]!=0xff)return 0;
    }
    return 1;
}
static void panel_read(void){
    /* Drain regular MIDI events so update traffic can still reach the platform. */
    uint32_t packet;
    for(int i=0;i<64&&plat_midi_in(&packet,0);i++){}
    uint32_t btn=plat_buttons(),pressed=btn&~prevbtn;
    touch_poll();
    uint32_t keys=touch_keys();
    unsigned char next[NKEYS];
    for(int k=0;k<27;k++){
        int velocity=touch_vel(k),extra=touch_pressure(k);
        next[k]=(keys>>k&1u)?(unsigned char)clamp(velocity*2/3+extra*2/3,1,127):0;
    }
    uint32_t flags=plat_lock();
    for(int k=0;k<NKEYS;k++)fingers[k]=next[k];
    if(keys&~prevkeys)run_switch=1;
    plat_unlock(flags);
    prevkeys=keys;prevbtn=btn;
    for(int j=0;j<HATS;j++)if(pressed>>shortcut[j]&1u){
        if(j==RHYTHM&&page==RHYTHM)page=HATS;
        else if(j==RHYTHM&&page==HATS)page=GROOVE;
        else page=j;
        notice_end=0;
    }
    int move=plat_enc(EN_SELECT);
    if(move){page=wrapi(page+move,PAGES);notice_end=0;}
    if(pressed>>B_PLAY&1u)run_switch=!run_switch;
    if(pressed>>B_REC&1u){loop_command=1;run_switch=1;}
    if(pressed>>B_SEL&1u){
        if(page==HATS){
            hat_on^=1;
            if(hat_on&&!hat[0])hat[0]=44;
            app_say("HATS",hat_on?"ON":"OFF");
        }else if(page==GROOVE){
            groove_on^=1;
            app_say("GROOVE",groove_on?"ON":"BYPASS");
        }else edit.trace^=1;
    }
    if(pressed>>B_SAVE&1u){
        if(!save_area_ours())app_say("SAVE","BLOCKED");
        else if(!plat_store_save(OBJ_SETTINGS,&edit,sizeof edit)){
            stored=edit;has_save=1;app_say("SAVED","USER");
        }else app_say("SAVE","FAILED");
    }
    int octave=(int)(pressed>>B_OCTUP&1u)-(int)(pressed>>B_OCTDN&1u);
    if(octave){char t[6];edit.octave=clamp(edit.octave+octave,-1,1);digits(t,edit.octave);app_say("OCT",t);}
    move=plat_enc(EN_ALGO);
    if(move&&page==SYSTEM){
        edit.direction=wrapi(edit.direction+move*5,360);
        char t[6];digits(t,edit.direction);app_say("DRIVE",t);
    }else if(move){
        sound=wrapi(sound+move,SOUND_COUNT);
        app_say("SOUND",sounds[sound]);
    }
    move=plat_enc(EN_PRESET);
    if(move){
        patch=wrapi(patch+move,PATCHES+has_save);
        flags=plat_lock();
        edit=patch==USER?stored:banks[patch];
        reset_request++;
        plat_unlock(flags);
        notice_end=0;
    }
    for(int i=0;i<4;i++){
        int n=plat_enc(EN_K1+i),k=page*4+i;
        if(!n)continue;
        int v=setting(k)+n*increment[k];
        if(page==GROOVE){
            groove[i]=clamp(v,0,maxima[k]);
            groove_on=1;
            if(!i&&groove[0]){
                if(!hat[0])hat[0]=44;
                hat_on=1;
            }
            notice_end=0;
            continue;
        }
        if(page==HATS){
            hat[i]=clamp(v,0,maxima[k]);
            if(i==0)hat_on=hat[i]>0;
            notice_end=0;
            continue;
        }
        edit.v[k]=k==ANGLE||k==ROOT_NOTE||k==MODE?wrapi(v,maxima[k]+1):clamp(v,minima[k],maxima[k]);
        if(k==SEED)reset_request++;
        notice_end=0;
    }
    if(!run_switch)set_slice();
}
void app_input_only(void){panel_read();}
static const char *display_param(int k,char *buf){
    int v=setting(k);
    switch(k){
        case PARAMS:if(!hat_on)return "OFF";break;
        case PARAMS+1:return grid_names[v];
        case PARAMS+4:return feels[v];
        case PARAMS+5:return v?feels[v]:"FREE";
        case ROOT_NOTE:return tonics[v];case MODE:return modes[v];
        case GRID:return grid_names[v];case SOLO:return solo_names[v];
        case DIVIDE:return span_names[v];case HOLD_TIME:return chord_names[v];
        case MIRROR:return v?"ON":"OFF";
        case ANGLE:v=slice.angle;break;
    }
    digits(buf,v);return buf;
}
#define INK RGB(8,16,20)
#define SUB RGB(146,174,177)
#define LIME RGB(199,245,144)
#define GOLD RGB(255,186,92)
#define ICE RGB(119,209,230)
static const uint16_t hues[3]={LIME,GOLD,ICE};
static const uint16_t stress_ramp[]={
 RGB(10,27,37),RGB(12,37,44),RGB(14,46,51),RGB(16,57,60),
 RGB(16,69,65),RGB(23,79,74),RGB(26,91,83),RGB(37,105,93),
 RGB(44,122,101),RGB(62,137,106),RGB(82,150,108),RGB(102,162,107),
 RGB(130,180,113),RGB(159,200,117),RGB(198,219,116),RGB(240,231,127)};
enum { MW=232,MH=128 };
static PLAT_POOL uint8_t owner[MH][MW];
static int atlas_seed=-1;
static int xc[F_COUNT],yc[F_COUNT];
/* Staggered sites stay in their original row/column. Build a seed's nearest-site
 * map once in the UI, never during audio. Bit seven marks a grain boundary. */
static void atlas(void){
    for(int j=0;j<F_COUNT;j++){
        xc[j]=(int)(rock.cell[j].x*(MW-1)+.5f);yc[j]=(int)(rock.cell[j].y*(MH-1)+.5f);
    }
    for(int y=0;y<MH;y++)for(int x=0;x<MW;x++){
        int col=x*F_COLS/MW,row=y*F_ROWS/MH;
        int id=0,min=1000000;
        for(int j=clamp(row-1,0,F_ROWS-1);j<=clamp(row+1,0,F_ROWS-1);j++)
            for(int i=clamp(col-1,0,F_COLS-1);i<=clamp(col+1,0,F_COLS-1);i++){
                int ix=j*F_COLS+i,dx=(xc[ix]-x)*MH,dy=(yc[ix]-y)*MW;
                int d=(dx*dx+dy*dy)>>8;
                if(d<min){min=d;id=ix;}
            }
        owner[y][x]=(uint8_t)(id|((x&&id!=(owner[y][x-1]&127))||(y&&id!=(owner[y-1][x]&127))?128:0));
    }
    atlas_seed=edit.v[SEED];
}
static int key_x[27],key_y[27];
static void show_map(void){
    uint16_t colors[F_COUNT];
    int trace=edit.trace;
    if(atlas_seed!=edit.v[SEED]&&mu.seen==reset_request)atlas();
    for(int j=0;j<F_COUNT;j++){
        int z=clamp((int)(rock.cell[j].value*(trace?8:16)),0,15);
        colors[j]=swap16(stress_ramp[z]);
    }
    cv_begin(240,MH,INK);
    for(int y=0;y<MH;y++)for(int x=0;x<MW;x++){
        int id=owner[y][x];
        cv_px[y*240+x+4]=id&128?swap16(RGB(6,25,29)):colors[id];
    }
    for(int i=0;i<F_COUNT;i++){
        FieldCell *g=&rock.cell[i];int x=xc[i]+4,y=yc[i];
        if(trace)for(int j=0;j<g->n;j++){
            if(g->trace[j]<.065f)continue;
            int k=g->neighbor[j];float power=g->trace[j];
            cv_line(x,y,xc[k]+4,yc[k],power>.38f?GOLD:power>.15f?RGB(208,141,63):RGB(134,92,58));
        }
        if(g->flash>.18f){
            int r=1+(int)((1.f-g->flash)*6);
            cv_rect(x-1,y-1,3,3,C_WHITE);
            cv_line(x-r,y,x,y-r,GOLD);cv_line(x,y-r,x+r,y,GOLD);
            cv_line(x+r,y,x,y+r,GOLD);cv_line(x,y+r,x-r,y,GOLD);
        }else cv_pset(x,y,RGB(130,186,166));
    }
    if(page==MIX||page==SYSTEM){
        for(int q=0;q<6;q++){
            int x=4+q%3*MW/3,y=q/3*MH/2;
            cv_line(x,y,x+MW/3,y,SUB);cv_line(x,y,x,y+MH/2,SUB);
            cv_rect(x+4,y+5,(int)(mu.recent[q]*52.f),3,GOLD);
            if(mu.strongest==q&&mu.level[1]>.18f){
                cv_rect(x+MW/3-13,y+3,10,8,INK);
                cv_rect(x+MW/3-11,y+5,6,4,GOLD);
            }
        }
    }
    uint32_t lit=0,dim=0;
    for(int i=0;i<27;i++){
        float x,y;field_point(&slice,i,&x,&y);
        key_x[i]=clamp((int)(x*(MW-1)+.5f),0,MW-1)+4;
        key_y[i]=clamp((int)(y*(MH-1)+.5f),0,MH-1);
        FieldCell *cell=&rock.cell[field_keycell(&rock,&slice,i)];
        if(cell->flash>.54f)lit|=1u<<i;
        else if(cell->value>.79f)dim|=1u<<i;
    }
    for(int dy=-1;dy<=1;dy++)
        cv_line(key_x[0],key_y[0]+dy,key_x[26],key_y[26]+dy,dy==0?C_WHITE:INK);
    for(int i=0;i<27;i++){
        int x=key_x[i],y=key_y[i];
        if(((prevkeys|mu.touched)>>i)&1u){
            cv_rect(x-4,y-4,9,9,INK);cv_rect(x-3,y-3,7,7,GOLD);cv_rect(x-1,y-1,3,3,C_WHITE);
        }else if(i==0||i==26||i==13){
            int r=i==13?1:2;
            cv_rect(x-r-1,y-r-1,2*r+3,2*r+3,INK);
            cv_rect(x-r,y-r,2*r+1,2*r+1,i==0?ICE:LIME);
        }else cv_rect(x,y-1,1,3,C_WHITE);
    }
    cv_blit(0,26);
    int sel=page==GROOVE?groove_on:page==HATS?hat_on:edit.trace;
    uint32_t buttons=prevbtn|(1u<<shortcut[page])|(sel?1u<<B_SEL:0)
      |(run_switch?LED_PLAY_GREEN:0)|(mu.loop?1u<<B_REC:0);
    plat_lights(buttons,prevkeys|mu.touched|lit,0,dim,2);
}
static void show_panel(void){
    char t[16];
    cv_begin(240,26,INK);
    if(plat_ms()<notice_end)cv_text(5,4,&FONT_B,notice,LIME);
    else if(page==SYSTEM){
        cv_text(5,4,&FONT_B,"CPU",SUB);
        digits(t,(int)plat_cpu_pct());append_text(t,"%");
        cv_text(35,4,&FONT_B,t,LIME);
        cv_text(84,4,&FONT_B,"XRUN",SUB);
        uint32_t xr=plat_xruns();
        digits(t,xr>99999?99999:(int)xr);
        cv_text(125,4,&FONT_B,t,xr?GOLD:LIME);
    }else{
        int x=cv_text(5,4,&FONT_B,patchname[patch],LIME);
        cv_text(x+6,5,&FONT_XS,sounds[sound],ICE);
        x=cv_text(130,5,&FONT_XS,tonics[edit.v[ROOT_NOTE]],C_WHITE);
        cv_text(x+4,5,&FONT_XS,modes[edit.v[MODE]],SUB);
    }
    digits(t,edit.v[BPM]);cv_text(235-text_w(&FONT_B,t),4,&FONT_B,t,C_WHITE);
    cv_blit(0,0);
    show_map();
    cv_begin(240,86,INK);
    int right=cv_text(5,6,&FONT_B,titles[page],LIME);
    if(page==GROOVE&&!groove_on)cv_text(right+4,7,&FONT_XS,"OFF",GOLD);
    else if(mu.loop)cv_text(right+4,7,&FONT_XS,mu.loop==1?"REC":"LP",GOLD);
    else if(page==HATS)cv_text(right+5,7,&FONT_XS,"SEL",ICE);
    else if(page==RHYTHM)cv_text(right+5,7,&FONT_XS,"x2",ICE);
    if(hat_on)cv_rect(102,10,6,8,run_switch&&mu.hat_meter>.09f?C_WHITE:ICE);
    for(int i=0;i<3;i++){
        int u=113+i*42;
        cv_rect(u,11,35,6,RGB(34,53,58));cv_rect(u,11,(int)(mu.level[i]*35.f),6,hues[i]);
    }
    if(page==GROOVE){
        for(int lane=0;lane<2;lane++){
            unsigned mask=rhythm_mask(lane,mu.beat_count/4);
            int pos=lane?comp_position()/2:((mu.beat_count&7)*(hat[1]+1)+mu.phase*(hat[1]+1)/mu.beat_samples)&7;
            for(int i=0;i<8;i++){
                uint16_t c=(mask>>i)&1u?(lane?ICE:GOLD):RGB(41,58,60);
                cv_rect(5+29*i,23+lane*6,26,4,run_switch&&pos==i?C_WHITE:c);
            }
        }
    }else for(int i=0;i<16;i++)cv_rect(5+i*14+(i/4)*2,26,12,3,
        run_switch&&i==(mu.beat_count%4)*4+4*mu.phase/mu.beat_samples?C_WHITE:i%4?RGB(33,54,57):SUB);
    for(int i=0;i<4;i++){
        int k=page*4+i,u=i*59+31;const char *value=display_param(k,t);
        cv_text(u-text_w(&FONT_XS,param_name[k])/2,36,&FONT_XS,param_name[k],SUB);
        const felucca_font_t *font=text_w(&FONT_M,value)>54?&FONT_B:&FONT_M;
        cv_text(u-text_w(font,value)/2,50,font,value,page==MIX&&i<3?hues[i]:C_WHITE);
        int val=k==ANGLE?slice.angle:k==PARAMS&&!hat_on?0:setting(k);
        cv_rect(u-24,80,48,2,RGB(40,59,60));
        cv_rect(u-24,80,48*(val-minima[k])/(maxima[k]-minima[k]),2,LIME);
    }
    cv_blit(0,154);
}
void app_ui_init(void){
    touch_on(1);atlas_seed=-1;notice_end=0;lastdraw=0;show_panel();
}
void app_frame(void){
    panel_read();uint32_t now=plat_ms();
    if(now-lastdraw>=42u||!lastdraw){show_panel();lastdraw=now;}
    if(ann_on()&&ann_where()){
        char t[120],num[16];
        t[0]=0;append_text(t,titles[page]);append_text(t," ");
        append_text(t,patchname[patch]);append_text(t," ");append_text(t,sounds[sound]);
        append_text(t,run_switch?" PLAY":" STOP");
        append_text(t,hat_on?" HAT ON ":" HAT OFF ");
        append_text(t,groove_on?"GROOVE ":"BYPASS ");
        append_text(t,feels[groove[0]]);append_text(t," ");
        append_text(t,groove[1]?feels[groove[1]]:"FREE");
        append_text(t," CPU ");digits(num,clamp((int)plat_cpu_pct(),0,999));append_text(t,num);
        append_text(t," XRUN ");digits(num,clamp((int)plat_xruns(),0,99999));append_text(t,num);
        ann_say(t,0,ANN_NOW);
    }
    ann_tick(now);
}
#ifdef PLAT_HOST
int app_expect(const char *what,int *got){
    if(!strcmp(what,"running"))*got=run_switch;
    else if(!strcmp(what,"page"))*got=page;
    else if(!strcmp(what,"patch"))*got=patch;
    else if(!strcmp(what,"grain_hits"))*got=mu.grain_count;
    else if(!strcmp(what,"domain_hits"))*got=mu.domain_count;
    else if(!strcmp(what,"chords"))*got=mu.pad_count;
    else if(!strcmp(what,"grain_note"))*got=mu.midi[0];
    else if(!strcmp(what,"pressure7"))*got=touch_pressure(7);
    else if(!strcmp(what,"direction"))*got=edit.direction;
    else if(!strcmp(what,"sound"))*got=sound;
    else if(!strcmp(what,"hat_on"))*got=hat_on;
    else if(!strcmp(what,"groove_on"))*got=groove_on;
    else if(!strcmp(what,"hat_mask"))*got=rhythm_mask(0,mu.beat_count/4);
    else if(!strcmp(what,"comp_mask"))*got=rhythm_mask(1,mu.beat_count/4);
    else if(!strcmp(what,"hat_hits"))*got=mu.hat_hits;
    else if(!strcmp(what,"ghost_hits"))*got=mu.ghost_hits;
    else if(!strcmp(what,"offset"))*got=slice.offset;
    else if(!strcmp(what,"angle"))*got=slice.angle;
    else if(!strcmp(what,"loop"))*got=mu.loop;
    else if(!strcmp(what,"solo"))*got=edit.v[SOLO];
    else if(!strcmp(what,"keymask"))*got=mu.touched;
    else if(!strcmp(what,"trace"))*got=edit.trace;
    else return 0;
    return 1;
}
#endif
#ifdef PLAT_WEB
#undef __attribute__
/* Read-only telemetry for the browser's labels. The panel drives controls solely
 * via the same encoders/buttons/keys used by the firmware. */
__attribute__((used,visibility("default"))) int *slip_info(void){
    static int a[68];
    a[0]=page;a[1]=patch;a[2]=run_switch;a[3]=edit.trace;a[4]=edit.direction;
    a[5]=edit.octave;a[6]=mu.loop;a[7]=slice.angle;
    for(int i=0;i<3;i++){a[8+i]=(int)(mu.level[i]*100);a[11+i]=mu.midi[i];}
    a[14]=(int)(rock.stress*100);a[15]=mu.tick;
    for(int k=0;k<PARAMS;k++)a[16+k]=edit.v[k];
    a[48]=sizeof(Field)+sizeof(Music);a[49]=mu.grain_count;a[50]=mu.domain_count;
    a[51]=mu.pad_count;a[52]=mu.touched;a[53]=has_save;a[54]=mu.beat_count;
    a[55]=mu.loop_step%96;
    a[56]=sound;a[57]=hat_on;
    for(int i=0;i<4;i++)a[58+i]=hat[i];
    a[62]=run_switch?(int)(mu.hat_meter*100):0;
    for(int i=0;i<4;i++)a[63+i]=groove[i];
    a[67]=groove_on;
    return a;
}
#endif
