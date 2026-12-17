// VioletOS user app. A single input loop coalesces moves before each frame.
#include "render.c"
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>

typedef struct {uint64_t ts;uint16_t kind,slot;int32_t x,y,val;} Event;
_Static_assert(sizeof(Event)==24,"Violet input");
typedef struct {int x,y,active;} Finger;
static Finger fingers[16];
static int multi,down,pan,moved,px,py,firstx,firsty,lastx,lasty,focus=1;
static uint64_t start,lasttap;
static uint64_t now(void){
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1000000ull+t.tv_nsec/1000;
}
static void reset_input(void){
    memset(fingers,0,sizeof(fingers));
    down=multi=pan=moved=0;
    lasttap=0;
}
#include "lesson.c"
static int contacts(Event e){
    if(e.slot>=16)return 0;
    int count=0;
    Finger *a=NULL,*b=NULL,*p=&fingers[e.slot];
    for(int i=0;i<16;i++)if(fingers[i].active){
        if(!count)a=&fingers[i];else if(count==1)b=&fingers[i];
        count++;
    }
    if(e.kind==11&&count==2&&p->active){
        double x=(a->x+b->x)*.5,y=(a->y+b->y)*.5;
        double dx=b->x-a->x,dy=b->y-a->y;
        p->x=e.x;p->y=e.y;
        double u=(a->x+b->x)*.5,v=(a->y+b->y)*.5;
        double ex=b->x-a->x,ey=b->y-a->y;
        double l=hypot(dx,dy),n=hypot(ex,ey);
        if(l<14||n<14)return 0;
        double angle=atan2(dy*ex-dx*ey,dx*ex+dy*ey);
        pinch(n/l,x-W/2,y-H/2,u-W/2,v-H/2,angle);
        return 1;
    }
    // Keep the surviving contact attached after a pinch, even if the first
    // finger lifted. Ignore the duplicate primary stream until both lift.
    if(multi&&count==1&&e.kind==11&&p->active){
        pinch(1,0,0,e.x-p->x,e.y-p->y,0);
        p->x=e.x;p->y=e.y;
        return 1;
    }
    if(e.kind==10&&!p->active)count++;
    if(e.kind==12&&p->active)count--;
    *p=(Finger){e.x,e.y,e.kind!=12};
    if(count>=2){if(hover){pan_y+=hover;hover=0;}multi=1;down=0;lasttap=0;}
    if(count==0)multi=0;
    return 0;
}
static int gesture(Event e){
    if(e.kind==7){
        if(e.val==3)exit(0);
        if(e.val==1||e.val==2){
            focus=e.val==1;reset_input();
            back_home();
            return focus;
        }
    }
    if(mode)return lesson_input(e);
    if(e.kind==1&&!at_home&&e.x>515&&e.y>85&&e.y<195){
        lesson(0,now(),1);return 1;
    }
    if(e.kind==1&&at_home&&abs(e.x-360)<98&&e.y>1320&&e.y<1478){
        lesson(0,now(),1);return 1;
    }
    if(e.kind==1&&at_home&&e.y>1085&&e.y<1235&&e.x>=132&&e.x<588){
        lesson((e.x-132)/152,now(),1);return 1;
    }
    if(e.kind>=10&&e.kind<=12)return contacts(e);
    if(multi||e.kind<1||e.kind>3)return 0;
    uint64_t t=e.ts?e.ts:now();
    if(e.kind==1){
        if(e.y>=H-112)return 0;
        down=1;pan=grabbed(e.x,e.y);moved=0;firstx=px=e.x;firsty=py=e.y;start=t;
        return 0;
    }
    if(!down)return 0;
    if(e.kind==3){
        down=0;
        if(e.x==0&&e.y==0){e.x=px;e.y=py;}
        if(moved&&(px!=e.x||py!=e.y)){
            if(pan)pinch(1,0,0,e.x-px,e.y-py,0);
            else turn(e.x-px,e.y-py);
            lasttap=0;return 1;
        }
        if(!moved&&t-start<310000){
            if(lasttap&&t-lasttap<400000&&abs(e.x-lastx)+abs(e.y-lasty)<92){
                if(zoom>1.05||zoom<.95||!pan)home();
                else{
                    double x=e.x-W*.5,y=e.y-H*.5;
                    pinch(2.45,x,y,0,0,0);
                }
                lasttap=0;return 1;
            }
            lasttap=t;lastx=e.x;lasty=e.y;
        }else lasttap=0;
        return 0;
    }
    if(!moved){
        if(abs(e.x-firstx)+abs(e.y-firsty)<6)return 0;
        moved=1;
    }
    int dx=e.x-px,dy=e.y-py;
    if(hover){pan_y+=hover;hover=0;}
    if(pan)pinch(1,0,0,dx,dy,0);
    else turn(dx,dy);
    px=e.x;py=e.y;
    return dx||dy;
}
// Move only the settled instrument over its stationary shadow. No continuous
// mesh rendering or input polling when zoomed, manipulated or out of focus.
static uint32_t resting[W*400];
static uint64_t idle_since;
static void present_hover(uint32_t *buf,int scr){
    double phase=(now()-idle_since)*(6.283185307179586/4900000.);
    int offset=(int)round(6*sin(phase));
    if(offset==hover)return;
    hover=offset;
    int rows=ymax_screen-ymin_screen;
    int start_y=ymin_screen-7;
    memcpy(buf+start_y*W,bg+start_y*W,sizeof(*buf)*(rows+14)*W);
    memcpy(buf+(ymin_screen+hover)*W,resting,sizeof(*buf)*rows*W);
    uint32_t r[6]={0,start_y,W,rows+14,0,0};
    (void)write(scr,r,sizeof(r));
}
int main(void){
    int scr=open("/dev/violet/screen",O_RDWR),ev=open("/dev/violet/events",O_RDONLY);
    uint32_t info[6]={0},rect[6]={0,0,W,H,0,0};
    if(scr<0||ev<0||ioctl(scr,0x5601,info)||info[0]!=W||info[1]!=H||info[5]<W*H*4)return 1;
    uint32_t *buf=mmap(NULL,info[5],PROT_READ|PROT_WRITE,MAP_SHARED,scr,0);
    if(buf==MAP_FAILED)return 2;
    int sys=open("/dev/violet/sys",O_RDWR);
    if(sys>=0){
        char answer[64];const char cmd[]="multitouch 1\n";
        if(write(sys,cmd,sizeof(cmd)-1)>0)read(sys,answer,sizeof(answer));
        close(sys);
    }
    init();home();screen=buf;
    prepare_notes();
    pthread_t audio;
    if(pthread_create(&audio,NULL,audio_thread,NULL))atomic_store(&sound_error,1);
    else pthread_detach(audio);
    int dirty=1,settle=0,idle=0;
    struct pollfd f={.fd=ev,.events=POLLIN};
    while(1){
        if(mode&&focus)dirty|=tick(now());
        if(dirty&&focus){
            if(mode){idle=settle=0;draw_lesson(now());}
            else{
            int q=down||multi?1:2;
            hover=0;render(buf,q);
            idle=at_home&&ymax_screen-ymin_screen<=400&&ymin_screen>7&&ymax_screen<H-7;
            if(idle){
                memcpy(resting,buf+ymin_screen*W,(ymax_screen-ymin_screen)*W*sizeof(*buf));
                idle_since=now();
            }
            if(at_home)launch_page();
            else if(!down&&!multi){play_icon(606,138,49,0);}
            settle=q==1;
            }
            for(int y=1586;y<1590;y++)for(int x=312;x<408;x++)buf[y*W+x]=0xffb3b3b3;
            if(write(scr,rect,sizeof(rect))!=sizeof(rect))return 3;
        }
        dirty=0;
        int animate=idle&&at_home&&focus&&!down&&!multi;
        int ok=poll(&f,1,animate?70:mode&&focus?wait_ms():-1);
        if(!ok&&animate){present_hover(buf,scr);continue;}
        if(!ok&&mode)continue;
        if(ok<0&&errno==EINTR)continue;
        if(ok<1)break;
        for(int n=0;n<64;n++){
            Event e;
            if(read(ev,&e,sizeof(e))!=sizeof(e))return 4;
            dirty|=gesture(e);
            if(!down&&!multi&&settle)dirty=1;
            if(poll(&f,1,0)<=0)break;
        }
    }
    return 0;
}
