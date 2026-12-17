#include "type.h"
#ifdef __APPLE__
__asm__(".section __TEXT,__const\n.p2align 4\n_type_mask:\n.incbin \"type.bin\"\n.text");
#else
__asm__(".section .rodata\n.p2align 4\ntype_mask:\n.incbin \"type.bin\"\n.text");
#endif
extern const unsigned char type_mask[];
enum {INK=0x31221c,MUTE=0x776454,ACCENT=0xd95823,CREAM=0xfffaf0,SOFT=0xece6dd};
static unsigned *screen;
static inline uint32_t blend(unsigned a,unsigned b,int t){
    if(t>=255)return b|0xff000000;
    if(t<=0)return a;
    return 0xff000000u|(((((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8)&0xff00ff))|
           ((((a&0xff00)*(256-t)+(b&0xff00)*t)>>8)&0xff00);
}
static void dot(int x,int y,unsigned c,int alpha){
    if((unsigned)x<W&&(unsigned)y<H){
        unsigned *p=screen+y*W+x;*p=blend(*p,c,alpha);
    }
}
static void label(int id,int x,int y,unsigned c){
    struct LabelSize l=labels[id];
    const uint8_t *p=type_mask+l.offset;
    for(int j=0;j<l.h;j++)for(int i=0;i<l.w;i++){
        int a=*p++;if(a)dot(x+i-l.w/2,y+j-l.h/2,c,a);
    }
}
static void disc(int x,int y,float radius,unsigned col,int alpha){
    int n=radius+1;
    for(int j=-n;j<=n;j++)for(int i=-n;i<=n;i++){
        float d=radius+.5f-sqrtf(i*i+j*j);
        if(d>0)dot(x+i,y+j,col,d>=1?alpha:alpha*d);
    }
}
static void line(int x,int y,int u,int v,float r,unsigned c){
    int n=hi(abs(x-u),abs(y-v));
    if(!n){disc(x,y,r,c,255);return;}
    for(int i=0;i<=n;i++)disc(x+(u-x)*i/n,y+(v-y)*i/n,r,c,255);
}
static void pill(int x,int y,int w,int h,unsigned col){
    for(int j=-h/2;j<h/2;j++){
        int half=w/2-h/2+(int)roundf(sqrtf(h*h/4.f-(j+.5f)*(j+.5f)));
        for(int i=x-half;i<x+half;i++)dot(i,y+j,col,255);
    }
}
static void sun(int x,int y){
    for(int i=0;i<12;i++){
        float a=i*.5235988f;
        line(x+39*cosf(a),y+39*sinf(a),x+49*cosf(a),y+49*sinf(a),3,ACCENT);
    }
    disc(x,y,28,0xf5a135,255);
}
static void wave(int x,int y,unsigned c){
    const int heights[]={5,13,19,10,4};
    for(int i=0;i<5;i++)line(x-18+9*i,y-heights[i],x-18+9*i,y+heights[i],2.5f,c);
}

static void play_icon(int x,int y,int r,int pause){
    disc(x,y,r,INK,255);
    if(pause){
        for(int i=-1;i<=1;i+=2)line(x+i*12,y-18,x+i*12,y+18,6,CREAM);
    }else{
        for(int dy=-r*.36;dy<=r*.36;dy++){
            int span=(int)(r*.408-1.68*abs(dy));
            for(int dx=-r*.21;dx<span;dx++)dot(x+dx,y+dy,CREAM,255);
        }
    }
}
static void eye(int x,int y,int visible){
    for(int i=-29;i<=29;i++){
        int h=round(18*cosf(i*.054165));
        disc(x+i,y+h,2.4f,INK,255);disc(x+i,y-h,2.4f,INK,255);
    }
    disc(x,y,9,INK,255);
    if(!visible)line(x-25,y-25,x+25,y+25,3,INK);
}
