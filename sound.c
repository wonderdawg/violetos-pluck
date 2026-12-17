// Four nylon-string voices. Standard high-G tuning in MIDI notes.
#include <pthread.h>
typedef int atomic_int;
#define atomic_load(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
#define atomic_store(p,v) __atomic_store_n((p),(v),__ATOMIC_RELEASE)
#define atomic_exchange(p,v) __atomic_exchange_n((p),(v),__ATOMIC_ACQ_REL)
static const int chord[3][4]={{0,0,0,3},{2,0,1,0},{0,2,3,2}};
static const int fingers_on[3][4]={{0,0,0,3},{2,0,1,0},{0,1,3,2}};
static const int open_note[4]={67,60,64,69};
enum { RATE=48000, LENGTH=72000, BLOCK=480 };
static int16_t samples[3][4][LENGTH];
static atomic_int sound_error, requests[4],silence;
static pthread_cond_t changed=PTHREAD_COND_INITIALIZER;
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static int pending;
// A damped, slightly inharmonic string. A brief burst of pick noise and two
// low resonances supply the attack. Precompute once to keep touch latency low.
static void prepare_notes(void){
    for(int c=0;c<3;c++)for(int i=0;i<4;i++){
        double f=440.*exp2((open_note[i]+chord[c][i]-69)/12.);
        // Two polarizations of the same pluck, a few cents apart, plus
        // short damped air and soundboard modes. The pick position sets the spectrum.
        enum { PARTIALS=13, N=2*PARTIALS+5 };
        double co[N],si[N],re[N]={0},im[N]={0},lp=0,noise=1;
        const double modes[]={194,298,437,734,1112},gain[]={.30,.14,.13,.085,.062};
        unsigned seed=233+i;
        for(int k=0;k<N;k++){
            int m=k-2*PARTIALS;
            double h=1+k/2;
            double hz=m>=0?modes[m]:f*h*(1+.000017*h*h)*(k%2?.9982:1.0003);
            double omega=2*M_PI*hz/RATE;
            double damp=exp(-(m>=0?38+m*11:(k%2?3.6:4.9)+.38*h+.12*h*h)/RATE);
            co[k]=cos(omega)*damp;si[k]=sin(omega)*damp;
            re[k]=m>=0?gain[m]:sin((.77+i*.042)*h)*1.34/pow(h,1.27)*(k%2?.32:.78);
        }
        for(int j=0;j<LENGTH;j++){
            double wave=0;
            for(int k=0;k<N;k++){
                double r=re[k]*co[k]-im[k]*si[k];im[k]=im[k]*co[k]+re[k]*si[k];re[k]=r;wave+=im[k];
            }
            seed=1664525u*seed+1013904223u;
            lp=.58*lp+.42*((seed>>16)/32768.-1.);
            double env=fmin(1.,fmin(j/46.,(LENGTH-j)/800.));
            samples[c][i][j]=(int16_t)(6650*env*(wave+noise*lp*.87));
            noise*=.9978;
        }
    }
}
static void note(int c,int i){
    pthread_mutex_lock(&lock);
    atomic_store(&requests[i],c+1);pending=1;pthread_cond_signal(&changed);
    pthread_mutex_unlock(&lock);
}
static void *audio_thread(void *ignored){
    (void)ignored;
    int at[4]={LENGTH,LENGTH,LENGTH,LENGTH},voice[4]={0},tail[4]={0};
    for(;;){
        pthread_mutex_lock(&lock);
        while(!pending)pthread_cond_wait(&changed,&lock);
        pending=0;
        pthread_mutex_unlock(&lock);
        int fd=open("/dev/violet/audio",O_WRONLY);
        if(fd<0){atomic_store(&sound_error,1);continue;}
        atomic_store(&sound_error,0);
        uint64_t base=now();int blocks=0;
        for(;;){
            int busy=0;
            if(atomic_exchange(&silence,0))for(int i=0;i<4;i++)at[i]=LENGTH;
            for(int i=0;i<4;i++){
                int v=atomic_exchange(&requests[i],0);
                if(v){tail[i]=at[i]<LENGTH?samples[voice[i]][i][at[i]]:0;voice[i]=v-1;at[i]=0;}
                busy|=at[i]<LENGTH;
            }
            if(!busy)break;
            int16_t out[2*BLOCK];
            for(int j=0;j<BLOCK;j++){
                int mix=0;
                for(int i=0;i<4;i++)if(at[i]<LENGTH){
                    if(at[i]<96)mix+=tail[i]*(96-at[i])/96;
                    mix+=samples[voice[i]][i][at[i]++];
                }
                out[2*j]=out[2*j+1]=hi(-32760,lo(32760,mix));
            }
            size_t n=0;
            while(n<sizeof(out)){
                ssize_t sent=write(fd,(unsigned char*)out+n,sizeof(out)-n);
                if(sent<0&&errno==EINTR)continue;
                if(sent<=0){atomic_store(&sound_error,1);break;}
                n+=sent;
            }
            if(n<sizeof(out))break;
            int64_t ahead=(int64_t)(base+10000ull*(++blocks))-(int64_t)now();
            if(ahead>43500)usleep(ahead-37400);
            if(ahead< -30000){base=now();blocks=0;}
        }
        close(fd);
        pthread_mutex_lock(&lock);
        pending=0;
        for(int i=0;i<4;i++)pending|=atomic_load(&requests[i])!=0;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}
