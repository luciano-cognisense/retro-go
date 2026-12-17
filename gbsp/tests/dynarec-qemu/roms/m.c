typedef unsigned u32;typedef int s32;typedef unsigned short u16;typedef short s16;typedef unsigned char u8;typedef signed char s8;typedef unsigned long long u64;
#define EW __attribute__((section(".ewram")))
#define IO(x) (*(volatile u16*)(0x04000000+x))
static EW u8 pack[16384],un[40000]; static EW struct{s32 x,y,vx,vy;u16 hp,st;u8 k[8];}ent[128]; static u16 oam[512]; static s8 wav[1024]; static s16 mix[608]; static EW u32 res[64];
static u32 rs=1; static u32 rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
__attribute__((section(".iwram"),target("arm"),long_call,noinline)) void mixer(s16*o,const s8*w,u32 pos,u32 st,s32 vl,s32 vr,int n){do{s32 a=w[(pos>>14)&1023],b=w[((pos>>14)+1)&1023];s32 s=a+(((b-a)*(s32)(pos&0x3fff))>>14);o[0]+=(s*vl)>>6;o[1]+=(s*vr)>>6;o+=2;pos+=st;}while(--n);}
__attribute__((noinline)) int unpack(const u8*s,u8*d,int n){u8*b=d,*e=d+n;while(d<e){u32 f=*s++;for(int i=0;i<8&&d<e;i++,f<<=1){if(f&0x80){u32 c=*s++;c=c<<8|*s++;int l=(c>>12)+3,o=(c&0xfff)+1;if(d-b<o)o=d-b?1:0;if(!o){*d++=c;continue;}while(l--&&d<e){*d=d[-o];d++;}}else*d++=*s++;}}return d-b;}
__attribute__((noinline)) u32 physics(int t){u32 h=0;for(int i=0;i<128;i++){ent[i].vy+=40;ent[i].x+=ent[i].vx;ent[i].y+=ent[i].vy;if(ent[i].y>(150<<8)){ent[i].y=150<<8;ent[i].vy=-ent[i].vy*3/4;}if((u32)ent[i].x>(240u<<8)){ent[i].vx=-ent[i].vx;}switch(ent[i].st&7){case 0:ent[i].hp+=3;break;case 1:ent[i].hp^=t;break;case 2:ent[i].k[t&7]++;break;case 3:ent[i].st=ent[i].hp&15;break;case 5:ent[i].hp=ent[i].hp/7;break;default:ent[i].st++;}for(int j=i+1;j<i+6&&j<128;j++){s32 dx=(ent[i].x-ent[j].x)>>8,dy=(ent[i].y-ent[j].y)>>8;if(dx*dx+dy*dy<64){ent[i].hp--;h+=j;}}h=h*31+ent[i].hp+(ent[i].x>>4);}return h;}
__attribute__((noinline)) void sprites(void){u16 k[128];for(int i=0;i<128;i++)k[i]=(ent[i].y>>8)<<7|i;for(int i=1;i<128;i++){u16 v=k[i];int j=i;while(j&&k[j-1]>v){k[j]=k[j-1];j--;}k[j]=v;}for(int i=0;i<128;i++){int n=k[i]&127;oam[i*4]=(ent[n].y>>8)&255;oam[i*4+1]=((ent[n].x>>8)&511)|0x4000;oam[i*4+2]=n&63;}}
__attribute__((noinline)) u64 mul64(u64 a,u32 n){u64 r=1;while(n){if(n&1)r=r*a+n;a=a*a+(a>>33);n>>=1;}return r;}
int main(void){for(int i=0;i<16384;i++)pack[i]=rnd()>>7;for(int i=0;i<1024;i++)wav[i]=rnd();for(int i=0;i<128;i++){ent[i].x=rnd()&0xffff%(240<<8);ent[i].y=rnd()&0x7fff;ent[i].vx=(rnd()&1023)-512;ent[i].st=i;}
 for(int i=0;i<16;i++)((volatile u16*)0x05000200)[i]=i*0x842+31,((volatile u16*)0x05000000)[i]=i*0x421;for(int i=0;i<2048;i++)((volatile u16*)0x06010000)[i]=0x1234+i;for(int i=0;i<4096;i++)((volatile u16*)0x06000000)[i]=i*7;for(int i=0;i<1024;i++)((volatile u16*)0x0600f800)[i]=i&127;
 IO(8)=0x1f00;IO(0)=0x1140; u32 h=2166136261u;
 for(u32 t=1;;t++){h=(h^physics(t))*16777619u;sprites();for(int i=0;i<608;i++)mix[i]=0;for(int c=0;c<6;c++)mixer(mix,wav,t*977*c,9000+c*1111,40+c,60-c,304);for(int i=0;i<608;i++)h=(h^(u16)mix[i])*16777619u;
  unpack(pack+(t&255),un,9000);for(int i=0;i<9000;i+=7)h=(h^un[i])*16777619u;h^=(u32)mul64(h,t*7919);
  volatile u16*o=(volatile u16*)0x07000000;for(int i=0;i<512;i++)o[i]=oam[i];IO(0x10)=t;res[t&63]=h;*(volatile u32*)0x0203fff0=t;*(volatile u32*)0x0203fff4=h;if(t<64)((volatile u32*)0x0203fe00)[t]=h;}}
