// The fretboard is viewed head-on in the lesson. Project dots through the
// same perspective transform as the mesh, including the string taper.
#define NECK_Y 626
#define NUT_X 600
#define NECK_SCALE 7.45
static double fret_distance(int n){return 381.*(1-exp2(-n/12.));}
static double magnification(double d){return NECK_SCALE*.99*1450./(1450-26-7.6-d*4.3/381);}
static int nut_pan(void){return (int)round(NUT_X-W*.5-205*magnification(0));}
static int string_y(int i,int x){
    double dist=(NUT_X-x)/magnification(0);
    return (int)round(NECK_Y+(i-1.5)*(9+4*dist/381)*magnification(dist));
}
static int on_fret(int n){
    double d=fret_distance(n)-5.6;
    return (int)round(W*.5+nut_pan()+(205-d)*magnification(d));
}
static int fingertip[4][2];
static void positions(int c){
    for(int i=0;i<4;i++)if(chord[c][i]){
        int f=fingers_on[c][i],x=on_fret(chord[c][i]);
        if(c==2&&f==1)x+=47;
        if(c==2&&f==2)x-=19;
        fingertip[f][0]=x;fingertip[f][1]=string_y(i,x);
    }
}
// Posed left hand, skinned offline from the WebXR generic hand (WebXR-LICENSE).
#include "skin.h"
#ifdef __APPLE__
__asm__(".section __TEXT,__const\n.p2align 4\n_skin:\n.incbin \"hand.bin\"\n.text");
#else
__asm__(".section .rodata\n.p2align 4\nskin:\n.incbin \"hand.bin\"\n.text");
#endif
typedef struct {float x,y,z,nx,ny,nz;} JointVertex;
extern const struct Skin { JointVertex pose[3][NV]; uint16_t faces[NT][3]; } skin;
#define HY 358
#define HEND 1280
static float surface[(HEND-HY)*W];
static unsigned tint[(HEND-HY)*W];
static void make_hand(int c){
    positions(c);
    const JointVertex *m=skin.pose[c];
    for(int k=0;k<(HEND-HY)*W;k++)surface[k]=-10000;
    for(int i=0;i<NT;i++){
        const uint16_t *f=skin.faces[i];
        JointVertex a=m[f[0]],b=m[f[1]],d=m[f[2]];
        int l=hi(0,floorf(fminf(a.x,fminf(b.x,d.x)))),r=lo(W-1,ceilf(fmaxf(a.x,fmaxf(b.x,d.x))));
        int t=hi(HY,floorf(fminf(a.y,fminf(b.y,d.y)))),u=lo(HEND-1,ceilf(fmaxf(a.y,fmaxf(b.y,d.y))));
        float bx=b.x-a.x,by=b.y-a.y,dx=d.x-a.x,dy=d.y-a.y;
        float det=bx*dy-by*dx;if(fabsf(det)<1e-5f)continue;
        for(int y=t;y<=u;y++)for(int x=l;x<=r;x++){
            float v=((x-a.x)*dy-(y-a.y)*dx)/det,w=((y-a.y)*bx-(x-a.x)*by)/det,h=1-v-w;
            if(v<0||w<0||h<0)continue;
#define ATTR(key) (h*a.key+v*b.key+w*d.key)
            float z=ATTR(z);
            int k=(y-HY)*W+x;
            if(z<=surface[k])continue;
            surface[k]=z;
            float nx=ATTR(nx),ny=ATTR(ny),nz=ATTR(nz);
#undef ATTR
            if(nz<0){nx=-nx;ny=-ny;nz=-nz;}
            float light=clamp(-.55f*nx-.55f*ny+.64f*nz,0,1);
            float rim=1-nz;rim*=rim;
            unsigned col=blend(0x80564b,0xffd6b7,53+202*light);
            tint[k]=blend(col,0xfff7ee,clamp(220*rim+106*light*light,0,255));
        }
    }
    // Occlusion from the neighboring fingers and a soft edge at depth breaks.
    for(int y=HY+1;y<HEND-1;y++)for(int x=1;x<W-1;x++){
        int k=(y-HY)*W+x;
        float z=surface[k];
        if(z<-9000)continue;
        float occlusion=0;
        for(int r=6;r<=48;r*=2){
            if(x<r||x>=W-r||y<HY+r||y>=HEND-r)continue;
            int off[]={r,W*r,W*r+r,W*r-r};
            for(int j=0;j<4;j++){
                float a=surface[k-off[j]]-z,b=surface[k+off[j]]-z;
                occlusion+=clamp((a-r*.9)/(r*1.6),0,1)+clamp((b-r*.9)/(r*1.6),0,1);
            }
        }
        unsigned col=blend(tint[k],0x562725,lo(159,occlusion*13));
        if(z-fminf(fminf(surface[k-1],surface[k+1]),fminf(surface[k-W],surface[k+W]))>50)
            col=blend(col,0xfff7ea,183);
        tint[k]=col;
    }
}
static void paint_hand(int alpha){
    for(int y=HY;y<HEND;y++){
        float a=clamp((HEND-y)/320.,0,1);
        int fade=alpha*a*a*(3-2*a);
        for(int x=0;x<W;x++){
            int k=(y-HY)*W+x;
            if(surface[k]<-9000||(surface[k]<0&&hits[y*W+x]))continue;
            float near=clamp((surface[k]-160)/220.,0,1);
            dot(x,y,tint[k],fade*(1-.28*near));
        }
    }
}
