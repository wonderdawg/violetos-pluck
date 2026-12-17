#define main pluck_main
#include "pluck.c"
#undef main
#include <assert.h>
static void send_event(int k,int x,int y){gesture((Event){.kind=k,.x=x,.y=y,.ts=now()});}
static unsigned out[W*H];
int main(void){
 init();home();screen=out;render(out,2);launch_page();prepare_notes();
 send_event(1,355,1390);assert(mode==1&&fly);uint64_t t=fly;
 draw_lesson(t+510000);tick(t+800000);draw_lesson(t+800000);assert(!fly);
 for(int i=0;i<4;i++){tick(t+1020000+STRUM_US*i);assert(ring[i]);}
 for(int c=0;c<3;c++){
    send_event(1,208+152*c,304);assert(which==c);draw_lesson(now());
    for(int i=0;i<4;i++)if(chord[c][i]){
       int f=fingers_on[c][i],x=fingertip[f][0],y=fingertip[f][1],n=chord[c][i];
       assert(x>NUT_X-magnification(0)*fret_distance(n));
       assert(x<NUT_X-magnification(0)*fret_distance(n-1));
       assert(surface[(y-HY)*W+x]>0);
       assert(hits[y*W+x]);
    }
    send_event(1,644,130);assert(!visible);draw_lesson(now());
    send_event(1,644,130);assert(visible);
    send_event(1,115,421);send_event(2,115,800);send_event(3,115,811);
    for(int i=0;i<4;i++)assert(ring[i]&&requests[i]==c+1);
 }
 send_event(1,544,1434);assert(mode==2&&step==-1);
 for(int i=0;i<32;i++){
    send_event(1,132,465);send_event(2,132,759);send_event(3,132,830);
    assert(step==i&&which==bars[i/2]);
 }
 tick(beat_at+1);assert(step==32);
 send_event(1,360,1390);assert(automatic&&step==0);
 for(int i=1;i<=32;i++){tick(beat_at);assert(step==i);}
 assert(!automatic&&step==32);
 send_event(1,360,1390);assert(automatic&&step==0);
 send_event(1,360,1390);assert(!automatic&&step==0&&!beat_at);
 send_event(1,360,1390);assert(automatic&&step==1);
 send_event(1,557,1390);assert(automatic&&step==2);
 send_event(1,72,130);assert(mode==1);send_event(1,72,130);assert(!mode&&at_home);
 puts("Passed tutorial, hand targets, 4 strings, 3 chords, 32 strokes, automatic play, navigation.");
}
