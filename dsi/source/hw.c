#include "hw.h"
#ifndef HOSTPC
#include <fat.h>
#include <malloc.h>
#include <unistd.h>
#endif
#define HASHB (8<<14)
State st DTCM_BSS; u32 icount DTCM_BSS,n_exit,n_interp; s32 cyc DTCM_BSS; int frame,use_aot;
u8 codebuf[CODEMAX] ALIGN(32) BIG; static u32 *btab; static int nb;
static u32*hasht;static u16*bord;static u32 sega[4]; // bord: blocos em ordem de endereco ARM; sega: endereco e tamanho dos trechos ITCM e NWRAM
int nwok;u8*nwb;u32 misl[24] ALIGN(32);static int lpend DTCM_BSS;
u8 ram[0x80000] ALIGN(65536) BIG;u8 spr[0x80000] ALIGN(32) BIG;u8 chr[0x800000] ALIGN(32) BIG;u16 pal[0x20000] ALIGN(32) BIG;
static u8 cram[0x400],cdec[0x400],ee[0x400],fram[0x400],onc[0x200]; u8 misc[0x100] ALIGN(4),snd[0x400] ALIGN(4);
u8 ssr[0x10000] ALIGN(4),cused[128]; u16*tslot DTCM_BSS,pslot[512] DTCM_BSS; u64 ssmd=~0ull;u32 sstd[16],sspd=1,ssreg[16],n_claim; u32 tk_dma,tk_sd,tk_build,n_chr,n_sd,n_page,n_gpage;
#define HOT ITCM_CODE __attribute__((target("arm")))
// Cache unico do SD: chave = pagina do programa (0..4095), 4096 + pagina de graficos, ou 20480 + pagina da BIOS. Relogio com segunda chance por "falta leve" (sem reler o SD).
#define NKEY (4096+16384+128)
static u8 pcache[NF0][4096] ALIGN(32) BIG; static u8*pmap[NKEY]; static u16 soft[NKEY],fkey[NF0+2048],act[NF0+2048]; static u8 fref[NF0+2048]; static int nact,hand;
static FILE*fprog,*fbios;FILE*fgfx; static int irq12,irq10,dmastat; static s32 t_dma=-1,t_spr=-1,next_e DTCM_BSS; static u32 chbank,flbank,dmatab,inputs=~0u,extra=~0u; static u16 eelatch;
#define FC 419530
#ifndef IDLECOST
#define IDLECOST 483
#endif
// Teclas do DS (bits de keysHeld: A B SEL START DIR ESQ CIMA BAIXO R L X Y) -> CPS-3, conferido na tela INPUT TEST do jogo.
// Y X L = soco fraco/medio/forte; B A R = chute fraco/medio/forte; SELECT = ficha; START; L+R+START+SELECT = chave TEST
void set_keys(u32 h){static const u32 in[12]={0,0,0x1000000,0x10000000,8,4,1,2,0,0x40,0x20,0x10},ex[12]={0x40000,0x80000,0,0,0,0,0,0,0x20000};u32 i=0,e=0;
  if((h&0x30c)==0x30c)i=0x20000;else for(int k=0;k<12;k++)if(h>>k&1){i|=in[k];e|=ex[k];}inputs=~i;extra=~e;}
// roteiro de controles (teste): linhas "quadro_ini quadro_fim teclas_do_DS" (teclas em hexadecimal); as teclas reais continuam valendo
static u32 (*rot)[3];static int nrot;
void rot_load(const char*n){FILE*f=fopen(n,"r");if(!f)return;rot=malloc(4096*12);u32*q;while(nrot<4096&&(q=rot[nrot],fscanf(f,"%u %u %x",q,q+1,q+2)==3))nrot++;fclose(f);}
u32 rot_keys(void){u32 h=0;static int p;while(p<nrot&&rot[p][1]+2<(u32)frame)p++;for(int i=p;i<nrot&&rot[i][0]<=(u32)frame;i++)if((u32)frame<=rot[i][1])h|=rot[i][2];return h;} // linhas em ordem crescente
static u8*fptr(int f){return f<NF0?pcache[f]:chr+(f-NF0)*4096;}
static void evict(int f){u32 k=fkey[f];if(k!=0xffff){pmap[k]=0;soft[k]=0xffff;fkey[f]=0xffff;}}
static void relist(void){nact=0;for(int f=0;f<NF0+2048;f++)if(f<NF0||!cused[(f-NF0)>>4])act[nact++]=f;hand=0;}
// o jogo passou a usar este bloco de 64 KB da RAM grafica: devolve as paginas emprestadas
NOINLINE void claim(u32 b){b&=127;if(cused[b])return;cused[b]=1;n_claim++;for(int i=0;i<16;i++)evict(NF0+b*16+i);memset(chr+b*65536,0,65536);relist();}
// Leitura antecipada: ao ler uma pagina nova do programa, as vizinhas entram numa fila e sao buscadas no tempo livre, sem expulsar pagina em uso.
static u16 pfq[256];static u8 pfw,pfr;u32 n_pf;
static void pfnear(u32 k){static const s8 d[]={1,2,-1,3,4,-2};for(int i=0;i<6;i++){u32 q=k+d[i];if(q<4096&&soft[q]==0xffff){pfq[pfw++]=q;if(pfw==pfr)pfr++;}}}
static int pfload(u32 k){if(soft[k]!=0xffff)return 0;static int h;int f=-1;for(int n=0;n<nact;n++){if(++h>=nact)h=0;if(fkey[act[h]]==0xffff){f=act[h];break;}}
  if(f<0)for(int n=0;n<64;n++){if(++h>=nact)h=0;int g=act[h];if(!fref[g]&&!pmap[fkey[g]]){f=g;break;}}
  if(f<0)return 0;evict(f);fseek(fprog,k<<12,SEEK_SET);if(fread(fptr(f),1,4096,fprog)!=4096)fatal("leitura do SD");fkey[f]=k;soft[k]=f;fref[f]=0;n_pf++;return 1;}
int pf_step(void){while(pfr!=pfw)if(pfload(pfq[pfr++]))return 1;return 0;}
void pf_boot(void){for(u32 k=0;k<320;k++)pfload(k);} // area de codigo do jogo (6000000-613FFFF): constantes e tabelas
// Flash 29F016: so a identificacao que a BIOS faz ao ligar (o conteudo ja esta gravado). k: 0/1 SIMM de programa, 2+ banco grafico
static struct{u8 st,id;}fl[2+64];static u32 mask(u32);
static void flw(int k,u32 ca,u8 c){int s=fl[k].st,o=fl[k].id;ca&=0x7ff;
  if(c==0xf0||c==0xff)fl[k].st=fl[k].id=0;else if(s==0&&ca==0x555&&c==0xaa)fl[k].st=1;else if(s==1&&ca==0x2aa&&c==0x55)fl[k].st=2;else if(s==2&&ca==0x555&&c==0x90){fl[k].st=0;fl[k].id=1;}else fl[k].st=0;
  if(k<2&&fl[k].id!=o)for(int i=0;i<2048;i++)pmap[k*2048+i]=0;} // em modo de identificacao nenhuma pagina do SIMM fica mapeada
static u32 flid(u32 ca){ca&=0xff;return ca==0?0x04:ca==1?0xad:0;}
static u8*idpage(u32 k){static u32 pg[1024];for(int i=0;i<1024;i++)pg[i]=(flid(i)*0x01010101u)^mask(0x06000000+(k<<12)+i*4);return(u8*)pg;}
static NOINLINE u8*miss(u32 k){if(k<4096&&fl[k>>11].id)return idpage(k);int f=soft[k];if(f!=0xffff){if(!fref[f]&&k<4096)pfnear(k);fref[f]=1;return pmap[k]=fptr(f);}
  u32 t=ticks();for(;;){if(++hand>=nact)hand=0;f=act[hand];if(!fref[f])break;fref[f]=0;if(fkey[f]!=0xffff)pmap[fkey[f]]=0;}
  evict(f);u8*d=fptr(f);FILE*h=k<4096?fprog:k<20480?fgfx:fbios;fseek(h,(k<4096?k:k<20480?k-4096:k-20480)<<12,SEEK_SET);if(fread(d,1,4096,h)!=4096)fatal("leitura do SD");
  if(k<4096){n_page++;pfnear(k);}else n_gpage++;n_sd++;fkey[f]=k;soft[k]=f;fref[f]=1;pmap[k]=d;tk_sd+=ticks()-t;return d;}
static inline u8*prg(u32 a){u32 p=(a>>12)&0xfff;u8*b=pmap[p];if(__builtin_expect(!b,0))b=miss(p);return b+(a&0xfff);}
static inline u8*bio(u32 a){u32 p=20480+((a>>12)&127);u8*b=pmap[p];return(b?b:miss(p))+(a&0xfff);}
static inline u8 G(u32 a){a&=0x3ffffff;u32 p=4096+(a>>12);u8*b=pmap[p];if(__builtin_expect(!b,0))b=miss(p);return b[a&0xfff];}
static inline const u8*prgfx(u32 a){a&=0x3ffffff;u32 p=4096+(a>>12);u8*b=pmap[p];return(b?b:miss(p))+(a&0xfff);}
// decifra a RAM de cache C0000000
static u32 rol16(u32 v,int n){return((v<<n)|(v>>(16-n)))&0xffff;} static u32 rx(u32 v,u32 x){u32 r=(v+rol16(v,2))&0xffff;return rol16(r,4)^(r&(v^x));}
static u32 mask(u32 a){u32 k2=0x0C129981;a^=0xA55432B4;u32 v=(a&0xffff)^0xffff;v=rx(v,k2&0xffff);v^=(a>>16)^0xffff;v=rx(v,k2>>16);v^=(a&0xffff)^(k2&0xffff);return v|(v<<16);}
#define C32(o) BS32(*(u32*)(chr+((o)&0x7ffffc)))
// ---- Descompressao adiada. A origem e ROM, entao cada pedido entra numa fila e e feito no tempo livre do quadro; se a tela ou o jogo precisar do trecho antes, ele e completado na hora.
typedef struct{u32 cur,end,src,dict;u8 cmd,last,a,b;}Job; // cur: proximo byte de destino; estado do decodificador para retomar
#define NJOB 2048
static Job jb[NJOB];static u32 jh,jt; // fila circular: pedidos jh..jt-1; terminado ou cancelado = cur>=end
static u16 tj[0x8000]; // por bloco de 256 bytes: 0 = nada pendente, senao 1+vaga do ultimo pedido; 0x8000 = pode haver mais de um
u32 n_forced,tk_idle; static u8 dtab[512] ALIGN(4) DTCM_BSS; static u32 dtabk=~0u;
static const u8*sp,*spe;static u32 spa;static NOINLINE u8 srefill(void){sp=prgfx(spa);spe=sp+4096-(spa&0xfff);spa=(spa&~0xfffu)+4096;return*sp++;}
#define NX() (__builtin_expect(sp==spe,0)?srefill():*sp++)
#define SPOS (sp?spa-(u32)(spe-sp):spa)
// avanca o pedido ate pelo menos lim. Escreve por blocos: monta em memoria rapida e copia em palavras.
// blocos cuja copia para a VRAM ainda esta marcada para o proximo VBlank: guarda o conteudo antes de escrever por cima
#ifdef HOSTPC
#define COW(a,b)
#else
u32 cowb[1024];volatile u32 pend;
#define COW(a,b) do{if(pend)for(u32 t_=(a)>>8,e_=((b)-1)>>8;t_<=e_&&t_<0x8000;t_++)if(cowb[t_>>5]>>(t_&31)&1)cow(t_);}while(0)
#endif
static HOT NOINLINE void jrun(Job*j,u32 lim){ u32 e=j->end;if(lim>e)lim=e;
  while(j->cur<lim){u32 stop=(j->cur+2048)&~2047u;if(stop>e)stop=e;u32 d0=j->cur;claim(d0>>16);claim(((stop+4095<e?stop+4095:e-1))>>16);COW(d0,stop+4096<e?stop+4096:e);
    if(j->cmd&&dtabk!=(j->dict<<2|j->cmd)){dtabk=j->dict<<2|j->cmd;u32 n=j->cmd==2?256:512;for(u32 i=0;i<n;){u32 z=j->dict+i,m=4096-(z&0xfff);if(m>n-i)m=n-i;memcpy(dtab+i,prgfx(z),m);i+=m;}
      if(j->cmd==2)for(u32 i=0;i<64;i++)((u32*)dtab)[i]&=0x7f7f7f7f;}
    spa=j->src;sp=spe=0;
    #define BUFN 1024
    u32 bw[(BUFN+552)/4];u8*buf=(u8*)bw+(d0&3),*w=buf,*we;u8*out=chr+d0;u32 rest=e-d0,tgt=stop-d0,done=0; // buf tem o mesmo alinhamento do destino
    #define FLUSHB() do{u32 n=w-buf;if(n>rest-done)n=rest-done;memcpy(out+done,buf,n);done+=n;u8*nb=(u8*)bw+((d0+done)&3);buf=nb;w=nb;}while(0)
    #define FILL(v,n) do{int k_=(n);u32 v_=(v);while(k_--)*w++=v_;}while(0)
    if(j->cmd==0){while(done<tgt){u32 x=NX();sp--;(void)x;u32 n=spe-sp;if(n>tgt-done)n=tgt-done;memcpy(out+done,sp,n);sp+=n;done+=n;}}
    else if(j->cmd==2){u32 last=j->last;
      #define CP(x) do{u32 y=(x);if(y&0x40)FILLW(last,(y&63)+1);else *w++=last=y&63;}while(0)
      // repeticao: ate 8 pontos por salto direto; as longas alinham e gravam em palavras (podem escrever ate 7 bytes alem, que o proximo codigo cobre)
      #define FILLW(v,n) do{u32 k_=(n),v_=(v);if(k_<=8){switch(k_){case 8:w[7]=v_;case 7:w[6]=v_;case 6:w[5]=v_;case 5:w[4]=v_;case 4:w[3]=v_;case 3:w[2]=v_;case 2:w[1]=v_;default:w[0]=v_;}w+=k_;}\
        else{u8*z_=w+k_;w[0]=w[1]=w[2]=v_;u32*x_=(u32*)(((uintptr_t)w+3)&~(uintptr_t)3),q_=v_|v_<<8;q_|=q_<<16;do{x_[0]=q_;x_[1]=q_;x_+=2;}while((u8*)x_<z_);w=z_;}}while(0)
      // ponteiros locais e pares lidos de uma vez; a pagina de origem so troca quando acaba. Sobra maxima por codigo: 128 bytes (cabe no buffer)
      const u16*dt=(const u16*)dtab;const u8*p=prgfx(spa),*pe=p+4096-(spa&0xfff);u32 pg=(spa&~0xfffu)+4096,CX=0x4040;
      while(done<tgt){u32 lim2=tgt-done;if(lim2>BUFN-8)lim2=BUFN-8;we=buf+lim2;
        while(w<we){if(__builtin_expect(p==pe,0)){p=prgfx(pg);pe=p+4096;pg+=4096;}u32 c=*p++;
          if(c&0x80){u32 t=dt[c&0x7f];if(__builtin_expect(!(t&CX),1)){w[0]=t;last=t>>8;w[1]=last;w+=2;}else{CP(t&0xff);CP(t>>8);}}else CP(c);}
        FLUSHB();}
      j->last=last;spa=pg-(u32)(pe-p);sp=spe=0;}
    else {int a=j->a,b=j->b;
      #define P8(x) do{int y=(x);if(a==b){FILL(a,y+1);b=(u8)~a;}else{b=a;a=y;*w++=y;}}while(0)
      while(done<tgt){u32 c=NX();for(int k=0;k<8;k++,c<<=1){u32 x=NX();if(c&0x80){P8(dtab[x*2]);P8(dtab[x*2+1]);if(w-buf>16)FLUSHB();}else P8(x);if(w-buf>256)FLUSHB();if(done+(w-buf)>=rest)break;}FLUSHB();}
      j->a=a;j->b=b;}
    j->src=SPOS;j->cur=d0+done;}}
// termina o que falta no bloco t (256 bytes). Os trechos pendentes nunca se sobrepoem: jadd cancela ou completa o antigo
static HOT NOINLINE void tneed(u32 t){u32 v=tj[t],a=t<<8,b=a+256,t0=ticks(),s0=tk_sd;tj[t]=0;
  if(!(v&0x8000)){Job*j=jb+v-1;if(j->cur<j->end&&j->cur<b&&j->end>a){n_forced++;jrun(j,b+1024);}else return;}
  else{n_forced++;for(u32 i=jh;i!=jt;i++){Job*j=jb+i%NJOB;if(j->cur<j->end&&j->cur<b&&j->end>a)jrun(j,b+1024);}}
  tk_dma+=ticks()-t0-(tk_sd-s0);}
// garante que [a,b) da RAM grafica esteja pronto
NOINLINE void chr_need(u32 a,u32 b){for(u32 t=a>>8;t<=(b-1)>>8;t++)if(tj[t&0x7fff])tneed(t&0x7fff);}
static inline void jskip(void){while(jh!=jt&&jb[jh%NJOB].cur>=jb[jh%NJOB].end)jh++;}
u32 jq_len(void){return jt-jh;}
int chr_step(void){jskip();if(jh==jt)return 0;u32 t0=ticks(),s0=tk_sd;Job*j=jb+jh%NJOB;jrun(j,(j->cur&~2047u)+2048);jskip();(void)s0;tk_idle+=ticks()-t0;return 1;}
static inline void jover(Job*j,u32 dst,u32 e){if(j->cur<j->end&&j->cur<e&&j->end>dst){if(!(j->cur>=dst&&j->end<=e))jrun(j,j->end);j->cur=j->end;}}
static void jadd(int cmd,u32 src,u32 dst,u32 len){u32 e=dst+len,ta=dst>>8,tb=(e-1)>>8,lv=0;int all=0;
  for(u32 t=ta;t<=tb;t++){u32 v=tj[t];if(v&0x8000)all=1;else if(v&&v!=lv){lv=v;jover(jb+v-1,dst,e);}}
  if(all)for(u32 i=jh;i!=jt;i++)jover(jb+i%NJOB,dst,e);
  jskip();if(jt-jh==NJOB){Job*j=jb+jh%NJOB;jrun(j,j->end);jskip();}
  u32 id=jt%NJOB+1;for(u32 t=ta;t<=tb;t++){u32 v=tj[t];
    if(v&0x8000)v=0x8000;else if(v){Job*j=jb+v-1;v=v!=id&&j->cur<j->end&&j->cur<(t+1)<<8&&j->end>t<<8?0x8000:0;}tj[t]=id|v;}
  jb[jt++%NJOB]=(Job){dst,e,src,dmatab,cmd,0,0xfe,0xff};}
static void chardma(u32 la){u32 t0=ticks();la&=0x7ffffc;
  for(int i=0;i<0x1000;i+=3){u32 p=(la+i*4)&0x7ffffc;chr_need(p,p+12);claim(p>>16);claim((p+11)>>16);u32 w0=C32(p),w1=C32(p+4),w2=C32(p+8);if(w0&0x01000000)break;
    u32 cmd=(w0>>21)&7,len=((w0&0x1fffff)+1)*8,dst=(w1*8)&0x7fffff,src=w2*2-0x400000;if(cmd==4){dmatab=src;continue;}if(cmd!=0&&cmd!=2&&cmd!=3)continue;
    if(dst+len>0x800000)len=0x800000-dst;n_chr+=len;jadd(cmd,src,dst,len);
    for(u32 q=dst>>8;q<=(dst+len-1)>>8;q++)tslot[q]|=0x8000;}
  dmastat|=2;t_dma=cyc+2500;if(t_dma<next_e)next_e=t_dma;tk_dma+=ticks()-t0;}
#define M32(o) (*(u32*)(misc+(o)))
static HOT NOINLINE void paldma(void){u32 s=M32(0xa0)*2-0x400000,d=M32(0xa4),fd=M32(0xa8),n=M32(0xac),len=n>>16;if(n&1)len+=0x10000;
  u16 tb[3][32];int fade=(fd&0x40400040)!=0;
  if(fade){int f[3]={(fd>>24)&0x7f,(fd>>16)&0x7f,fd&0x7f};for(int k=0;k<3;k++)for(int c=0;c<32;c++){int r=c;if(f[k]&0x40){int v=f[k]&31;r=(f[k]&0x20)?31-(((31-c)*(31-v))/31):c*v/31;}tb[k][c]=r<<(k*5);}}
  for(u32 i=0;i<len;){const u8*g=prgfx(s+i*2);u32 n=(4096-((s+i*2)&0xfff))>>1;if(!n)n=1;if(n>len-i)n=len-i; // s e sempre par
    for(;n--;i++,g+=2){u32 c=g[0]<<8|g[1];if(fade)c=(c&0x8000)|tb[0][c&31]|tb[1][(c>>5)&31]|tb[2][(c>>10)&31];u32 x=(d+i)&0x1ffff;pal[x]=c;}}
  if(len){for(u32 q=d>>8;q<=(d+len-1)>>8;q++){pslot[q&511]|=0x8000;if((q&511)>>1==0xff)sspd=1;}}
  #ifdef HOSTPC
  for(u32 i=0;i<len;i++){u32 c=(G(s+i*2)<<8)|G(s+i*2+1);if(fd&0x40400040){int ch[3]={c&31,(c>>5)&31,(c>>10)&31},f[3]={(fd>>24)&0x7f,(fd>>16)&0x7f,fd&0x7f};
      for(int k=0;k<3;k++)if(f[k]&0x40){int v=f[k]&31;ch[k]=(f[k]&0x20)?31-(((31-ch[k])*(31-v))/31):ch[k]*v/31;}c=(c&0x8000)|ch[0]|ch[1]<<5|ch[2]<<10;}
    u32 x=(d+i)&0x1ffff;if(pal[x]!=c)fatal("paldma difere");pslot[x>>8]|=0x8000;if(x>>9==0xff)sspd=1;}
  #endif
  dmastat|=4;t_dma=cyc+2500;if(t_dma<next_e)next_e=t_dma;}
// O jogo dispara a copia da lista 4 vezes seguidas por quadro e so a ultima vale (o CPS-3 desenha a copia mais nova). A montagem fica pendente, com os registradores
// guardados no disparo, e e feita uma vez: antes da primeira escrita na RAM de sprites ou no fim do quadro.
static NOINLINE void lbuild(void){lpend=0;build_list();}
#define LB() do{if(__builtin_expect(lpend,0))lbuild();}while(0)
static void ppuw(u32 o,u32 v,u32 m){u32 old=M32(o),n=(old&~m)|(v&m);M32(o)=n;
  if(o==0x80&&(m&0xff)&&(old&9)==9&&!(n&1)){memcpy(misl,misc,sizeof misl);lpend=1;dmastat|=1;t_spr=cyc+100;if(t_spr<next_e)next_e=t_spr;}
  if(o==0x84&&(m>>16))chbank=(n>>16)&7; if(o==0x88&&(m>>16))flbank=((n>>16)-2)&0x3f;
  if(o==0x98&&(m>>16)&&(n&0x00400000))chardma(((M32(0x94)&0xffff)|((n>>16)&0x3f)<<16)*4);
  if(o==0xac&&(m&0xffff)&&(n&2))paldma();}
u32 rd8(u32),rd16(u32),rd32(u32);void wr8(u32,u32),wr16(u32,u32),wr32(u32,u32);
#define O32(o) (*(u32*)(onc+(o)))
#include "cdmin.h"
static int dmairq,dmavec,dmalev;static u32 cybase; // cybase: ciclos dos quadros anteriores, para o temporizador nao saltar
static u32 dmx(u32 a,int z){a&=0x1fffffff;if(!(a<0x80000||(a>>24)==6))return 0;u32 k=mask(a&~3);return z==0?(k>>((3-(a&3))*8))&0xff:z==1?((a&2)?k&0xffff:k>>16):k;} // o DMA le a ROM sem decifrar
#ifdef HOSTPC
static void rsync_(u32*p); // avisa o conferidor de blocos que a RAM mudou por fora
#define RSYNC(p) rsync_((u32*)(p))
#else
#define RSYNC(p)
#endif
static void sh2dma(void){for(int c=0;c<2;c++){u32 b=0x180+c*16,ch=BS32(O32(b+12));if((ch&3)==1&&(BS32(O32(0x1b0))&1)){u32 s=BS32(O32(b)),d=BS32(O32(b+4)),n=BS32(O32(b+8))&0xffffff;int sz=(ch>>10)&3,dm=(ch>>14)&3,sm=(ch>>12)&3,u=sz==0?1:sz==1?2:4,si=sm==1?u:sm==2?-u:0,di=dm==1?u:dm==2?-u:0;
  if(!n)n=0x1000000;while(n--){if(sz==0)wr8(d,rd8(s)^dmx(s,0));else if(sz==1)wr16(d,rd16(s)^dmx(s,1));else wr32(d,rd32(s)^dmx(s,2));if((d&0xdf000000)==0x02000000)RSYNC(ram+(d&0x7fffc));s+=si;d+=di;}O32(b)=BS32(s);O32(b+4)=BS32(d);O32(b+8)=0;O32(b+12)=BS32(ch|2);
  if(ch&4){dmairq=1;dmavec=onc[0x1a3+c*8];dmalev=onc[0xe2]&15;next_e=cyc;}}}}
static void divu64(s64 a,s32 b){if(!b)return;s64 q=a/b;s32 r=a%b;if(q>0x7fffffffLL)q=0x7fffffff;if(q<-0x80000000LL)q=-0x80000000LL;u32 Q=BS32((u32)q),H=BS32((u32)r);O32(0x104)=O32(0x114)=O32(0x11c)=Q;O32(0x110)=O32(0x118)=H;}
static u32 onr(u32 o){if(o==0x12)return((cybase+cyc)>>11)&0xff;if(o==0x13)return((cybase+cyc)>>3)&0xff;if(o==4)return 0x84;return onc[o];}
#ifdef HOSTPC
static u32 slc[2][0x100][2];static u32 slp[65536];
#define SLC(w) (slc[w][a>>24][frame&1]++,slp[(PC>>1)&0xffff]++)
#else
#define SLC(w)
#endif
static NOINLINE u32 slowr(u32 a,int sz){SLC(0);u32 t=a>>29,m=sz==4?~0u:(1u<<(sz*8))-1,sh=(4-(a&3)-sz)*8,v=0;
  if(t==6)return(*(u32*)(cram+(a&0x3fc))>>sh)&m;
  if(t>=2){if(a>=0xfffffe00){for(int i=0;i<sz;i++)v=v<<8|onr((a+i)&0x1ff);return v;}return 0;}
  a&=0x1fffffff;u32 o=a&~3;
  switch(a>>24){case 0:v=*(u32*)bio(o);break;case 3:v=BS32(*(u32*)(fram+(o&0x3ff)));break;
   case 4:if(a<0x04080000)v=*(u32*)(spr+(o&0x7ffff));else if(a<0x040c0000){u32 i=(o&0x3ffff)>>1;v=pal[i]<<16|pal[i+1];}
     else if(a>=0x04100000&&a<0x04200000){u32 c=chbank*0x100000+(o&0xfffff);chr_need(c,c+4);claim(c>>16);v=C32(c);}else if(a>=0x04200000&&a<0x04400000&&fl[2+flbank].id){u32 c=(o&0x1fffff)>>1;v=flid(c)*0x01010000u|flid(c+1)*0x0101u;}else if(a>=0x04200000&&a<0x04400000){u32 g=flbank*0x200000+(o&0x1fffff);v=G(g)<<24|G(g+1)<<16|G(g+2)<<8|G(g+3);}
     else if(a>=0x040e0000&&a<0x040e0400)v=BS32(*(u32*)(snd+(o&0x3ff)));else if(o==0x040c000c)v=dmastat;break;
   case 5:if(o==0x05140000)return sz==4?scsir(0)<<16|scsir(1):scsir((a>>1)&1);if(o==0x05000000)v=inputs;else if(o==0x05000004)v=extra;else if(o>=0x05000a00&&o<0x05000a20)v=~0u;
     else if(o>=0x05001100&&o<0x05001180){u32 w=BS32(*(u32*)(ee+(o&0x7f)));eelatch=(a&2)?w:w>>16;}else if(o==0x05001200)v=eelatch;
     else if(o>=0x05040000&&o<0x05050000)v=BS32(*(u32*)(ssr+(o&0xffff)));break;}
  return(v>>sh)&m;}
#ifdef HOSTPC
static void ref_sync(void),ref_key(u32);
#endif
static u32 n_slw;
static NOINLINE void sloww(u32 a,u32 d,int sz){SLC(1);n_slw++;u32 t=a>>29,sh=(4-(a&3)-sz)*8,m=(sz==4?~0u:((1u<<(sz*8))-1))<<sh;
  if(t<2||t==6){d=(d<<sh)&m;
   #define PUT(p) do{u32*q=(u32*)(p);*q=(*q&~m)|d;}while(0)
   #define PUTB(p) do{u32*q=(u32*)(p);*q=BS32((BS32(*q)&~m)|d);}while(0)
   if(t==6){u32 o=a&0x3fc;PUT(cram+o);*(u32*)(cdec+o)=*(u32*)(cram+o)^mask(0xc0000000+o);return;}
   a&=0x1fffffff;u32 o=a&~3;
   switch(a>>24){case 3:PUTB(fram+(o&0x3ff));break;
    case 4:if(a<0x04080000){LB();PUT(spr+(o&0x7ffff));}else if(a<0x040c0000){u32 i=(o&0x3ffff)>>1;if(m>>16)pal[i]=(pal[i]&~(m>>16))|d>>16;if(m&0xffff)pal[i+1]=(pal[i+1]&~m)|(d&0xffff);pslot[i>>8]|=0x8000;if(i>>9==0xff)sspd=1;}
      else if(a<0x040c0100)ppuw(o&0xff,d,m);else if(a>=0x04200000&&a<0x04400000)flw(2+flbank,(a&0x1fffff)>>1,d>>sh);else if(a>=0x04100000&&a<0x04200000){u32 c=chbank*0x100000+(o&0xfffff);chr_need(c,c+4);claim(c>>16);COW(c,c+4);PUTB(chr+c);tslot[c>>8]|=0x8000;}
      else if(a>=0x040e0000&&a<0x040e0400){
        #ifdef HOSTPC
        ref_sync();
        #endif
        PUTB(snd+(o&0x3ff));if((o&0x3ff)==0x200){snd_key(BS32(*(u32*)(snd+0x200))>>16);
        #ifdef HOSTPC
        ref_key(BS32(*(u32*)(snd+0x200))>>16);
        #endif
        }}break;
    case 6:flw((a>>23)&1,(a&0x7fffff)>>2,d>>sh);break;
    case 5:if(o==0x05140000){if(sz==4){scsiw(0,d>>16);scsiw(1,d);}else scsiw((a>>1)&1,d>>sh);}else if(o==0x05100000)irq12=0;else if(o==0x05110000)irq10=0;else if(o>=0x05001080&&o<0x05001100)PUTB(ee+(o&0x7f));else if(o>=0x05040000&&o<0x05050000){u32 c=o&0xffff;PUTB(ssr+c);if(c<0x4000)ssmd|=1ull<<(c>>8);else if(c>=0x8000){c=(c-0x8000)>>6;sstd[c>>5]|=1u<<(c&31);}}else if(o>=0x05050000&&o<0x05050030){u32*g=ssreg+((o&0x3f)>>2);*g=(*g&~m)|d;}break;}
   return;}
  if(a>=0xfffffe00){u32 o=a&0x1ff;if(sz==4&&o>=0x100){if(o>=0x120&&o<0x140)o-=0x20;O32(o)=BS32(d);if(o==0x104)divu64((s32)d,BS32(O32(0x100)));else if(o==0x114)divu64(((s64)(s32)BS32(O32(0x110))<<32)|d,BS32(O32(0x100)));if(o==0x18c||o==0x19c||o==0x1b0)sh2dma();}
    else for(int i=0;i<sz;i++)onc[o+i]=d>>((sz-1-i)*8);}}
#define ISSS(a) (((a)&0xdfff0000)==0x05040000)
#define ISSPR(a) (((a)&0xdff80000)==0x04000000)
#define ISRAM(a) (((a)&0xdf000000)==0x02000000)
#define ISPRG(a) (((a)&0xdf000000)==0x06000000)
// Prova de volta ociosa: durante uma volta interpretada, guarda o valor antigo de cada palavra da RAM escrita; no fim todas tem de estar iguais.
static int wlon DTCM_BSS;static int wn;static struct{u32 a,v;}wl[256];
static NOINLINE void wlog_(u32 a){if(wlon!=1)return;a&=0x7fffc;for(int i=0;i<wn;i++)if(wl[i].a==a)return;if(wn==256){wlon=2;return;}wl[wn].a=a;wl[wn++].v=*(u32*)(ram+a);}
#define WL(a) do{if(__builtin_expect(wlon,0))wlog_(a);}while(0)
static int wsame(u32*c0,u32*c1){if(wlon!=1)return 0;for(int i=0;i<wn;i++){u32*p=(u32*)(ram+wl[i].a);if(p!=c0&&p!=c1&&*p!=wl[i].v)return 0;}return 1;}
HOT u32 rd32(u32 a){if(ISRAM(a))return*(u32*)(ram+(a&0x7fffc));if(ISPRG(a))return*(u32*)prg(a&~3);return slowr(a&~3,4);}
HOT u32 rd16(u32 a){if(ISRAM(a))return*(u16*)(ram+((a&0x7fffe)^2));if(ISPRG(a))return*(u16*)prg((a&~1)^2);if(ISSS(a)){u32 c=a&0xfffe;return ssr[c]<<8|ssr[c+1];}return slowr(a&~1,2);}
HOT u32 rd8(u32 a){if(ISRAM(a))return ram[(a&0x7ffff)^3];if(ISPRG(a))return*prg(a^3);if(ISSS(a))return ssr[a&0xffff];return slowr(a,1);}
HOT void wr32(u32 a,u32 d){if(ISRAM(a)){WL(a);*(u32*)(ram+(a&0x7fffc))=d;}else if(ISSPR(a)){LB();*(u32*)(spr+(a&0x7fffc))=d;n_slw++;}else sloww(a&~3,d,4);}
static inline void ssmark(u32 c){if(c<0x4000)ssmd|=1ull<<(c>>8);else if(c>=0x8000){c=(c-0x8000)>>6;sstd[c>>5]|=1u<<(c&31);}}
#define ISPAL(a) (((a)&0xdffc0000)==0x04080000)
static inline void palw(u32 a,u32 d){u32 i=(a&0x3ffff)>>1;n_slw++;if(pal[i]!=(u16)d){pal[i]=d;pslot[i>>8]|=0x8000;if(i>>9==0xff)sspd=1;}}
HOT void wr16(u32 a,u32 d){if(ISRAM(a)){WL(a);*(u16*)(ram+((a&0x7fffe)^2))=d;}else if(ISSS(a)){u32 c=a&0xfffe;u16 v=(u16)((d&0xff)<<8|((d>>8)&0xff));if(*(u16*)(ssr+c)!=v){*(u16*)(ssr+c)=v;ssmark(c);}}else if(ISPAL(a))palw(a,d);else if(ISSPR(a)){LB();*(u16*)(spr+((a&0x7fffe)^2))=d;n_slw++;}else sloww(a&~1,d&0xffff,2);}
HOT void wr8(u32 a,u32 d){if(ISRAM(a)){WL(a);ram[(a&0x7ffff)^3]=d;}else if(ISSS(a)){u32 c=a&0xffff;if(ssr[c]!=(u8)d){ssr[c]=d;ssmark(c);}}else sloww(a,d&0xff,1);}
static NOINLINE u32 fetchs(u32 a){if(a>>29==6)return*(u16*)(cdec+((a&0x3fe)^2));a&=0x1fffffff;if(a<0x80000)return*(u16*)bio(a^2);if(a>>24==2)return*(u16*)(ram+((a&0x7fffe)^2));fatal("fetch invalido");return 0;}
static inline u32 fetch(u32 a){if(ISPRG(a))return*(u16*)prg(a^2);return fetchs(a);}
#ifdef HOSTPC
#include "hostlog.h"
#endif
static void exc(int vec,int lev){R[15]-=4;wr32(R[15],SR);R[15]-=4;wr32(R[15],PC);if(lev>=0)SR=(SR&~0xf0)|lev<<4;PC=rd32(VBR+vec*4);cyc+=13;}
#define DSI_BUILD 1
#include "../../src/sh2_step.h"
#ifdef HOSTPC
#include "hostlock.h"
#endif
// ---- acesso lento chamado pelos blocos recompilados (cyc e reconstruido a partir do orcamento)
#define IN cyc=next_e-st.budget
#define OUT st.budget=next_e-cyc
u32 a_rd32(u32 a){IN;u32 v=rd32(a);OUT;return v;} u32 a_rd16(u32 a){IN;u32 v=(s16)rd16(a);OUT;return v;} u32 a_rd8(u32 a){IN;u32 v=(s8)rd8(a);OUT;return v;}
void a_wr32(u32 a,u32 d){IN;wr32(a,d);OUT;} void a_wr16(u32 a,u32 d){IN;wr16(a,d);OUT;} void a_wr8(u32 a,u32 d){IN;wr8(a,d);OUT;}
void a_exec(u32 op,u32 pc){u32 b=st.budget;exec(op,pc);st.budget=b;}
// Lacos de copia do proprio jogo: executa em C as iteracoes que cabem no orcamento, sempre deixando a ultima para o bloco normal. Mesmos acessos, mesma ordem, mesmos ciclos.
u32 n_idm; HOT void a_idm(u32 id,u32 cost){u32*r=st.r;s32 b=st.budget;s32 c=cost;u32 n=0;
  if(b<c)return;
  if(id==0){u32 pd=r[5],ps=r[4];if(!ISRAM(pd)||!ISRAM(ps)||((pd|ps)&3))return;u32*D=(u32*)(ram+(pd&0x7fffc)),*S=(u32*)(ram+(ps&0x7fffc));u32 d=*D,s=*S;
    while(b>=c&&(s32)(r[6]+1)<(s32)r[7]){u32 q=d&0x7fffc;if(!ISRAM(d)||q==(pd&0x7fffc)||q==(ps&0x7fffc)||(ISRAM(s)&&(((s+1)&0x7fffc)==(pd&0x7fffc)||((s+1)&0x7fffc)==(ps&0x7fffc))))break;ram[(d&0x7ffff)^3]=ISSS(s+1)?ssr[(s+1)&0xffff]:rd8(s+1);d++;s+=2;r[6]++;b-=c;n++;}*D=d;*S=s;}
  else if(id==1){while(b>=c&&(s32)(r[7]+1)<(s32)r[5]&&(ISRAM(r[4])||ISSPR(r[4]))){wr32(r[4],r[6]);r[4]+=4;r[7]++;b-=c;n++;}}
  else if(id==2){while(b>=c&&(s32)(r[5]+1)<(s32)r[0]&&ISSS(r[7])){wr16(r[7],rd8(r[6]));r[5]++;r[6]++;r[7]+=2;b-=c;n++;}}
  else if(id==3){while(b>=c&&(s32)((r[0]+2)&0xffff)<(s32)r[12]&&((ISPAL(r[1])&&ISPAL(r[1]+7))||(ISSPR(r[1])&&ISSPR(r[1]+7)))){r[0]+=2;for(int k=0;k<4;k++){wr16(r[1],rd16(r[4])+r[k&1?7:5]);r[4]+=2;r[1]+=2;}b-=c;n++;}}
  // monta blocos de sprite na RAM de video a partir da tabela do quadro de animacao; 5 = espelhado na horizontal
  else if(id==4||id==5){LB();u32 a0=rd16(r[15]+26),b0=rd16(r[15]+30),k1=rd16(r[4]+0x236),k2=rd16(r[4]+0x238);
    while(b>=c&&(s32)(s16)(r[11]+1)<(s32)r[9]&&ISSPR(r[12])&&ISSPR(r[12]+15)&&!(r[12]&1)){u32 p=r[14],d=r[12]&0x7fffe,x2=rd16(p+4),x3=rd16(p+6),t=(x3&0xffff)>>12;
      #define SPW(o,v) *(u16*)(spr+((d+(o))^2))=(v)
      SPW(0,rd16(p)+a0);SPW(2,rd16(p+2)+b0);SPW(4,(id==4?x2+k1:-x2-k1)&r[13]);SPW(6,(k2-x3)&r[13]);SPW(10,t|r[1]);SPW(8,rd16(r[8]+t*2));
      r[14]+=8;r[12]+=16;r[11]++;n_slw++;b-=c;n++;}}
  else if(id==6||id==7){u32 v=r[5]<<16|(r[7]&0xffff);while(b>=c&&r[4]+4<r[6]&&!(r[4]&3)&&(ISRAM(r[4])||ISSPR(r[4]))){wr32(r[4],v);r[4]+=4;b-=c;n++;}}
  st.budget=b;n_idm+=n;}
extern void x_enter(u32 code,State*s,u8*ram);
static inline int bfind_(u32 pc){int a=0,b=nb-1;while(a<=b){int m=(a+b)>>1;u32 v=btab[m*3];if(v==pc)return m;if(v<pc)a=m+1;else b=m-1;}return -1;}
static HOT int bfind(u32 pc){return bfind_(pc);}
#define SCHED 0x06000860
#define BSCHED 0xfa4
// contadores de voltas ociosas da BIOS: 2000600 so influi no fluxo se a palavra 2000000 for 1; 2018e50 e so estatistica
#define BC0 ((u32*)(ram+0x600))
#define BC1 ((u32*)(ram+0x18e50))
static void sete(s32 lim){next_e=lim;if(t_dma>=0&&t_dma<next_e)next_e=t_dma;if(t_spr>=0&&t_spr<next_e)next_e=t_spr;}
#ifndef ENTER
#define ENTER(i) x_enter(btab[(i)*3+1],&st,ram)
#endif
// contador de voltas do escalonador: so ele o le (0x6000852 e 0x60008da) e so testa ==0 e >=2, entao de 2 em diante nao muda o caminho
#define WCNT (*(u32*)(ram+0x7f0c))
u32 n_per;
#define PERCMP 92 // r0-r15, sr, t, pr, gbr, vbr, mach, macl
// executa um quadro: 419530 ciclos SH-2. Eventos e interrupcoes so em inicio de bloco; espera do escalonador e pulada de forma exata.
void run_frame(void){ irq12=1; s32 lim=FC; sete(lim); s32 lp=-1;int pn=0;
  while(cyc<lim){
    if(cyc>=next_e){if(t_dma>=0&&cyc>=t_dma){t_dma=-1;dmastat&=~6;irq10=1;}if(t_spr>=0&&cyc>=t_spr){t_spr=-1;dmastat&=~1;}sete(lim);}
    if(irq12|irq10){u32 L=(SR>>4)&15;if(irq12&&L<12)exc(70,12);else if(irq10&&L<10)exc(69,10);}
    if(dmairq&&((SR>>4)&15)<dmalev){dmairq=0;exc(dmavec,dmalev);}
    if(PC==BSCHED){ // escalonador da BIOS: mesma prova, uma volta completa das tarefas (contador em @r12) sem mudar registradores nem RAM
      static int bf=-1,bv,bs;static State bp;static u32 bw,bc,c0_,c1_;static s32 b0,bi;if(bf!=frame){bf=frame;bv=bs=0;}bv++;
      if(bs==0&&bv%16==0&&bv<=48&&next_e-cyc>90000&&ISRAM(R[12])&&*(u32*)ram!=1){bs=1;c0_=*BC0;c1_=*BC1;bp=st;bw=n_slw;bc=rd32(R[12]);wn=0;wlon=1;b0=cyc;}
      else if(bs==1&&rd32(R[12])==bc){bs=2;if(n_slw==bw&&!memcmp(&bp,&st,PERCMP)&&*BC0==c0_+1&&*BC1==c1_+1&&wsame(BC0,BC1)){bs=3;bi=cyc-b0;b0=cyc;}wlon=0;}
      else if(bs==3&&rd32(R[12])==bc){bs=2;if(!memcmp(&bp,&st,PERCMP)){s32 d=cyc-b0;cyc+=d-bi;s32 k=(next_e-1-cyc)/d;if(d>0&&k>0){cyc+=k*d;*BC0+=k;*BC1+=k;RSYNC(BC0);RSYNC(BC1);n_per++;}}}}
    if(PC==SCHED&&R[11]==0){s32 d=cyc-lp;
#ifdef HOSTPC
 static int eps=-1,enp;if(eps<0){eps=getenv("PASS")!=0;enp=getenv("NOPER")!=0;}
 if(eps)fprintf(stderr,"%d ",d);
#endif
pn=lp>=0&&d==IDLECOST?pn+1:0;lp=cyc;if(pn>=2){if(next_e>cyc)cyc=next_e;pn=0;lp=-1;continue;}
      // espera com outro custo: se registradores e RAM ficam identicos de uma volta para a outra, sem escrita fora da RAM, o futuro ate o proximo evento e periodico
      static s32 ld_;static int same,pv;static State ps;static u32 pw,pc_;static s32 pi;if(pv){}else if(d==ld_&&d>0){same++;}else same=0;if(!pv)ld_=d;
      
#ifdef HOSTPC
 if(enp)same=0;
#endif
#ifdef HOSTPC
      static u8 dr[0x80000];if(getenv("PDBG")&&pv){int q=0;for(;q<0x80000;q++)if(dr[q]!=ram[q]){printf("ram %x: %x->%x ",0x2000000+q,*(u32*)(dr+(q&~3)),*(u32*)(ram+(q&~3)));q|=3;}for(int k=0;k<23;k++)if(((u32*)&ps)[k]!=((u32*)&st)[k])printf("reg%d %x->%x ",k,((u32*)&ps)[k],((u32*)&st)[k]);printf("f%d d%d slw%d\n",frame,d,n_slw-pw);}
#endif
      if(pv==1){pv=0;if(n_slw==pw&&!memcmp(&ps,&st,PERCMP)&&WCNT==pc_+1&&wsame(&WCNT,&WCNT)){pv=2;pi=d;}else same=-40;wlon=0;}
      else if(pv==2){pv=0;same=-40;if(!memcmp(&ps,&st,PERCMP)&&d>0){cyc+=d-pi;s32 k=(next_e-1-cyc)/d;if(k>0){cyc+=k*d;WCNT+=k;RSYNC(&WCNT);n_per++;}}lp=-1;}
      else if(same>=6&&next_e-cyc>120000&&WCNT>=2&&WCNT<0x40000000){pv=1;pc_=WCNT;ps=st;pw=n_slw;wn=0;wlon=1;
#ifdef HOSTPC
 memcpy(dr,ram,0x80000);
#endif
}}
    int i=use_aot&&(!wlon||wlon==3)?bfind(PC):-1;
    if(i>=0){st.budget=next_e-cyc;st.starve=0;n_exit++;ENTER(i);cyc=next_e-st.budget;
      if(st.starve){int a=0,b=nb-1;u32 l=st.pc-8;while(a<b){int m=(a+b+1)>>1;if(btab[bord[m]*3+1]<=l)a=m;else b=m-1;}a=bord[a];if(btab[a*3+1]!=l)fatal("bloco?");PC=btab[a*3];cyc=next_e;}}
    else {u32 p;do{p=PC;PC=p+2;icount++;n_interp++;cyc++;exec(fetch(p),p);}while(PC==p+2&&cyc<next_e&&!(irq12|irq10|dmairq)&&!(wlon&&wlon<3&&(PC==SCHED||PC==BSCHED)));}
    if(wlon&&(wlon==2||cyc>=next_e))wlon=3;} // trecho sem bloco: segue em linha reta ate um desvio ou evento
  LB();cyc-=lim;cybase+=lim;if(t_dma>=0)t_dma-=lim;if(t_spr>=0)t_spr-=lim;if(t_dma<-1)t_dma=0;if(t_spr<-1)t_spr=0;frame++;}
extern void x_ind(void);
static u32 baux[30000*3] BIG;
static void ld(FILE*f,void*p,size_t n);
static u16 bord_[30000] BIG;
#ifdef HOSTPC
static u8 segi[0x8000],segn[0x40000];
void nw_init(void){nwok=1;nwb=calloc(1,0x40000);hasht=(u32*)(nwb+NWB_HASH);tslot=(u16*)(nwb+NWB_TSLOT);}
#else
// Assume os bancos B e C da NWRAM, testa tudo por endereco e liga o cache da regiao (o libnds a deixa fora dele). Sem acesso, usa a RAM principal e o codem.bin.
ARM_CODE NOINLINE void nw_init(void){vu32*m=(vu32*)0x03700000;
  if((REG_SCFG_EXT&BIT(25))&&access("sd:/sf3dsi/sem_nwram.txt",F_OK)){vu32*b=(vu32*)0x04004040;b[1]=0x8c888480;b[2]=0x9c989490;b[3]=0x8c888480;b[4]=0x9c989490;b[6]=0x07c03740;b[7]=0x07403700;
    for(u32 i=0;i<0x20000;i++)m[i]=i*0x9E3779B9u;u32 e=0;for(u32 i=0;i<0x20000;i++)e+=m[i]!=i*0x9E3779B9u;nwok=!e;}
  if(nwok){int im=enterCriticalSection();u32 x;DC_FlushAll();
    __asm__ volatile("mrc p15,0,%0,c2,c0,0\n orr %0,%0,#8\n mcr p15,0,%0,c2,c0,0\n mrc p15,0,%0,c2,c0,1\n orr %0,%0,#8\n mcr p15,0,%0,c2,c0,1\n mrc p15,0,%0,c3,c0,0\n orr %0,%0,#8\n mcr p15,0,%0,c3,c0,0":"=r"(x)::"memory");leaveCriticalSection(im);nwb=(u8*)0x03740000;}
  else{nwb=memalign(32,0x40000);if(!nwb)fatal("sem memoria");}
  hasht=(u32*)(nwb+NWB_HASH);tslot=(u16*)(nwb+NWB_TSLOT);}
extern u8 __itcm_end[];
#endif
// Os trechos passam por codebuf: o leitor do SD pode usar o ARM7, que nao enxerga a ITCM nem estes bancos.
void load_code(void){u32 h[8];FILE*f=fopen(nwok?"sd:/sf3dsi/code.bin":"sd:/sf3dsi/codem.bin","rb");
  #ifdef HOSTPC
  if(!f){use_aot=0;return;}
  #else
  if(!f)fatal(nwok?"falta sf3dsi/code.bin":"falta sf3dsi/codem.bin");
  #endif
  ld(f,h,32);ld(f,sega,16);
  #ifndef HOSTPC
  if(h[0]!=0x4d4f4353||h[3]!=(u32)codebuf||h[4]!=(u32)&st||h[5]!=(u32)ram||h[6]!=(u32)x_ind||sega[0]!=(((u32)__itcm_end+31)&~31u))fatal("code.bin e de outra versao do .nds");
  #endif
  if(h[1]>sizeof codebuf||h[2]>30000||sega[0]+sega[1]>0x01ff8000||sega[3]>0x20000||(sega[3]&&!nwok))fatal("code.bin grande demais");
  ld(f,codebuf,HASHB);memcpy(hasht,codebuf,HASHB);nb=h[2];btab=baux;ld(f,btab,nb*12);bord=bord_;ld(f,bord,(nb+(nb&1))*2);
  #ifdef HOSTPC
  ld(f,segi,sega[1]);ld(f,segn,sega[3]);
  #else
  if(sega[1]){ld(f,codebuf,sega[1]);memcpy((void*)sega[0],codebuf,sega[1]);}
  if(sega[3]){ld(f,codebuf,sega[3]);memcpy((void*)sega[2],codebuf,sega[3]);}
  #endif
  ld(f,codebuf,h[1]);fclose(f);DC_FlushAll();IC_InvalidateAll();use_aot=1;}
u32 ram_hash(void){u32 h=0;u32*p=(u32*)ram;for(int i=0;i<0x20000;i++){if(i>=0x2000&&i<0x3400)continue;h=(h<<5|h>>27)^p[i];}return h;}
static void ld(FILE*f,void*p,size_t n){if(fread(p,1,n,f)!=n)fatal("state.bin curto");}
void hw_init(void){nw_init();st.pmap=pmap;st.hash=hasht;st.delta=(u32)(ram-(u8*)0)-0x02000000;memset(soft,-1,sizeof soft);memset(fkey,-1,sizeof fkey);memset(tslot,-1,0x10000);memset(pslot,-1,sizeof pslot);memset(sstd,-1,sizeof sstd);ssreg[8]=0xffe8ffff;
  FILE*f=fopen("sd:/sf3dsi/bios.bin","rb");if(!f)fatal("falta sd:/sf3dsi/bios.bin");fbios=f;setvbuf(f,0,_IONBF,0);
  fprog=fopen("sd:/sf3dsi/prog.bin","rb");fgfx=fopen("sd:/sf3dsi/gfx.bin","rb");f=fopen("sd:/sf3dsi/state.bin","rb");if(!fprog||!fgfx)fatal("faltam arquivos em sd:/sf3dsi");scsi_init();
  setvbuf(fprog,0,_IONBF,0);setvbuf(fgfx,0,_IONBF,0);
#ifndef HOSTPC
  fatInitLookupCacheFile(fprog,8192);fatInitLookupCacheFile(fgfx,16384);
#endif
  if(!f){ // sem estado salvo: liga a maquina pela BIOS
    memset(ee,0xff,sizeof ee);
    PC=rd32(0);R[15]=rd32(4);SR=0xf0;relist();return;}
  u32 h[64];ld(f,h,256);if(h[0]!=0x33534431)fatal("state.bin invalido");
  memcpy(R,h+1,64);PC=h[17];PR=h[18];SR=h[19];GBR=h[20];VBR=h[21];MACH=h[22];MACL=h[23];cyc=h[24];irq12=h[25];irq10=h[26];dmastat=h[27];t_dma=h[28];t_spr=h[29];frame=h[30];cybase=(u32)frame*419530u;chbank=h[31];flbank=h[32];dmatab=h[33];
  ld(f,ram,0x80000);ld(f,spr,0x80000);ld(f,pal,0x40000);ld(f,chr,0x800000);ld(f,cram,0x400);ld(f,cdec,0x400);ld(f,misc,0x100);ld(f,ee,0x400);ld(f,ssr,0x10000);ld(f,snd,0x400);ld(f,fram,0x400);ld(f,onc,0x200);fclose(f);
  for(int i=0;i<64;i++)M32(i*4)=BS32(M32(i*4));
  for(int b=0;b<128;b++){u32*q=(u32*)(chr+b*65536),x=0;for(int i=0;i<16384&&!x;i++)x=q[i];cused[b]=x!=0;}relist();}
