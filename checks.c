#define main violet_main
#include "pluck.c"
#undef main
#include <assert.h>
static void touch(int k,int x,int y,int tm){
    gesture((Event){.kind=k,.x=x,.y=y,.ts=tm});
}
int main(void){
    static uint32_t frame[W*H];init();home();render(frame,2);
    printf("Model bounds %d..%d x %d..%d\n",xmin_screen,xmax_screen,ymin_screen,ymax_screen);
    assert(xmin_screen>20&&xmax_screen<W-20&&ymax_screen-ymin_screen<400);
    assert(grabbed(195,800)&&!grabbed(350,380));
    for(int delay=10000;delay<600000;delay+=480000){
        reset_input();home();render(frame,2);
        double x=pan_x,y=pan_y;
        touch(1,195,800,1000);touch(2,305,588,delay);touch(3,305,588,delay+1000);
        assert(pan_x==x+110&&pan_y==y-212);
        render(frame,2);assert(grabbed(305,588));
    }
    reset_input();home();render(frame,2);
    Vec normal=rot(0,0,1);touch(1,290,380,1000);touch(2,401,380,600000);touch(3,401,380,601000);
    printf("normal x %.3f -> %.3f, y %.3f -> %.3f\n",normal.x,rot(0,0,1).x,normal.y,rot(0,0,1).y); assert(rot(0,0,1).x>normal.x+.25&&fabs(rot(0,0,1).y-normal.y)<.0001);
    home();pinch(2,40,20,90,96,M_PI/2);assert(zoom==2&&fabs(pan_x-14)<.001&&fabs(pan_y-190)<.001);
    for(int i=0;i<12;i++){turn(51,-5);render(frame,1);}
    reset_input();home();
    contacts((Event){.slot=0,.kind=10,.x=210,.y=800});
    contacts((Event){.slot=1,.kind=10,.x=510,.y=800});
    contacts((Event){.slot=0,.kind=11,.x=150,.y=800});
    contacts((Event){.slot=1,.kind=11,.x=570,.y=800});
    assert(fabs(zoom-1.4)<.001);
    contacts((Event){.slot=0,.kind=12,.x=150,.y=800});
    double old=pan_y;
    contacts((Event){.slot=1,.kind=11,.x=570,.y=675});
    assert(fabs(pan_y-old+125)<.001);
    contacts((Event){.slot=1,.kind=12,.x=570,.y=675});
    assert(!multi&&!down);
    puts("OK");
}
