// Pluck's native software renderer. Coordinates in millimetres, XY facing the viewer.
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "viewer.c"
#include "model.h"

#define W 720
#define H 1600
#define TILE 160
typedef struct {int16_t x,y,z,u,v; int8_t nx,ny,nz,id;} Vertex;
_Static_assert(sizeof(Vertex)==14,"mesh format");
typedef struct {float x,y,q,u,v,light,spec;} Point;
typedef struct {int w,h;const uint8_t *p;} Map;

#ifdef __APPLE__
__asm__(".section __TEXT,__const\n.p2align 4\n_model:\n.incbin \"model.bin\"\n.text");
#else
__asm__(".section .rodata\n.p2align 4\nmodel:\n.incbin \"model.bin\"\n.text");
#endif
extern const Vertex model[];
static const uint16_t *idx;
static Point pts[VERTICES];
static Map textures[4];
static uint32_t bg[W*H],tile[4*W*TILE];
static float depth[4*W*TILE];
static float sx,sy,sz;
static float shadow_w,shadow_h;
static int xmin_screen,xmax_screen,ymin_screen,ymax_screen;
static int hover;
static uint8_t hits[W*H];
static float power(float x){x*=x;x*=x;x*=x;return x*x;}
static int lo(int a,int b){return a<b?a:b;}
static int hi(int a,int b){return a>b?a:b;}
static int rgb(int r,int g,int b){return 0xff000000u|(lo(255,r)<<16)|(lo(255,g)<<8)|lo(255,b);}
static void init(void){
    idx=(const uint16_t*)(model+VERTICES);
    const uint8_t *base=(const uint8_t*)(idx+INDICES);
    textures[0]=(Map){640,960,base};
    textures[1]=(Map){384,384,base+640*960*3};
    textures[2]=(Map){256,256,base+(640*960+384*384)*3};
    textures[3]=textures[1];
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float u=(x-273)/765.f,v=(y-490)/1210.f;
        float f=fminf(1,sqrtf(u*u+v*v));
        int d=21*f*f+2*f;
        bg[y*W+x]=rgb(255-d,254-d,250-d);
    }
}
static void project(void){
    float top=1e5f;
    float l=1e5f,r=-1e5f,low=-1e5f,tx=0;
    sz=zoom*.99f;
    for(int i=0;i<VERTICES;i++){
        Vertex v=model[i];
        Vec a=rot(v.x/60.f,v.y/60.f+205,v.z/60.f+26);
        Vec n=rot(v.nx/127.f,v.ny/127.f,v.nz/127.f);
        float q=1450.f/(1450.f-a.z);
        float x=a.x*sz*q,y=-a.y*sz*q;top=fminf(top,y);
        l=fminf(x,l);r=fmaxf(x,r);
        if(y>low){low=y;tx=x;}
        float diff=fmaxf(0,-.49f*n.x+.69f*n.y+.53f*n.z);
        float rim=power(fmaxf(0,.81f*n.x+.15f*n.y+.56f*n.z));
        float key=power(fmaxf(0,-.72f*n.x+.29f*n.y+.63f*n.z));
        float strip=power(fmaxf(0,.84f*n.x-.25f*n.y+.475f*n.z));
        float lum=.68f+.56f*diff;
        float spec=(rim*.79f+strip+key*.65f);
        switch(v.id){
          case 0: lum+=.04f;spec=15+spec*40;break;
          case 1: spec*=133;lum+=.055f;break;
          case 2: lum+=.16f;spec=21+spec*28;break;
          case 3: spec*=12;break;
          case 4: lum=.89f+.22f*diff;spec*=42;break;
          case 5: case 6: lum=.49f+.48f*diff+.26f*power(n.z);spec*=185;break;
          case 9: case 10: lum=.8f;spec=0;break;
          default:spec*=38;
        }
        pts[i]=(Point){x,y,q,v.u/8192.f*q,v.v/8192.f*q,lum,spec};
    }
    float ox=W*.5f+pan_x,oy=H*.5f+pan_y;
    // Keep a finger-sized part reachable at the edge without rescaling.
    ox=clamp(ox,95-r,W-95-l);oy=clamp(oy,164-low,H-155-top);
    pan_x=ox-W*.5f;pan_y=oy-H*.5f;
    xmin_screen=hi(0,(int)(ox+l)-2);xmax_screen=lo(W,(int)(ox+r)+3);
    ymin_screen=hi(0,(int)(oy+top)-2);ymax_screen=lo(H,(int)(oy+low)+3);
    for(int i=0;i<VERTICES;i++){pts[i].x+=ox;pts[i].y+=oy;}
    Vec b=rot(0,-236,-8);
    sx=ox+.18f*tx+.35f*b.x*sz+.47f*(l+r)*.5f;
    sy=oy+low+49*sz;
    shadow_w=fmaxf(120*sz,(r-l)*.47f);shadow_h=27*sz;
}
static int grabbed(int x,int y){
    y-=hover;
    for(int j=hi(0,y-32);j<=lo(H-1,y+32);j+=2)
        for(int i=hi(0,x-32);i<=lo(W-1,x+32);i+=2)
            if(hits[j*W+i])return 1;
    return 0;
}
static inline uint32_t shade(int id,float u,float v,float q,float lit,float spec){
    unsigned col=colors[id];
    if(id<4){
        Map m=textures[id];float iq=1.f/q;
        u*=iq;v*=iq;
        int x=lo(m.w-1,(int)((u-floorf(u))*m.w)),y=lo(m.h-1,(int)((v-floorf(v))*m.h));
        const unsigned char *p=m.p+3*(y*m.w+x);
        return rgb(p[0]*lit+spec,p[1]*lit+spec,p[2]*lit+spec);
    }
    return rgb((col>>16)*lit+spec,((col>>8)&255)*lit+spec,(col&255)*lit+spec);
}
// Scan-convert to a short band, so even the four-sample resolve has a bounded working set.
static void triangle(int i,int y0,int samples){
    const Point *a=pts+idx[i],*b=pts+idx[i+1],*c=pts+idx[i+2];
    int id=model[idx[i]].id;
    float ymin=fminf(a->y,fminf(b->y,c->y)),ymax=fmaxf(a->y,fmaxf(b->y,c->y));
    if(ymax<=y0||ymin>=y0+TILE)return;
    float ax=a->x,ay=a->y,bx=b->x-ax,by=b->y-ay,cx=c->x-ax,cy0=c->y-ay;
    float area=bx*cy0-by*cx;
    if(fabsf(area)<.00001f||(area>=0&&id!=9))return;
    int y1=hi(y0*samples,ceilf(ymin*samples-.5f)),y2=lo((y0+TILE)*samples,ceilf(ymax*samples-.5f));
    if(y2<=y1)return;
    float inv=1.f/area,step=1.f/samples;
    float db=cy0*inv*step,dc=-by*inv*step;
    const Point *t=a,*m=b,*d=c,*tmp;
    if(t->y>m->y){tmp=m;m=t;t=tmp;}
    if(m->y>d->y){tmp=d;d=m;m=tmp;}
    if(t->y>m->y){tmp=m;m=t;t=tmp;}
    float slope=(d->x-t->x)/(d->y-t->y);
    for(int y=y1;y<y2;y++){
        float yy=(y+.5f)*step;
        const Point *p=yy<m->y?t:d;
        float s=t->x+(yy-t->y)*slope,e=m->x+(yy-m->y)*(p->x-m->x)/(p->y-m->y);
        int xmin=hi(0,ceilf(fminf(s,e)*samples-.5f)),xmax=lo(W*samples,ceilf(fmaxf(s,e)*samples-.5f));
        if(xmin>=xmax)continue;
        float dx=(xmin+.5f)*step-ax,dy=yy-ay;
        float w=(dx*cy0-dy*cx)*inv,k=(dy*bx-dx*by)*inv;
        int j=(y-y0*samples)*W*samples+xmin;
        for(int x=xmin;x<xmax;x++,j++,w+=db,k+=dc){
            float h=1-w-k;
#define MIX(attr) (a->attr*h+b->attr*w+c->attr*k)
            float q=MIX(q);
            if(q<=depth[j])continue;
            depth[j]=q;
            tile[j]=shade(id,MIX(u),MIX(v),q,MIX(light),MIX(spec));
#undef MIX
        }
    }
}
static unsigned avg4(unsigned a,unsigned b,unsigned c,unsigned d){
    unsigned m=0xff00ff;
    return 0xff000000u|((((a&m)+(b&m)+(c&m)+(d&m))>>2)&m)|((((a&0xff00)+(b&0xff00)+(c&0xff00)+(d&0xff00))>>2)&0xff00);
}
static void render(uint32_t *out,int quality){
    project();
    memcpy(out,bg,sizeof(bg));memset(hits,0,sizeof(hits));
    for(int y=hi(0,sy-2*shadow_h);y<lo(H,sy+2*shadow_h);y++){
        float v=(y-sy)/shadow_h;
        for(int x=hi(0,sx-2*shadow_w);x<lo(W,sx+2*shadow_w);x++){
            float u=(x-sx)/shadow_w,a=fmaxf(0,1-v*v-u*u),b=fmaxf(0,1-(v*v+u*u)*.29f);
            unsigned shadow=29*a*a+16*b*b;
            out[y*W+x]-=shadow*0x10101;
        }
    }
    for(int y=0;y<H;y+=TILE){
        if(y+TILE<=ymin_screen||y>=ymax_screen)continue;
        memset(depth,0,W*TILE*quality*quality*sizeof(float));
        for(int i=0;i<INDICES;i+=3)triangle(i,y,quality);
        for(int j=0;j<TILE;j++)for(int x=xmin_screen;x<xmax_screen;x++){
            unsigned *p=&out[(y+j)*W+x],f=*p;
            if(quality==1){if(depth[j*W+x]){*p=tile[j*W+x];hits[(y+j)*W+x]=1;}}
            else{
                int k=4*W*j+2*x;
#define SAMPLE(n) (depth[n]?tile[n]:f)
                hits[(y+j)*W+x]=depth[k]||depth[k+1]||depth[k+W*2]||depth[k+W*2+1];
                *p=avg4(SAMPLE(k),SAMPLE(k+1),SAMPLE(k+W*2),SAMPLE(k+W*2+1));
#undef SAMPLE
            }
        }
    }
}
#ifdef HOST
int main(int argc,char **argv){
    init();home();if(argc==7)view(atof(argv[1]),atof(argv[2]),atof(argv[3]),atof(argv[4]),atof(argv[5]),atof(argv[6]));
    static uint32_t out[W*H];render(out,2);fwrite(out,1,sizeof(out),stdout);return 0;
}
#endif
