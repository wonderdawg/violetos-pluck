#include "graphics.c"
#include "sound.c"
#include "hand.c"
// A two-beat beginner arrangement. C, F and G in order of finger count.
static const unsigned char bars[16]={0,0,0,0,1,1,0,0,1,1,0,0,0,2,0,0};
static int mode,which,visible=1,step=-1,automatic,playing,prev_y,tracking,touched=-1;
static int need_neck=1,hand_pose=-1,auto_index;
static uint64_t fly,sweep,beat_at,ring[4],last_frame;
static unsigned neck[W*H];
#define STRUM_US 65000ull
#define BEAT_US 800000ull
static void clear_notes(void){
    memset(ring,0,sizeof(ring));sweep=beat_at=0;tracking=automatic=playing=0;
    for(int i=0;i<4;i++)atomic_store(&requests[i],0);
    atomic_store(&silence,1);
}
static void back_home(void){
    clear_notes();mode=0;fly=0;step=-1;touched=-1;visible=1;
    home();reset_input();hover=0;
}
static void sound_string(int i,uint64_t t){ring[i]=t;note(which,i);}
static void demonstrate(uint64_t t){
    sweep=t;auto_index=0;
}
static void lesson(int c,uint64_t t,int animate){
    clear_notes();step=-1;mode=1;which=c;touched=-1;
    if(animate){home();fly=t;need_neck=1;reset_input();hover=0;}
    else demonstrate(t+150000);
}
static void strum_beat(uint64_t t){
    if(++step>=32){playing=automatic=0;beat_at=sweep=0;return;}
    which=bars[step/2];playing=1;
    demonstrate(t);
    beat_at=t+BEAT_US;
}
static int tick(uint64_t t){
    int dirty=0;
    if(fly&&t>=fly+780000){fly=0;demonstrate(t+220000);dirty=1;}
    if(beat_at&&t>=beat_at){
        if(automatic)strum_beat(t-beat_at>120000?t:beat_at);
        else {beat_at=0;if(step==31){playing=0;step=32;}}
        dirty=1;
    }
    if(sweep&&t>=sweep){
        while(auto_index<4&&t>=sweep+auto_index*STRUM_US){
            sound_string(auto_index++,t);dirty=1;
        }
        if(t>=sweep+340000){sweep=0;dirty=1;}
    }
    int activity=fly!=0||(sweep&&t>=sweep);
    for(int i=0;i<4;i++)if(ring[i]){
        if(t-ring[i]>355000){ring[i]=0;dirty=1;}
        else activity=1;
    }
    if(activity&&t-last_frame>=24000)dirty=1;
    return dirty;
}
static int wait_ms(void){
    if(fly||sweep)return 12;
    for(int i=0;i<4;i++)if(ring[i])return 22;
    return beat_at?30:-1;
}

static void tabs(int y,int active){
    for(int j=0;j<3;j++){
        int x=360+152*(j-1);
        if(active==j)disc(x,y,54,INK,255);
        label(L_tabC+j,x,y,active==j?CREAM:INK);
    }
}
static void launch_page(void){
    sun(360,263);label(L_title,360,408,INK);
    tabs(1160,0);play_icon(360,1385,77,0);
}
static void flight(uint64_t t){
    double f=clamp((double)(t-fly)/780000,0,1);
    f=f*f*(3-2*f);
    double m=1+(NECK_SCALE-1)*f,angle=1-f;
    double pivot=(f*205*magnification(0)*m/NECK_SCALE);
    view(m,-7*angle+f*(NUT_X-360)-pivot,-18*angle+f*(NECK_Y-800),-29*angle,12*angle,-90+11*angle);
    render(screen,1);
}
static void titlebar(void){
    line(84,112,65,131,3,INK);line(65,131,84,150,3,INK);
    sun(360,151);
    eye(644,131,visible);
    tabs(304,which);
}
static void paint_strings(uint64_t t){
    for(int i=0;i<4;i++){
        int lit=ring[i]!=0;
        if(lit){
            float dt=(t-ring[i])*1e-6f,a=expf(-7*dt),vib=9*a*sinf(dt*74);
            for(int x=0;x<NUT_X;x++){
                int y=string_y(i,x)+(int)(vib*sinf((NUT_X-x)*.0043f));
                for(int dy=-14;dy<=14;dy++)
                    dot(x,y+dy,abs(dy)<4?0xffcc64:0xff861d,(abs(dy)<4?245:110)*(1-abs(dy)/15.f)*a);
            }
        }
    }
    if(visible)paint_hand(192);
    for(int i=0;i<4;i++)if(chord[which][i]){
        int f=fingers_on[which][i],x=fingertip[f][0],y=fingertip[f][1];
        disc(x,y,41,0xffcf86,85);disc(x,y,32,CREAM,255);
        disc(x,y,28,0xd94b12,255);label(L_num1+f-1,x,y,0xffffff);
    }
    if(sweep&&t>=sweep){
        float a=clamp((t-sweep)/260000.,0.,1.);
        int y=string_y(0,107)+a*304;
        int base=hi(486,y-109);
        for(int v=base;v<=y;v++){
            int strength=255-(y-v)*2;
            for(int x=104;x<=110;x++)dot(x,v,0xffd57c,strength);
        }
        disc(107,y,24,0xffcd7a,112);disc(107,y,15,CREAM,255);disc(107,y,11,0xfe8823,255);
    }
}
static void draw_lesson(uint64_t t){
    last_frame=t;
    if(fly){flight(t);return;}
    if(need_neck){
        view(NECK_SCALE,nut_pan(),NECK_Y-800,0,0,-90);
        render(neck,2);need_neck=0;
    }
    if(hand_pose!=which){make_hand(which);hand_pose=which;}
    memcpy(screen,neck,sizeof(neck));
    titlebar();paint_strings(t);

    if(mode==2){
        for(int i=0;i<16;i++){
            int x=90+36*i;
            pill(x,1250,26,10,step>=0&&i<=step/2?ACCENT:0xddd5c8);
        }
    }
    wave(163,1390,INK);
    if(atomic_load(&sound_error))line(140,1367,186,1413,3,ACCENT);
    play_icon(360,1390,76,automatic);
    line(548,1371,567,1390,3,INK);line(567,1390,548,1409,3,INK);
}
static void crossing(int x,int y,int previous,uint64_t t){
    int forward=y>previous;
    for(int j=0;j<4;j++){
        int i=forward?j:3-j,at=string_y(i,x);
        if((previous<at&&y>=at)||(previous>at&&y<=at)){
            if(touched!=i)sound_string(i,t);
            touched=-1;
        }
    }
}
static int lesson_input(Event e){
    if(e.kind>3||e.kind<1)return 0;
    int x=e.x,y=e.y;uint64_t t=now();
    if(e.kind==1){
        touched=-1;
        if(y<205&&x<155){
            if(mode==2)lesson(which,t,0);
            else back_home();
            return 1;
        }
        if(fly)return 0;
        if(y<205&&x>565){visible=!visible;return 1;}
        if(y>=225&&y<388&&x>=132&&x<588){
            lesson((x-132)/152,t,0);return 1;
        }
        if(y>1290&&y<1500){
            if(abs(x-163)<76){
                if(mode==2)lesson(which,t,0);
                else demonstrate(t);
            }else if(abs(x-360)<98){
                if(automatic)clear_notes();
                else {
                    clear_notes();
                    if(mode==1||step>=31)step=-1;
                    mode=2;automatic=1;strum_beat(t);
                }
            }else if(abs(x-557)<76){
                if(mode==1&&which<2)lesson(which+1,t,0);
                else if(mode==1){clear_notes();mode=2;step=-1;which=0;}
                else {
                    int resume=automatic;
                    clear_notes();
                    step=step>=30?-1:step<0?-1:2*(step/2+1)-1;
                    automatic=resume;strum_beat(t);
                }
            }
            return 1;
        }
        if(y<295||y>1035)return 0;
        if(mode==2){
            if(automatic){tracking=1;prev_y=y;return 0;}
            if(step>=32)step=-1;
            tracking=2;prev_y=y;return 0;
        }
        sweep=0;tracking=1;prev_y=y;
        for(int i=0;i<4;i++)if(abs(y-string_y(i,x))<24){touched=i;sound_string(i,t);return 1;}
        return 0;
    }
    if(!tracking)return 0;
    if(e.kind==3&&x==0&&y==0){tracking=0;return 0;}
    if(mode==2&&tracking==2&&y-prev_y>30&&y>=string_y(0,x)){
        strum_beat(t);tracking=0;return 1;
    }
    if(tracking==1){
        crossing(x,y,prev_y,t);prev_y=y;
        if(touched>=0&&abs(y-string_y(touched,x))>30)touched=-1;
    }
    if(e.kind==3)tracking=0;
    return 1;
}
