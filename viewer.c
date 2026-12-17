// View state in screen coordinates. Local model axes are Y up and Z toward us.
typedef struct {float x,y,z;} Vec;
static Vec axes[3];
static double zoom,pan_x,pan_y;
static int at_home;
static double clamp(double v,double l,double r){return v<l?l:v>r?r:v;}
static Vec rot(float x,float y,float z){
    return (Vec){axes[0].x*x+axes[1].x*y+axes[2].x*z,
                 axes[0].y*x+axes[1].y*y+axes[2].y*z,
                 axes[0].z*x+axes[1].z*y+axes[2].z*z};
}
// Compose changes in camera space. A swipe to the right always turns the
// visible surface toward screen right, even with the neck upside down.
static void rotate(double x,double y,double z){
    double angle=sqrt(x*x+y*y+z*z);
    if(angle<1e-9)return;
    x/=angle;y/=angle;z/=angle;
    double co=cos(angle),si=sin(angle);
    for(int i=0;i<3;i++){
        Vec v=axes[i];
        double d=(1-co)*(v.x*x+v.y*y+v.z*z);
        axes[i]=(Vec){co*v.x+si*(y*v.z-z*v.y)+d*x,
                      co*v.y+si*(z*v.x-x*v.z)+d*y,
                      co*v.z+si*(x*v.y-y*v.x)+d*z};
    }
}
static void view(double z,double x,double y,double a,double b,double c){
    double r=.0174532925199433;
    axes[0]=(Vec){1,0,0};axes[1]=(Vec){0,1,0};axes[2]=(Vec){0,0,1};
    rotate(0,a*r,0);rotate(b*r,0,0);rotate(0,0,c*r);
    zoom=z;pan_x=x;pan_y=y;at_home=0;
}
static void home(void){
    view(1,-7,-18,-29,12,-79);
    at_home=1;
}
static void turn(double dx,double dy){
    double k=.00535/sqrt(zoom);
    rotate(dy*k,dx*k,0);at_home=0;
}
// Keep the point between the fingers fixed through scale and twist.
static void pinch(double ratio,double x,double y,double u,double v,double angle){
    double z=clamp(zoom*ratio,.56,10);
    double a=pan_x-x,b=pan_y-y;
    pan_x=u+(a*cos(angle)+b*sin(angle))*z/zoom;
    pan_y=v+(b*cos(angle)-a*sin(angle))*z/zoom;
    rotate(0,0,angle);zoom=z;at_home=0;
}
