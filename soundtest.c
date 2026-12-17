#define main pluck_main
#include "pluck.c"
#undef main
int main(void){
 prepare_notes();
 for(int c=0;c<3;c++)for(int s=0;s<4;s++)fwrite(samples[c][s],2,LENGTH,stdout);
}
