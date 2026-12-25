// Lado ARM9 do som. Amostras: bytes com sinal na memoria grafica do jogo; laco e alinhamento sao convertidos para o formato do canal do DS.
#include "hw.h"
#include "snd.h"
#ifndef SPOOL
#define SPOOL (512*1024)
#endif
#define NENT 96
#define CHUNK 8192
static u8 pool[SPOOL] ALIGN(32) BIG;
typedef struct{u32 s,e,lp;u32 off,size;u32 done,raw;u16 pad,k;u32 L;u8 valid,loop;}Ent; // done: bytes ja lidos do SD
static Ent en[NENT];static u32 phead;static s8 ve[16];static u32 vend[16],vst[16];static SCmd*cmd;static u32 lastv[16],lasts[16];static u32 pstart,keyold;
u32 tk_snd,n_sndload,n_sndlate,n_sndfail,n_sndq;
// relogio do som: VBlanks reais. A amostra toca em tempo real mesmo quando o jogo atrasa, e a leitura do SD tem de acompanhar.
#ifdef HOSTPC
#define SNDCLK() ((u32)frame)
#else
extern volatile u32 vbl;
#define SNDCLK() (vbl)
#endif
extern u8 snd[];extern FILE*fgfx;
static inline u32 VREG(int c,int i){return BS32(*(u32*)(snd+c*32+i*4));}
static inline u32 sw16(u32 x){return x>>16|x<<16;}
void snd_key(u32 k){k&=0xffff;pstart|=k&~keyold;pstart&=k;keyold=k;}
static int inuse(int i,u32 fr){for(int c=0;c<16;c++)if(ve[c]==i&&(en[i].loop||(s32)(vend[c]-fr)>0))return 1;return 0;}
// aloca em anel, pulando amostras que ainda tocam
static int palloc(u32 size,u32 fr){if(size>SPOOL)return -1;size=(size+31)&~31u;
  for(int tries=0;tries<NENT*2;tries++){if(phead+size>SPOOL)phead=0;int hit=-1;for(int i=0;i<NENT;i++)if(en[i].valid&&en[i].off<phead+size&&phead<en[i].off+en[i].size&&inuse(i,fr)){hit=i;break;}
    if(hit>=0){phead=en[hit].off+en[hit].size;continue;}
    int fr1=-1;for(int i=0;i<NENT;i++){if(en[i].valid&&en[i].off<phead+size&&phead<en[i].off+en[i].size){en[i].valid=0;}if(!en[i].valid&&fr1<0)fr1=i;}
    if(fr1<0){for(int i=0;i<NENT;i++)if(!inuse(i,fr)){en[i].valid=0;fr1=i;break;}}
    if(fr1<0)return -1;en[fr1].off=phead;en[fr1].size=size;phead+=size;return fr1;}
  return -1;}
static ITCM_CODE __attribute__((target("arm"))) NOINLINE void swcopy(u8*d,const u16*q,u32 n){ // as amostras ficam com os bytes de cada par trocados
  if(!((uintptr_t)d&1)){u16*o=(u16*)d;for(n>>=1;n--;){u32 x=*q++;*o++=x>>8|x<<8;}}else for(n>>=1;n--;d+=2){u32 x=*q++;d[0]=x>>8;d[1]=x;}}
static void more(Ent*t,u32 n){ // le mais n bytes do SD; ao terminar, monta o laco ou o silencio final
  static u8 tmp[CHUNK+1024] ALIGN(32);u32 left=t->raw-t->done;u8*d=pool+t->off+t->pad;
  if(left){u32 fo=t->s+t->done,fe=(fo+n+511)&~511u; // sempre um unico comando ao cartao, em setores inteiros
    if(fe-fo>=left)n=left;else n=fe-fo;u32 f0=fo&~511u,len=((fo+n+511)&~511u)-f0;
    fseek(fgfx,f0,SEEK_SET);if(fread(tmp,1,len,fgfx)!=len)fatal("leitura de som");swcopy(d+t->done,(u16*)(tmp+(fo-f0)),(n+1)&~1u);t->done+=n;n_sd++;}
  u8*d0=d;u32 z0=t->done>CHUNK+64?t->done-CHUNK-64:0;
  if(t->done==t->raw){z0=0;u8*q=d+t->raw,*end=pool+t->off+t->size;if(t->loop){u8*l=q-t->L;for(u32 i=0;i<(u32)(t->k-1)*t->L;i++)q[i]=l[i];}else while(q<end)*q++=0;t->done=t->raw+1;}
  else{u32 z=t->raw-t->done;if(z>1024)z=1024;memset(d0+t->done,0,z);} // folga em silencio: se o cartao atrasar, nao toca restos de outra amostra
  if(z0==0)DC_FlushRange(pool+t->off,t->size);else{u32 a=(u32)(d0+z0)&~31u;DC_FlushRange((void*)a,CHUNK+64+1024+96);}}
static int getsample(u32 s,u32 e,u32 lp,int loop,u32 fr,u32 step){
  s&=~1u;if(e<=s||e-s>0x40000||e>0x4000000)return -1;if(loop&&(lp<s||lp>=e))loop=0;if(!loop)lp=s;
  for(int i=0;i<NENT;i++)if(en[i].valid&&en[i].s==s&&en[i].e==e&&en[i].lp==lp&&en[i].loop==loop)return i;
  u32 raw=e-s,pad=0,L=0,k=1,size;
  if(loop){L=e-lp;pad=(0-(lp-s))&3;if(L<4096){while(((L*k)&3)||L*k<64)k++;}else{u32 L2=L&~3u;raw-=L-L2;L=L2;}size=pad+raw+(k-1)*L;}else size=(raw+3)&~3u;size+=4;
  int i=palloc(size,fr);if(i<0){n_sndfail++;return -1;}
  Ent*t=en+i;t->s=s;t->e=e;t->lp=lp;t->loop=loop;t->pad=pad;t->k=k;t->L=L;t->raw=raw;t->done=0;t->valid=1;memset(pool+t->off,0,pad);n_sndload++;u32 f=step*625/4096*5;more(t,f<2048?2048:f>CHUNK?CHUNK:f);return i;}
// tempo livre: adianta a amostra em uso mais perto de faltar
int snd_step(void){int best=-1;u32 bm=~0u,fr=SNDCLK();for(int v=0;v<16;v++)if(ve[v]>=0){Ent*t=en+ve[v];if(t->done>=t->raw)continue;u32 st_=(VREG(v,3)>>16)*625/4096+1,pl=(fr-vst[v]+1)*st_,m=t->done>pl?(t->done-pl)/st_:0;if(m<bm){bm=m;best=ve[v];}}
  if(best<0)return 0;more(en+best,CHUNK);return 1;}
// uma vez por quadro do jogo: transforma o estado do chip em comandos para o ARM7
void snd_commit(void){u32 t0=ticks(),fr=frame;SCmd*c=cmd;fr=SNDCLK();{u32 a=c->seq-c->done;if(a>n_sndq)n_sndq=a;}
  for(int v=0;v<16;v++){SVoice*o=&c->v[c->seq%SNDQ][v];u32 b=1u<<v;int act=0;
    u32 step=VREG(v,3)>>16,vol=VREG(v,7);
    if(pstart&b){u32 s=sw16(VREG(v,1))-0x400000,e=sw16(VREG(v,5))-0x400000,lp=((VREG(v,3)&0xffff)|VREG(v,4)<<16)-0x400000;ve[v]=-1;
      int i=step?getsample(s,e,lp,VREG(v,2)&1,fr,step):-1;
      if(i<0)act=2;else{Ent*t=en+i;ve[v]=i;vst[v]=fr;vend[v]=fr+((u64)(e-s)*4096/step)/625+3;u32 tot=t->loop?t->pad+(t->raw-t->L)+t->k*t->L:t->size;
        if(!t->loop)tot=(t->raw+3)&~3u;u32 p=t->loop?t->pad+t->raw-t->L:0;
        
#ifdef HOSTPC
        o->sad=t->off;
#else
        o->sad=(u32)(pool+t->off);
#endif
        o->pnt=p>>2;o->len=(tot-p)>>2;o->cnt=t->loop?1u<<27:1u<<28;act=1|4;lasts[v]=~0u;}}
    else if(!(keyold&b)){if(ve[v]>=0){act=2;ve[v]=-1;}}
    if(ve[v]>=0&&(step!=lasts[v]||vol!=lastv[v])){lasts[v]=step;lastv[v]=vol;act|=4;
      u32 tm=step>28?(1840779u+step/2)/step:65535;if(tm<16)tm=16;o->tmr=-tm;
      s32 l=(s16)vol,r=(s16)(vol>>16);if(l<0)l=0;if(r<0)r=0;u32 a=l+r;o->pan=a?(r*127+a/2)/a:64;
      o->vol=a<4064?((a+16)>>5)|3<<8:a<16256?((a+64)>>7)|2<<8:a<32512?((a+128)>>8)|1<<8:a>=65024?127:(a+256)>>9;}
    o->act=act;}
  pstart=0;
  for(int r=0;r<2;r++){int best=-1;u32 bm=~0u;for(int v=0;v<16;v++)if(ve[v]>=0){Ent*t=en+ve[v];if(t->done>=t->raw)continue;u32 st_=(VREG(v,3)>>16)*625/4096+1,pl=(fr-vst[v]+1)*st_,m=t->done>pl?(t->done-pl)/st_:0;if(m<bm){bm=m;best=ve[v];}}
    if(best<0||(r&&bm>4))break;if(!bm)n_sndlate++;more(en+best,CHUNK);} // folga em quadros
  c->seq++;tk_snd+=ticks()-t0;}
void snd_init(SCmd*c){cmd=c;memset(ve,-1,sizeof ve);keyold=0;snd_key(BS32(*(u32*)(snd+0x200))>>16);}
