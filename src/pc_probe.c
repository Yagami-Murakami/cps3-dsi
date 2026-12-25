// Sonda de medicao CPS-3 para PC: interpretador SH-2 + barramento + contadores. Codigo proprio.
// Le os arquivos do usuario em tempo de execucao; nenhum dado do jogo fica no binario.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32; typedef int16_t s16; typedef int8_t s8; typedef uint64_t u64; typedef int64_t s64;
#define BS32 __builtin_bswap32
#define BS16 __builtin_bswap16
static u8 bios[0x80000],prog[0x1000000],ram[0x80000],spr[0x80000],pal[0x40000],*chr,*gfx,cram[0x400],cdec[0x400],misc[0x100],ee[0x400],ssr[0x10000],snd[0x400],fram[0x400],onc[0x200];
static u8 sprbuf[0x80000];
static u32 R[16],PC,PR,SR,GBR,VBR,MACH,MACL; static s64 cyc; static u64 icount; 
static int irq12,irq10,dmastat; static s64 t_dma=-1,t_spr=-1; static int frame; static u32 inputs=0xffffffff,extra=0xffffffff; static u32 chbank,flbank; static u16 eelatch;
static u32 dmatab; static int dmairq,dmavec,dmalev;
static struct {u64 chr_bytes,chr_src,pal,spr_ent,tiles,pix,sh2dma,uniq,dirty,unk,tmpix;} st;
static u8 *seen,*tseen; static u32 *hot; static int dohot; static u8 *pgseen; static int logn=0;
static u32 rd8(u32),rd16(u32),rd32(u32); static void wr8(u32,u32),wr16(u32,u32),wr32(u32,u32);
static void lg(const char*k,u32 a,u32 v){ if(logn<200){logn++; fprintf(stderr,"[f%d pc%08x] %s %08x %08x\n",frame,PC,k,a,v);} }
static u32 rol16(u32 v,int n){return ((v<<n)|(v>>(16-n)))&0xffff;}
static u32 rx(u32 v,u32 x){u32 r=(v+rol16(v,2))&0xffff;return rol16(r,4)^(r&(v^x));}
static u32 mask(u32 a){u32 k2=0x0C129981;a^=0xA55432B4;u32 v=(a&0xffff)^0xffff;v=rx(v,k2&0xffff);v^=(a>>16)^0xffff;v=rx(v,k2>>16);v^=(a&0xffff)^(k2&0xffff);return v|(v<<16);}
#include "scsi.h"
// ---- flash 29F016: so identificacao/reset (o conteudo ja vem carregado do disco do usuario)
static struct{u8 st,id;} fl[2+64]; static int nid;
static void flw(int k,u32 ca,u8 c){ // k: 0/1 SIMM programa, 2+ banco grafico; ca: endereco no chip
  int s=fl[k].st,oid=fl[k].id; ca&=0x7ff;
  if(c==0xf0||c==0xff){fl[k].st=0;fl[k].id=0;} else if(s==0&&ca==0x555&&c==0xaa)fl[k].st=1; else if(s==1&&ca==0x2aa&&c==0x55)fl[k].st=2;
  else if(s==2&&ca==0x555&&c==0x90){fl[k].st=0;fl[k].id=1;} else {if(s==2)lg("flash cmd",k,c);fl[k].st=0;}
  nid+=fl[k].id-oid;}
static u32 flid(u32 ca){ca&=0xff;return ca==0?0x04:ca==1?0xad:0;}
static int raw06; // DMA: leitura crua (sem decifrar)
// ---- DMA de caracteres
static u32 cd_dst; static u8 cd_last;
static void cput(u8 b,u32 end){ if(b&0x40){int n=(b&0x3f)+1;while(n--&&cd_dst<end){chr[cd_dst&0x7fffff]=cd_last;tseen[(cd_dst&0x7fffff)>>8]|=2;cd_dst++;}} else if(cd_dst<end){cd_last=b&0x3f;chr[cd_dst&0x7fffff]=cd_last;tseen[(cd_dst&0x7fffff)>>8]|=2;cd_dst++;}}
#define G(x) gfx[(x)&0x3ffffff]
static u8 l8a,l8b;
static u32 put8(u8 b,u32 end){ // modo 3
  if(l8a==l8b){int n=b+1;for(int i=0;i<n&&cd_dst<end;i++){chr[cd_dst&0x7fffff]=l8a;tseen[(cd_dst&0x7fffff)>>8]|=2;cd_dst++;} l8b=~l8a; l8a=l8a; return 1;}
  l8b=l8a;l8a=b;if(cd_dst<end){chr[cd_dst&0x7fffff]=b;tseen[(cd_dst&0x7fffff)>>8]|=2;cd_dst++;} return 1;}
static void chardma(u32 la){
  for(int i=0;i<0x1000;i+=3){ u32 p=(la+i*4)&0x7ffffc; u32 w0=BS32(*(u32*)(chr+p)),w1=BS32(*(u32*)(chr+((p+4)&0x7ffffc))),w2=BS32(*(u32*)(chr+((p+8)&0x7ffffc)));
    if(w0&0x01000000)break; u32 cmd=(w0>>21)&7,len=((w0&0x1fffff)+1)*8,dst=w1*8,src=w2*2-0x400000; 
    if(cmd==4){dmatab=src;continue;}
    st.chr_bytes+=len; u32 s0=src;
    if(cmd==0){for(u32 k=0;k<len;k++){chr[(dst+k)&0x7fffff]=G(src+k);tseen[((dst+k)&0x7fffff)>>8]|=2;}src+=len;}
    else if(cmd==2){cd_dst=dst;u32 e=dst+len;cd_last=0;while(cd_dst<e){u8 b=G(src);src++;if(b&0x80){u32 t=dmatab+(b&0x7f)*2;cput(G(t),e);cput(G(t+1),e);}else cput(b,e);}}
    else if(cmd==3){cd_dst=dst;u32 e=dst+len;l8a=0xfe;l8b=0xff;while(cd_dst<e){u8 c=G(src);src++;for(int j=0;j<8&&cd_dst<e;j++,c<<=1){u8 b=G(src);src++;if(c&0x80){put8(G(dmatab+b*2),e);put8(G(dmatab+b*2+1),e);}else put8(b,e);}}}
    else {st.unk++;lg("chardma?",w0,w2);}
    st.chr_src+=src-s0; for(u32 q=s0>>12;q<=src>>12;q++)seen[q&0x3fff]=1;
  }
  dmastat|=2;t_dma=cyc+2500;}
static void paldma(void){u32 s=BS32(*(u32*)(misc+0xa0))*2-0x400000,d=BS32(*(u32*)(misc+0xa4)),fade=BS32(*(u32*)(misc+0xa8)),n=BS32(*(u32*)(misc+0xac));u32 len=n>>16;if(n&1)len+=0x10000;
  for(u32 i=0;i<len;i++){u32 c=(G(s+i*2)<<8)|G(s+i*2+1); if(fade&0x40400040){int ch[3]={(c>>0)&31,(c>>5)&31,(c>>10)&31};int f[3]={(fade>>24)&0x7f,(fade>>16)&0x7f,fade&0x7f};for(int k=0;k<3;k++)if(f[k]&0x40){int v=f[k]&31;ch[k]=(f[k]&0x20)?31-(((31-ch[k])*(31-v))/31):ch[k]*v/31;}c=(c&0x8000)|ch[0]|ch[1]<<5|ch[2]<<10;}
    *(u16*)(pal+((d+i)&0x1ffff)*2)=BS16(c);}
  st.pal+=len;dmastat|=4;t_dma=cyc+2500;}
static void ppuw(u32 o,u32 v,u32 m){ // o alinhado 4
  if(o>=0x100)return; u32 old=BS32(*(u32*)(misc+o));u32 n=(old&~m)|(v&m);*(u32*)(misc+o)=BS32(n);
  if(o==0x80&&(m&0xff)){ if((old&0xff&9)==9&&(n&1)==0){memcpy(sprbuf,spr,sizeof spr);dmastat|=1;t_spr=cyc+100;} }
  if(o==0x84){chbank=(m&0xffff0000)?(n>>16)&7:chbank;}
  if(o==0x88&&(m&0xffff0000)){flbank=((n>>16)-2)&0x3f;}
  if(o==0x98&&(m&0xffff0000)&&(n&0x00400000)){u32 a=(BS32(*(u32*)(misc+0x94))&0xffff)|((n>>16)&0x3f)<<16;chardma(a*4);}
  if(o==0xac&&(m&0xffff)&&(n&2)){paldma();}
}
static u32 dmx(u32 a,int z){a&=0x1fffffff;if(!(a<0x80000||(a>>24)==6))return 0;u32 k=mask(a&~3);return z==0?(k>>((3-(a&3))*8))&0xff:z==1?k&0xffff:k;}
static void sh2dma(void){ for(int c=0;c<2;c++){u8*b=onc+0x180+c*16;u32 ch=BS32(*(u32*)(b+12)),or=BS32(*(u32*)(onc+0x1b0));
  if((ch&1)&&!(ch&2)&&(or&1)){u32 s=BS32(*(u32*)b),d=BS32(*(u32*)(b+4)),n=BS32(*(u32*)(b+8))&0xffffff;if(!n)n=0x1000000;int sz=(ch>>10)&3,dm=(ch>>14)&3,sm=(ch>>12)&3;int u=sz==0?1:sz==1?2:4;
    int si=sm==1?u:sm==2?-u:0,di=dm==1?u:dm==2?-u:0;st.sh2dma+=n*u;
    while(n--){if(sz==0)wr8(d,rd8(s)^dmx(s,0));else if(sz==1)wr16(d&~1,rd16(s&~1)^dmx(s&~1,1));else wr32(d&~3,rd32(s&~3)^dmx(s&~3,2));if(sz==3&&!si)s+=0;s+=si;d+=di;}
    *(u32*)b=BS32(s);*(u32*)(b+4)=BS32(d);*(u32*)(b+8)=0;ch|=2;*(u32*)(b+12)=BS32(ch);
    if(ch&4){dmairq=1;dmavec=onc[0x1a3+c*8];dmalev=onc[0xe2]&15;}}}}
static u32 onr(u32 o){o&=0x1ff; if(o==0x12)return (u32)((cyc/8)>>8)&0xff; if(o==0x13)return (cyc/8)&0xff; if(o==4)return 0x84; return onc[o];}
static void div64(s64 a,s32 b){ if(!b){return;} s64 q=a/b;s32 r=(s32)(a%b); if(q>0x7fffffffLL)q=0x7fffffff; if(q<-0x80000000LL)q=-0x80000000LL; u32 Q=BS32((u32)q),H=BS32((u32)r); *(u32*)(onc+0x104)=Q;*(u32*)(onc+0x114)=Q;*(u32*)(onc+0x11c)=Q;*(u32*)(onc+0x110)=H;*(u32*)(onc+0x118)=H;}
static void onw32(u32 o,u32 v){ if(o>=0x120&&o<0x140)o-=0x20; *(u32*)(onc+o)=BS32(v);
  if(o==0x104)div64((s32)v,(s32)BS32(*(u32*)(onc+0x100))); else if(o==0x114)div64((s64)(((u64)BS32(*(u32*)(onc+0x110))<<32)|v),(s32)BS32(*(u32*)(onc+0x100)));
  if(o==0x18c||o==0x19c||o==0x1b0)sh2dma();}
static u8 ssreg[0x40];
static u8 *site;
static inline void smark(u32 a){u32 p=(PC-2)&0x1fffffff,k;if((p>>24)==6)k=(p&0xffffff)>>1;else if(p<0x80000)k=0x800000+(p>>1);else return;u32 t=a&0xdf000000;site[k]|=t==0x02000000?1:t==0x06000000?2:4;}
static u8 *mem(u32 a,int w){ // ponteiro direto p/ memorias simples
  u32 t=a>>29; if(t==6)return cram+(a&0x3ff); if(t>1)return 0; a&=0x1fffffff;
  switch(a>>24){case 0:if(a<0x80000&&!w)return bios+a;return 0; case 2:return ram+(a&0x7ffff); case 3:return fram+(a&0x3ff);
   case 4:if(a<0x04080000)return spr+(a&0x7ffff);if(a<0x040c0000)return pal+(a&0x3ffff);if(a>=0x04100000&&a<0x04200000)return chr+chbank*0x100000+(a&0xfffff);if(a>=0x04200000&&a<0x04400000&&!w&&!(nid&&fl[2+flbank].id))return gfx+((flbank*0x200000+(a&0x1fffff))&0x3ffffff);if(a>=0x040e0000&&a<0x040e0300)return snd+(a&0x3ff);return 0;
   case 5:if(a>=0x05040000&&a<0x05050000)return ssr+(a&0xffff);return 0;
   case 6:if(!w&&!(nid&&fl[(a>>23)&1].id)){pgseen[(a&0xffffff)>>12]=1;return prog+(a&0xffffff);}return 0;} return 0;}
static u32 ior(u32 a,int sz){ if((a>>29)>=2){ if(a>=0xfffffe00){u32 v=0;for(int i=0;i<sz;i++)v=v<<8|onr((a&0x1ff)+i);return v;} return 0;}
  a&=0x1fffffff; u32 sh=(4-(a&3)-sz)*8,v=0,o=a&~3,m=sz==4?~0u:((1u<<(sz*8))-1);
  if((a>>24)==6){v=flid((o&0x7fffff)>>2)*0x01010101u^mask(o);return (v>>sh)&m;}
  if(o>=0x04200000&&o<0x04400000){v=flid((o&0x1fffff)>>1)*0x01010000u|flid(((o&0x1fffff)>>1)+1)*0x0101u;return (v>>sh)&m;}
  if(o==0x05000000)v=inputs;else if(o==0x05000004)v=extra;else if(o>=0x05000a00&&o<0x05000a20)v=~0u;
  else if(o>=0x05001000&&o<0x05001204){u32 e=o&0x3ff;if(e>=0x100&&e<0x180){u32 w=BS32(*(u32*)(ee+e-0x100));eelatch=(a&2)?w:w>>16;}else if(e==0x200)v=eelatch;}
  else if(o==0x040c000c)v=dmastat; else if(a>=0x040c0000&&a<0x040c0100)v=0;
  else if(o==0x05140000){if(sz==4)return scsir(0)<<16|scsir(1);return scsir((a>>1)&1);}
  else lg("rd?",a,sz);
  return (v>>sh)&m;}
static void iow(u32 a,u32 d,int sz){ if((a>>29)>=2){ if(a>=0xfffffe00){u32 o=a&0x1ff;if(sz==4&&o>=0x100)onw32(o,d);else for(int i=0;i<sz;i++)onc[o+i]=d>>((sz-1-i)*8);} return;}
  a&=0x1fffffff;u32 sh=(4-(a&3)-sz)*8,o=a&~3,m=(sz==4?~0u:((1u<<(sz*8))-1))<<sh;d<<=sh;
  if((a>>24)==6){flw((a>>23)&1,(a&0x7fffff)>>2,d>>sh);return;}
  if(o>=0x04200000&&o<0x04400000){flw(2+flbank,(a&0x1fffff)>>1,d>>sh);return;}
  if(o>=0x040c0000&&o<0x040c0100)ppuw(o&0xff,d,m);
  else if(o==0x05100000){irq12=0;}else if(o==0x05110000)irq10=0;
  else if(o>=0x05001000&&o<0x05001204){u32 e=o&0x3ff;if(e>=0x80&&e<0x100){u32 w=BS32(*(u32*)(ee+e-0x80));*(u32*)(ee+e-0x80)=BS32((w&~m)|(d&m));}}
  else if(o==0x05140000){if(sz==4){scsiw(0,d>>16);scsiw(1,d);}else scsiw((a>>1)&1,d>>sh);}
  else if((o>=0x05000a20&&o<0x05000d00)||o==0x05150000||a>=0x07ff0000||o==0x05000008||(o>=0x05050000&&o<0x05050030&&((void)(*(u32*)(ssreg+(o&0x3f))=(*(u32*)(ssreg+(o&0x3f))&~m)|d),1))||(o>=0x05120000&&o<0x05140000)||o==0x07ff0048||o<0x80000){}
  else lg("wr?",a,d>>sh);}
static u32 rd8(u32 a){if(dohot)smark(a);u8*p=mem(a,0);return p?*p:ior(a,1);} static u32 rd16(u32 a){if(dohot)smark(a);u8*p=mem(a,0);return p?BS16(*(u16*)p):ior(a,2);} static u32 rd32(u32 a){if(dohot)smark(a);u8*p=mem(a,0);return p?BS32(*(u32*)p):ior(a,4);}
static void cfix(u32 a){u32 o=a&0x3fc;*(u32*)(cdec+o)=BS32(BS32(*(u32*)(cram+o))^mask(0xc0000000+o));}
static void wr8(u32 a,u32 d){if(dohot)smark(a);u8*p=mem(a,1);if(p){*p=d;if(a>>29==6)cfix(a);}else iow(a,d&0xff,1);} static void wr16(u32 a,u32 d){if(dohot)smark(a);u8*p=mem(a,1);if(p){*(u16*)p=BS16(d);if(a>>29==6)cfix(a);}else iow(a,d&0xffff,2);} static void wr32(u32 a,u32 d){if(dohot)smark(a);u8*p=mem(a,1);if(p){*(u32*)p=BS32(d);if(a>>29==6)cfix(a);}else iow(a,d,4);}
static u32 fetch(u32 a){ if(a>>29==6)return BS16(*(u16*)(cdec+(a&0x3fe))); a&=0x1fffffff; if(a<0x80000)return BS16(*(u16*)(bios+a)); if((a>>24)==6)return BS16(*(u16*)(prog+(a&0xfffffe))); if((a>>24)==2)return BS16(*(u16*)(ram+(a&0x7fffe))); fprintf(stderr,"fetch %08x PR %08x f%d\n",a,PR,frame);exit(2);}
static void exc(int vec,int lev){R[15]-=4;wr32(R[15],SR);R[15]-=4;wr32(R[15],PC);if(lev>=0)SR=(SR&~0xf0)|lev<<4;PC=rd32(VBR+vec*4);cyc+=13;}
static u64 opcount[16];
#include "sh2_step.h"
static s64 vb_next;static s64 next_ev(void){s64 e=vb_next;if(t_dma>=0&&t_dma<e)e=t_dma;if(t_spr>=0&&t_spr<e)e=t_spr;return e;}
// ---- video de referencia (software)
static u32 fb[512*512];
static inline u32 rgb(u32 i){u32 c=BS16(*(u16*)(pal+(i&0x1ffff)*2));return (c&31)<<19|((c>>5)&31)<<11|((c>>10)&31)<<3;}
static void tile(u32 t,u32 pb,int bpp,int fx,int fy,int x,int y,int w,int h,int al){ if(x>=384||y>=224||x+w<=0||y+h<=0)return;st.tiles++;if(!(tseen[t]&1)){tseen[t]|=1;st.uniq++;}
  u8*g=chr+t*256;for(int j=0;j<h;j++){int Y=y+j;if(Y<0||Y>=224)continue;int v=j*16/h;if(fy)v=15-v;for(int i=0;i<w;i++){int X=x+i;if(X<0||X>=384)continue;int u=i*16/w;if(fx)u=15-u;u8 c=g[v*16+u];st.pix++;if(!c)continue;u32 q=rgb(pb+c);if(al)q=((q&0xfefefe)>>1)+((fb[Y*512+X]&0xfefefe)>>1);fb[Y*512+X]=q;}}}
static void render(void){ memset(fb,0,sizeof fb);
 #define S(o) BS32(*(u32*)(sprbuf+((o)&0x7fffc)))
 for(int i=0;i<0x2000;i+=16){u32 a=S(i),b=S(i+4),c=S(i+8);if(a&0x80000000)break;int n=(a>>16)&0x1ff;u32 base=(a&0x7ff0)<<4;u32 gs=BS32(*(u32*)(misc+((a>>28)&7)*4));int gx=(gs>>16)&0x3ff,gy=gs&0x3ff;int px=(b>>16)&0x3ff,py=b&0x3ff;int ub=(c>>30)&1,up=(c>>29)&1,gfx_=(c>>28)&1,gfy=(c>>27)&1,ga=(c>>26)&1,gb=(c>>25)&1,gp=(c>>16)&0x1ff;
  for(int k=0;k<n;k++){u32 o=base+k*16,w0=S(o),w1=S(o+4),w2=S(o+8);st.spr_ent++;static const int tc[4]={8,1,2,4};int ny=tc[(w2>>2)&3],nx=tc[w2&3];if(!((w2>>2)&3))continue;
   int fx=((w0>>12)&1)^gfx_,fy=((w0>>11)&1)^gfy,al=((w0>>10)&1)|ga,bp=ub?gb:(w0>>9)&1,pl=up?gp:w0&0x1ff;u32 t=w0>>17;int ox=(w1>>16)&0x3ff,oy=w1&0x3ff;if(ox&0x200)ox-=0x400;if(oy&0x200)oy-=0x400;
   int dh=((w2>>24)&0x7f)+1,dw=((w2>>16)&0x7f)+1;
   if(!(w2&3)){ // faixa de tilemap
     int tm=(w2>>4)&3; u32*r=(u32*)(misc+0x20+tm*16);u32 r0=BS32(r[0]),r1=BS32(r[1]),r2=BS32(r[2]);if(!(r1&0x8000))continue;u32 lb=((r2>>24)&0x7f)*0x1000,mb=((r2>>16)&0x7f)*0x1000;
     int yy=(py+oy+dh-1+gy)&0x3ff;(void)yy;int hh=((w2>>24)&0x7f)*16; hh=(dh)*1;
     int top=(0x3ff-((py+oy)&0x3ff)-17+0)&0x3ff;(void)top;st.tmpix+=hh*384;
     int Y0=(0x3ff-17-(py+oy+gy))&0x3ff;if(Y0>=0x200)Y0-=0x400; // ancora no topo
     for(int j=0;j<hh;j++){int Y=Y0+j;if(Y<0||Y>=224)continue;int sy=(r0+Y+16)&0x3ff;int sx=(r0>>16);if(r1&0x4000)sx+=S(lb+((sy+16-4)&0x3ff)*4)>>16;
       for(int X=0;X<384;X++){int mx=(X+sx)&0x3ff;u32 e=S(mb+((sy>>4)*64+(mx>>4))*4);u32 tt=e>>17;int u=mx&15,v=sy&15;if(e&0x1000)u=15-u;if(e&0x800)v=15-v;if(!(tseen[tt]&1)){tseen[tt]|=1;st.uniq++;}u8 q=chr[tt*256+v*16+u];int b8=ub?gb:(e>>9)&1;int P=up?gp:e&0x1ff;if(q)fb[Y*512+X]=rgb(P*(b8?64:256)+q);}}
     continue;}
   int x=(px+ox+gx)&0x3ff,y=(0x3ff-17-(py+oy+gy))&0x3ff;if(x>=0x200)x-=0x400;if(y>=0x200)y-=0x400;x-=dw/2;y-=dh/2; // ancora no centro
   {static int rf=-2;if(rf==-2)rf=getenv("ROSTO")?atoi(getenv("ROSTO")):-1; // rostos da tela de selecao: pares 32x32 + 16x32 -> "posicao x y" + 48x32 pontos RGBA na saida padrao
    if(frame==rf&&k==0&&n==2&&dw==32&&dh==32&&y<170&&x>180){static u32 o_[32][48];memset(o_,0,sizeof o_);for(int z=0;z<2;z++){u32 z0=S(base+z*16),zt=z0>>17;int w=z?16:32;for(int j=0;j<32;j++)for(int i2=0;i2<w;i2++){int ii=fx?w-1-i2:i2;u8 c8=chr[(zt+(ii>>4)*2+(j>>4))*256+(j&15)*16+(ii&15)];if(c8)o_[j][z*32+i2]=0xff000000|rgb((up?gp:z0&0x1ff)*((ub?gb:(z0>>9)&1)?64:256)+c8);}}
     printf("R %d %d",x,y);for(int j=0;j<32;j++)for(int i2=0;i2<48;i2++)printf(" %x",o_[j][i2]);printf("\n");}}
   for(int xx=0;xx<nx;xx++)for(int yy=0;yy<ny;yy++){int cx=fx?nx-1-xx:xx,cy=fy?ny-1-yy:yy;int x0=cx*dw/nx,x1=(cx+1)*dw/nx,y0=cy*dh/ny,y1=(cy+1)*dh/ny;tile((t+xx*ny+yy)&0x7fff,pl*(bp?64:256),bp,fx,fy,x+x0,y+y0,x1-x0,y1-y0,al);}
  }}
}
// camada de texto/barras (0x05040000): mapa 64x32 de blocos 8x8 em 16 cores
static void render_ss(void){u32 sc=*(u32*)(ssreg+0x20);if(!sc)sc=0xffe8ffff;int pg=((0xffe8-(sc>>16))&0x1ff)>>3; // pagina escolhida pela rolagem vertical
 for(int y=0;y<28;y++)for(int x=0;x<48;x++){u8*e=ssr+(((y+pg)&63)*64+x)*4;u32 b1=e[3],t=e[1]|(b1&1)<<8,pb=0x1fe00+((b1>>1)&31)*16;
  for(int j=0;j<8;j++)for(int i=0;i<8;i++){int v=b1&0x40?7-j:j,u=b1&0x80?7-i:i;u8 c=ssr[0x8000+(t*32+v*4+(u>>1))*2+1];c=u&1?c>>4:c&15;if(c)fb[(y*8+j)*512+x*8+i]=rgb(pb+c);}}}
static void shot(const char*d){char n[300];sprintf(n,"%s/f%05d.ppm",d,frame);FILE*f=fopen(n,"wb");fprintf(f,"P6 384 224 255\n");for(int y=0;y<224;y++)for(int x=0;x<384;x++){u32 c=fb[y*512+x];u8 b[3]={c>>16,c>>8,c};fwrite(b,1,3,f);}fclose(f);}
static void tmap(const char*d){for(int t=0;t<4;t++){u32 mb=((BS32(*(u32*)(misc+0x28+t*16))>>16)&0x7f)*0x1000;char q[300];sprintf(q,"%s/map%d.ppm",d,t);FILE*f=fopen(q,"wb");fprintf(f,"P6 1024 1024 255\n");for(int y=0;y<1024;y++)for(int x=0;x<1024;x++){u32 e=S(mb+((y>>4)*64+(x>>4))*4);int u=x&15,v=y&15;if(e&0x1000)u=15-u;if(e&0x800)v=15-v;u8 k=chr[(e>>17)*256+v*16+u];u32 c=k?rgb((e&0x1ff)*((e>>9)&1?64:256)+k):0;u8 b[3]={c>>16,c>>8,c};fwrite(b,1,3,f);}fclose(f);}}
static void ld(const char*d,const char*n,u8*p,size_t s){char b[400];sprintf(b,"%s/%s",d,n);FILE*f=fopen(b,"rb");if(!f||fread(p,1,s,f)!=s){fprintf(stderr,"falta %s\n",b);exit(1);}fclose(f);}
#define SV(f,x) io(x,1,sizeof(x),f)
static void state(const char*n,int w){FILE*f=fopen(n,w?"wb":"rb");if(!f){fprintf(stderr,"estado? %s\n",n);exit(1);}
#define X(p,l) do{if(w)fwrite(p,1,l,f);else fread(p,1,l,f);}while(0)
#define Y(q) X(&q,sizeof q)
 X(ram,sizeof ram);X(spr,sizeof spr);X(sprbuf,sizeof sprbuf);X(pal,sizeof pal);X(chr,0x800000);X(cram,sizeof cram);X(cdec,sizeof cdec);X(misc,sizeof misc);X(ee,sizeof ee);X(ssr,sizeof ssr);X(snd,sizeof snd);X(fram,sizeof fram);X(onc,sizeof onc);X(fl,sizeof fl);X(sr_,sizeof sr_);
 Y(R);Y(PC);Y(PR);Y(SR);Y(GBR);Y(VBR);Y(MACH);Y(MACL);Y(cyc);Y(icount);Y(irq12);Y(irq10);Y(dmastat);Y(t_dma);Y(t_spr);Y(frame);Y(chbank);Y(flbank);Y(eelatch);Y(dmatab);Y(nid);Y(sa);Y(sn);Y(sp_);Y(sint);Y(sact);fclose(f);}
int main(int c,char**v){ // probe decdir cddir outdir frames shotevery [hotstart]
  chr=calloc(1,0x800000);gfx=malloc(0x4000000);seen=calloc(1,0x4000);tseen=calloc(1,0x8000);hot=calloc(0x880000,4);site=calloc(0x840000,1);pgseen=calloc(1,0x1000);
  ld(v[1],"bios.dec",bios,sizeof bios);ld(v[1],"prog10.dec",prog,0x800000);ld(v[1],"prog20.dec",prog+0x800000,0x800000);
  const char*nm[]={"30","31","40","41","50","51","60","61"};for(int i=0;i<8;i++)ld(v[2],nm[i],gfx+i*0x800000,0x800000);
  {char b[400];sprintf(b,"%s/track1.iso",v[2]);iso=fopen(b,"rb");if(!iso)exit(1);fseek(iso,0,2);isosec=_ftelli64(iso)/2048;}
  memset(ee,0xff,sizeof ee);int N=atoi(v[4]),se=atoi(v[5]),hs=c>6?atoi(v[6]):1<<30;
  PC=rd32(0);R[15]=rd32(4);SR=0xf0;char ln[300];sprintf(ln,"%s/frames.csv",v[3]);FILE*csv=fopen(ln,"w");fprintf(csv,"frame,instr,idle,polled,chr_out,chr_src,pal,sh2dma,spr_ent,tiles,pix,tmpix,uniq_tiles,dirty_tiles,gfx_pages,prog_pages\n");
  skipidle=getenv("SKIP")!=0;
  u32 kbit=getenv("KBIT")?strtoul(getenv("KBIT"),0,16):0;int kex=getenv("KEX")!=0;
  int inp=getenv("INPUT")?atoi(getenv("INPUT")):0;u32 rnd=inp*7919;
  s64 next=0;int f0=0;const char*sl=getenv("LOAD");if(sl){state(sl,0);f0=frame;next=((s64)f0)*419530;N+=f0;hs+=f0;}int sve=getenv("SAVE")?atoi(getenv("SAVE")):0;
  const s64 FC=419530;
  for(frame=f0;frame<N;frame++){if(sve&&frame&&frame%sve==0&&frame!=f0){sprintf(ln,"%s/s%05d.sav",v[3],frame);state(ln,1);}dohot=frame>=hs;memset(&st,0,sizeof st);memset(tseen,0,0x8000);memset(seen,0,0x4000);memset(pgseen,0,0x1000);u64 i0=icount,id0=idle_i,pl0=poll_i;
    if(inp){int f=frame-f0;inputs=extra=~0u;if(f<120||f%3000<100){if(f%40>30)inputs&=~0x1000000u;}else if(f%600<200&&f%60<6)inputs&=~0x10000000u;if(f>300&&f%4==0)rnd=rnd*1103515245u+12345u;if(f>300){u32 k=rnd>>8;inputs&=~(k&0x7f7fu);if((k&3)==3)inputs|=3;if((k&12)==12)inputs|=12;extra&=~(((k>>16)&7)<<16);}}
    if(kbit){int f=frame-f0;inputs=extra=~0u;if(f<100){if(f%40>30)inputs&=~0x1000000u;}else if(f%60>20&&f%60<30){if(kex)extra&=~kbit;else inputs&=~kbit;}}
    {static u32 rt[4096][3];static int n=-1;if(n<0){n=0;FILE*g=getenv("SCRIPT")?fopen(getenv("SCRIPT"),"r"):0;if(g){while(n<4096&&fscanf(g,"%u %u %x",rt[n],rt[n]+1,rt[n]+2)==3)n++;fclose(g);}} // teclas do DS, como no .nds
     if(n){static const u32 in[12]={0,0,0x1000000,0x10000000,8,4,1,2,0,0x40,0x20,0x10},ex[12]={0x40000,0x80000,0,0,0,0,0,0,0x20000};u32 h=0,a=0,e=0;for(int i=0;i<n;i++)if((u32)frame>=rt[i][0]&&(u32)frame<=rt[i][1])h|=rt[i][2];
       if((h&0x30c)==0x30c)a=0x20000;else for(int k=0;k<12;k++)if(h>>k&1){a|=in[k];e|=ex[k];}inputs=~a;extra=~e;}}
    next+=FC;vb_next=next;while(cyc<next){step();}
    render();if(!getenv("NOSS"))render_ss();for(int i=0;i<0x8000;i++)st.dirty+=(tseen[i]>>1)&1;int gp=0,pp=0;for(int i=0;i<0x4000;i++)gp+=seen[i];for(int i=0;i<0x1000;i++)pp+=pgseen[i];
    fprintf(csv,"%d,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%d,%d\n",frame,icount-i0,idle_i-id0,poll_i-pl0,st.chr_bytes,st.chr_src,st.pal,st.sh2dma,st.spr_ent,st.tiles,st.pix,st.tmpix,st.uniq,st.dirty,gp,pp);
    if(se&&frame%se==0)shot(v[3]);
    irq12=1;}
  if(getenv("MAP"))tmap(v[3]);fclose(csv);if(hs<N){sprintf(ln,"%s/hot.bin",v[3]);FILE*f=fopen(ln,"wb");fwrite(hot,4,0x880000,f);fclose(f);sprintf(ln,"%s/site.bin",v[3]);f=fopen(ln,"wb");fwrite(site,1,0x840000,f);fclose(f);}
  fprintf(stderr,"fim: pc %08x sr %x instr %llu\n",PC,SR,icount);return 0;}
