// Prototipo V0.6: executa o programa CPS-3 do usuario no DSi e desenha a lista de sprites com o motor 3D.
// Telemetria em sd:/sf3dsi/log.csv. O FPS informado e quadros do jogo prontos / VBlanks decorridos (sem frameskip).
#include "hw.h"
#include "panel.h"
#include <unistd.h>
#include "snd.h"
void snd_init(SCmd*);static SCmd scmd_ ALIGN(32);
#define SC ((SCmd*)memUncached(&scmd_))
#include <fat.h>
#include <malloc.h>
#define SLOTS 1536   // 384 KB (bancos A-C) / 256 bytes por tile
#define PSLOTS 160   // 80 KB (bancos E+F) / 512 bytes por bloco de 256 cores
#define MAXQ 2048
static unsigned n_aper; // vaga tomada do quadro anterior por falta de outra
static unsigned n_inpl; // trocas no proprio lugar por falta de vaga
#define VAZIO 0x4000 // tile sem nenhum pixel visivel: nao ocupa VRAM nem gera quadrado
typedef struct{s16 x0,y0,x1,y1;u16 tile;u16 pal;u16 fl;u16 zo;}Quad; // fl: 1 flipx 2 flipy 4 alfa
// modo de teste (SELECT ao abrir): luta com roteiro e capturas; tudo em arquivos com prefixo t_
static int tmode;static const char*pn(const char*n){static char b[64];sprintf(b,"sd:/sf3dsi/%s%s",tmode?"t_":"",n);return b;}
static int aper; // teste: 1 = sem trabalho no tempo livre, 2 = atraso variavel antes da lista, para o VBlank cair no meio do quadro (como no aparelho)
static Quad*q[2];static int nq[2],cur,ready;static u32 drop,uplT,uplP;
static u16 owner[SLOTS],used[SLOTS] DTCM_BSS;static u16 stamp=1;static int hand;
static u16 powner[PSLOTS],pused[PSLOTS] DTCM_BSS;static int pph;
static u16 upq[SLOTS];static u8 uqd[SLOTS];static int nup;static volatile int upn; // uqd: 1 na fila, 2 ja enviado por adiantamento, 3 vaga em uso na tela (nao adiantar)
static u16 upp[PSLOTS];static int nupp;
static int sdok;void fatal(const char*m){consoleDemoInit();printf("\x1b[2J ERRO\n %s\n",m);FILE*f=sdok?fopen("sd:/sf3dsi/erro.txt","w"):0;if(f){fprintf(f,"%s pc=%08lx quadro=%d\n",m,PC,frame);fclose(f);}while(1)swiWaitForVBlank();}
static int tst;
// Bloco novo: ja esta no cache (acabou de ser examinado), entao a copia para a NWRAM sai barata; o VBlank depois so faz DMA de la para a VRAM.
static bool stok;static u32 n_nwd; // copia por DMA a partir da NWRAM: conferida ao abrir e por amostras durante o jogo; um unico erro volta para a copia pela CPU
static u8 nsb,stv[SLOTS]; // metade em uso; stv: posicao da fila tem copia preparada
#define STP(i) (NWST+(nsb*NWST_N+(i))*256)
#define ISST(p) ((u32)(p)>=(u32)NWST&&(u32)(p)<(u32)NWST+2*NWST_N*256)
static void vcp(const void*src,void*dst,u32 n);
#define OLD(u) ((u16)(stamp-(u))>=2)
static NOINLINE ARM_CODE int tslow(u32 t){int v=tslot[t];chr_need(t<<8,(t+1)<<8);claim(t>>8);
  const u32*g=(const u32*)(chr+t*256);u32 x=0;for(int i=0;i<64&&!x;i+=4)x=g[i]|g[i+1]|g[i+2]|g[i+3];
  int s=v==0xffff||(v&VAZIO)?-1:v&0x7fff;
  if(!x){if(s>=0)owner[s]=0xffff;return tslot[t]=VAZIO;}
  // conteudo novo num bloco que a lista ainda na tela usa: vai para outra vaga, senao o desenho antigo apareceria um quadro com o grafico novo
  int ok_=1,ren=s>=0&&used[s]!=stamp&&!OLD(used[s]);
  if(s<0||ren){int ok=1;{static u32 z=1;z=z*1664525+1013904223;hand=(z>>16)*SLOTS>>16;} // sorteio: com animacao de cenario maior que a VRAM, a troca em rodizio descartava sempre o que ia voltar
    for(int k=0;;k++){hand=hand+1==SLOTS?0:hand+1;if(k<SLOTS?OLD(used[hand]):used[hand]!=stamp&&!ren){if(k>=SLOTS){ok_=0;n_aper++;}break;}if(k==(ren?SLOTS-1:2*SLOTS-1)){if(!ren){drop++;return VAZIO;}ok=ok_=0;n_inpl++;break;}}
    if(ok){if(ren)owner[s]=0xffff;s=hand;if(owner[s]!=0xffff)tslot[owner[s]]=0xffff;owner[s]=t;}}
  tslot[t]=s;used[s]=stamp;if(!uqd[s]){uqd[s]=1;upq[nup]=s;stv[nup]=stok&&!tst&&nup<NWST_N;if(stv[nup])vcp(g,STP(nup),256);__asm__ volatile("":::"memory");nup++;}else{uqd[s]=1;for(int i=0;i<nup;i++)if(upq[i]==s)stv[i]=0;}if(!ok_)uqd[s]=3;return s;}
static NOINLINE ARM_CODE int pslow(u32 g){int v=pslot[g],s=v==0xffff?-1:v&0x7fff;
  int ren=s>=0&&pused[s]!=stamp&&!OLD(pused[s]);
  if(s<0||ren){int ok=1;for(int k=0;;k++){pph=pph+1==PSLOTS?0:pph+1;if(OLD(pused[pph]))break;if(k==PSLOTS-1){if(!ren){drop++;return 0;}ok=0;n_inpl++;break;}}
    if(ok){if(ren)powner[s]=0xffff;s=pph;if(powner[s]!=0xffff)pslot[powner[s]]=0xffff;powner[s]=g;}}
  pslot[g]=s;pused[s]=stamp;for(int k=nupp;k--;)if(upp[k]==s)return s;if(nupp<PSLOTS)upp[nupp++]=s;return s;}
static inline int needtile(u32 t){u32 s=tslot[t];if(__builtin_expect(s&0x8000,0))s=tslow(t);if(!(s&VAZIO))used[s]=stamp;return s;}
static inline int needpal(u32 g){u32 s=pslot[g];if(__builtin_expect(s&0x8000,0))s=pslow(g);pused[s]=stamp;return s;}
#define S(o) (*(u32*)(spr+((o)&0x7fffc)))
#define M(o) (misl[(o)>>2]) // registradores no instante do disparo
#define PUTQ(k,x0,y0,x1,y1,t,p,f,z) do{u32*w_=(u32*)(k);w_[0]=((x0)&0xffff)|(u32)(y0)<<16;w_[1]=((x1)&0xffff)|(u32)(y1)<<16;w_[2]=(t)|(u32)(p)<<16;w_[3]=(f)|(u32)(z)<<16;}while(0)
static Quad*Q,*Qe;static int zo;
// uma camada de tilemap: percorre a linha do mapa em sequencia, sem o caminho geral dos sprites
static ITCM_CODE ARM_CODE __attribute__((noinline)) void tmrow(const u32*row,int col,int x,int y,int ub,int gb,int up,int gp){Quad*k=Q;int z=zo;u32 lp=~0u;int ps=0;
  for(;x<384;x+=16,col=(col+1)&63){u32 e=row[col];int s=needtile(e>>17);if(s&VAZIO)continue;if(k>=Qe){drop++;break;}
    u32 pb=(up?gp:e&0x1ff)<<((ub?gb:(e>>9)&1)?3:5); // em unidades de 8 cores
    if(pb!=lp){lp=pb;ps=needpal((pb>>5)&0x1ff)*32+(pb&31);}
    PUTQ(k,x,y,x+16,y+16,s,ps,((e>>12)&1)|((e>>10)&2),z);k++;}
  Q=k;}
// chamada no gatilho de DMA da lista de sprites (mesmo instante em que o CPS-3 copia a lista)
ITCM_CODE ARM_CODE void build_list(void){if(aper&2){static u32 z=1;z=z*1103515245+12345;u32 w=ticks(),n=BUS_CLOCK/1000*(7+(z>>28)/3);while(ticks()-w<n);}u32 t0=ticks(),x0=tk_dma+tk_sd;stamp++;Q=q[cur];Qe=Q+MAXQ;zo=0;
  for(int i=0;i<0x2000;i+=16){u32 a=S(i),b=S(i+4),c=S(i+8);if(a>>31)break;int n=(a>>16)&0x1ff;u32 base=(a&0x7ff0)<<4,gs=M(((a>>28)&7)*4);
    int gx=(gs>>16)&0x3ff,gy=gs&0x3ff,px=(b>>16)&0x3ff,py=b&0x3ff,ub=(c>>30)&1,up=(c>>29)&1,gfx=(c>>28)&1,gfy=(c>>27)&1,ga=(c>>26)&1,gb=(c>>25)&1,gp=(c>>16)&0x1ff;
    for(int k=0;k<n;k++){u32 o=base+k*16,w0=S(o),w1=S(o+4),w2=S(o+8);static const u8 tc[4]={8,1,2,4};int ny=tc[(w2>>2)&3],nx=tc[w2&3];if(!((w2>>2)&3))continue;zo++;
      int ox=(w1>>16)&0x3ff,oy=w1&0x3ff,dh=((w2>>24)&0x7f)+1,dw=((w2>>16)&0x7f)+1;
      if(!(w2&3)){int tm=(w2>>4)&3;u32 r0=M(0x20+tm*16),r1=M(0x24+tm*16),r2=M(0x28+tm*16);if(!(r1&0x8000))continue;u32 lb=((r2>>24)&0x7f)*0x1000,mb=((r2>>16)&0x7f)*0x1000;
        int y=(0x3ff-17-(py+oy+gy))&0x3ff;if(y>=0x200)y-=0x400;int ye=y+dh;if(y<0)y=0;if(ye>224)ye=224;
        while(y<ye){int sy=(r0+y+16)&0x3ff,sx=r0>>16,h=16-(sy&15);if(r1&0x4000)sx+=S(lb+((sy+12)&0x3ff)*4)>>16; // rolagem por linha: amostrada por faixa de 16 linhas
          int ty=y-(sy&15);(void)h;
          tmrow((const u32*)(spr+((mb+(sy>>4)*256)&0x7ff00)),(sx&0x3ff)>>4,-(sx&15),ty,ub,gb,up,gp);
          y+=h;}
        continue;}
      int fx=((w0>>12)&1)^gfx,fy=((w0>>11)&1)^gfy,al=((w0>>10)&1)|ga,bp=ub?gb:(w0>>9)&1,pl=(up?gp:w0&0x1ff)*(bp?64:256);u32 t=w0>>17;
      int x=(px+ox+gx)&0x3ff,y=(0x3ff-17-(py+oy+gy))&0x3ff;if(x>=0x200)x-=0x400;if(y>=0x200)y-=0x400;x-=dw>>1;y-=dh>>1;if(x>=384||y>=224||x+dw<=0||y+dh<=0)continue;
      int sxh=nx==4?2:nx==2?1:0,syh=ny==4?2:ny==2?1:0;if(nx==8)sxh=3;if(ny==8)syh=3;
      int ps=needpal((pl>>8)&0x1ff)*32+((pl&0xff)>>3),fl=fx|fy<<1|al<<2;
      for(int xx=0;xx<nx;xx++){int cx=fx?nx-1-xx:xx,x0=x+((cx*dw)>>sxh),x1=x+(((cx+1)*dw)>>sxh);if(x0>=384||x1<=0){t+=ny;continue;}
        for(int yy=0;yy<ny;yy++,t++){int cy=fy?ny-1-yy:yy,y0=y+((cy*dh)>>syh),y1=y+(((cy+1)*dh)>>syh);if(y0>=224||y1<=0)continue;
          int s=needtile(t&0x7fff);if(s&VAZIO)continue;if(Q>=Qe){drop++;continue;}
          PUTQ(Q,x0,y0,x1,y1,s,ps,fl,zo);Q++;}}}}
  nq[cur]=Q-q[cur];ready=1;tk_build+=ticks()-t0-(tk_dma+tk_sd-x0);}
// Copia para a VRAM feita pela CPU (n multiplo de 32 bytes). Le o conteudo pelo cache, entao nao depende de devolver o cache a RAM nem da DMA, que o emulador nao reproduz.
static ITCM_CODE ARM_CODE NOINLINE void vcp(const void*src,void*dst,u32 n){
  __asm__ volatile("1: ldmia %0!,{r3-r10}\n stmia %1!,{r3-r10}\n subs %2,%2,#32\n bgt 1b":"+r"(src),"+r"(dst),"+r"(n)::"r3","r4","r5","r6","r7","r8","r9","r10","cc","memory");}
// conferencia no aparelho: depois de copiar, le de volta da VRAM alguns blocos por quadro
static u32 n_dma,n_cpu,n_vc,n_vbad,n_tarde,mx_lin,mx_fila;static ITCM_CODE ARM_CODE NOINLINE void vck(const void*src,const void*dst){const u32*a=src,*b=dst;n_vc++;for(int i=0;i<64;i++)if(a[i]!=b[i]){n_vbad++;if(ISST(src)){stok=0;vcp(src,(void*)dst,256);}break;}if(ISST(src))DC_InvalidateRange((void*)src,256);}
static ITCM_CODE ARM_CODE NOINLINE void cpy(const u8*p,int s){if(ISST(p))dmaCopyWords(3,p,(u8*)VRAM_A+s*256,256);else vcp(p,(u8*)VRAM_A+s*256,256);}
static void upload(void){ upn=1<<30;if(nup){vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);
    for(int i=0;i<nup;i++){int s=upq[i],z=uqd[s];uqd[s]=0;if(owner[s]==0xffff||(z==2&&!(tslot[owner[s]]&0x8000)))continue;const u8*src=stv[i]&&!(tslot[owner[s]]&0x8000)?STP(i):chr+owner[s]*256;cpy(src,s);if(i<4)vck(src,(u8*)VRAM_A+s*256);}
    vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);uplT+=nup;nup=0;}upn=0;
  if(nupp){vramSetBankE(VRAM_E_LCD);vramSetBankF(VRAM_F_LCD);
    for(int i=0;i<nupp;i++){int s=upp[i];if(powner[s]==0xffff)continue;u16*src=pal+powner[s]*256;vcp(src,(u8*)VRAM_E+s*512,512);}
    vramSetBankE(VRAM_E_TEX_PALETTE);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT4);uplP+=nupp;nupp=0;}}
// Camada de texto e barras de vida: fundo afim do DS (384x224 -> 256x192). 512 blocos de 16 cores viram 1024 blocos de 256 (metade com +16) para alcancar as 32 paletas.
#define SSMAP ((vu16*)0x06000000)
#define SSTIL ((vu32*)0x06004000)
static void ss_init(void){vramSetBankD(VRAM_D_MAIN_BG_0x06000000);vramSetBankG(VRAM_G_BG_EXT_PALETTE_SLOT23);
  bgInit(3,BgType_ExRotation,BgSize_ER_512x512,0,1);bgExtPaletteEnable();REG_BG0CNT=(REG_BG0CNT&~3)|1;REG_BG3CNT&=~3;REG_BG3PA=384;REG_BG3PB=0;REG_BG3PC=0;REG_BG3PD=299;
  for(int i=0;i<4096;i++)SSMAP[i]=0x20;}
// Fila de escritas da camada de texto para o proximo VBlank (quadro que terminou depois do VBlank)
#define TQN 6144
static u32 tqb[TQN];static u16 tqd[512],tqo[512];static u8 tql[512];static int tqn,tqw,tqon,tqpal;static u16 tqp[512];static u32 tqy;
static vu32*tqa(vu32*d,int w){if(!tqon||tqn==512||tqw+w>TQN)return d;tqd[tqn]=((u32)d-0x06000000)>>2;tqo[tqn]=tqw;tql[tqn++]=w;tqw+=w;return tqb+tqw-w;}
static ARM_CODE void ss_upload(void){static u32 need[2][16]; // blocos visiveis no mapa com paleta 0-15 e 16-31
  static u32 up2[2][16];static bool stale; // copia na VRAM esta em dia
  if(ssmd){u64 m=ssmd;ssmd=0;for(int y=0;y<64;y++)if(m>>y&1){const u8*e=ssr+y*256;u16*mr=(u16*)tqa((vu32*)(SSMAP+y*64),32);for(int x=0;x<64;x++,e+=4){u32 b=e[3];((vu16*)mr)[x]=e[1]|(b&1)<<8|(b&2)<<8|(b&0x80)<<3|(b&0x40)<<5|((b>>2)&15)<<12;u32 t=e[1]|(b&1)<<8;need[(b>>1)&1][t>>5]|=1u<<(t&31);}}stale=1;}
  if(stale){int c=0;for(int w=0;w<16;w++)c+=__builtin_popcount(sstd[w]);if(c>48){stale=0;memset(need,0,sizeof need);const u32*e=(const u32*)ssr;for(int i=0;i<4096;i++){u32 w=e[i],t=((w>>8)&255)|((w>>24)&1)<<8;need[(w>>25)&1][t>>5]|=1u<<(t&31);}}} // muitos blocos mudando: refaz a lista exata
  for(int w=0;w<16;w++){u32 c=sstd[w];if(c){up2[0][w]&=~c;up2[1][w]&=~c;sstd[w]=0;}
    for(int h=0;h<2;h++){u32 m=need[h][w]&~up2[h][w];if(!m)continue;up2[h][w]|=m;for(int i=0;i<32;i++)if(m>>i&1){int t=w*32+i;const u32*g=(const u32*)(ssr+0x8000+t*64);vu32*d=tqa(SSTIL+(t+h*512)*16,16);
      for(int k=0;k<16;k+=4){u32 q[4];for(int z=0;z<4;z++){u32 a=g[k+z]>>8,v=(a&15)|(a&0xf0)<<4|(a&0xf0000)|(a&0xf00000)<<4;if(h){u32 o=v|v>>1;o|=o>>2;v|=(o&0x01010101)<<4;}q[z]=v;}
        d[k]=q[0];d[k+1]=q[1];d[k+2]=q[2];d[k+3]=q[3];}}}}
  if(sspd&&tqon){sspd=0;tqpal=1;memcpy(tqp,pal+0x1fe00,1024);}
  if(sspd){sspd=0;vramSetBankG(VRAM_G_LCD);const u16*c=pal+0x1fe00;for(int p=0;p<32;p++){vu16*d=(vu16*)VRAM_G+0x1000+(p>>1)*256+(p&1)*16;for(int i=0;i<16;i++)d[i]=*c++;}vramSetBankG(VRAM_G_BG_EXT_PALETTE_SLOT23);}
  tqy=((0xffe8-(ssreg[8]>>16))&0x1ff)*256;if(!tqon){REG_BG3X=0;REG_BG3Y=tqy;}} // a rolagem vertical escolhe a pagina do mapa
// Envio da lista ao 3D. No DSi real cada quadrado leva ~36 ciclos no geometrizador depois do ultimo vertice, e nesse tempo TEXIMAGE/PLTT do proximo ja valem:
// o anterior sai com a textura do seguinte (o melonDS nao reproduz). So BEGIN_VTXS espera o quadrado anterior fechar, entao a ordem e BEGIN, textura, vertices.
// Modos, do mais rapido ao mais seguro; o aparelho escolhe em cal3d() o primeiro sem erro. 0 e 1 sao as ordens antigas (V0.6.1 e V0.6.3), so para comparar.
#define NMODO 6
static int modo=2;
#define SUBM(onde,nome,BEG,PAD,TARDE,ESP) onde ARM_CODE NOINLINE static void nome(const Quad*k,int n){GFX_COLOR=0x7fff;GFX_BEGIN=GL_QUADS;u32 lt=~0u,lp=~0u,la=~0u;\
  for(;n--;k++){u32 al=k->fl&4?1:0;if(ESP)while(GFX_STATUS&(1u<<27));if(al!=la){la=al;GFX_POLY_FORMAT=POLY_CULL_NONE|(al?POLY_ALPHA(16):POLY_ALPHA(31))|POLY_ID(al?(k->zo&31)+1:0);if(!BEG)GFX_BEGIN=GL_QUADS;}\
    u32 tf=(1<<29)|(4<<26)|(1<<20)|(1<<23)|((u32)k->tile*32);if(BEG)GFX_BEGIN=GL_QUADS;for(int i=0;i<PAD;i++)GFX_COLOR=0x7fff;\
    if(!TARDE){if(tf!=lt){GFX_TEX_FORMAT=tf;lt=tf;}if(k->pal!=lp){lp=k->pal;GFX_PAL_FORMAT=lp;}}\
    u32 u0=k->fl&1?16<<4:0,u1=k->fl&1?0:16<<4,v0=k->fl&2?16<<4:0,v1=k->fl&2?0:16<<4;\
    u32 x0=(k->x0*32)&0xffff,x1=(k->x1*32)&0xffff,y0=((224-k->y0)*32)&0xffff,y1=((224-k->y1)*32)&0xffff,z=(-4000+k->zo*8)&0xffff;\
    GFX_TEX_COORD=u0|v0<<16;GFX_VERTEX16=x0|y0<<16;GFX_VERTEX16=z;GFX_TEX_COORD=u0|v1<<16;GFX_VERTEX_XY=x0|y1<<16;GFX_TEX_COORD=u1|v1<<16;GFX_VERTEX_XY=x1|y1<<16;\
    if(TARDE){if(tf!=lt){GFX_TEX_FORMAT=tf;lt=tf;}if(k->pal!=lp){lp=k->pal;GFX_PAL_FORMAT=lp;}}\
    GFX_TEX_COORD=u1|v0<<16;GFX_VERTEX_XY=x1|y0<<16;}}
SUBM(,sub0,0,0,0,0)
SUBM(,sub1,0,0,1,0)
SUBM(ITCM_CODE,sub2,1,0,0,0)
SUBM(,sub3,1,8,0,0)
SUBM(,sub4,1,24,0,0)
SUBM(,sub5,1,24,0,1)
static void(*const subs[NMODO])(const Quad*,int)={sub0,sub1,sub2,sub3,sub4,sub5};
#define submit(k,n) subs[modo](k,n)
// desenha a lista no modo m e captura a camada 3D no banco D
static void cap3(const Quad*k,int n,int m,u32*us){while(GFX_STATUS&(1u<<27));while(REG_VCOUNT!=20);u32 t=ticks();subs[m](k,n);if(us)*us=ticks()-t;GFX_FLUSH=GL_TRANS_MANUALSORT;while(GFX_STATUS&(1u<<27)&&REG_VCOUNT!=190);
  swiWaitForVBlank();swiWaitForVBlank();REG_DISPCAPCNT=DCAP_ENABLE|DCAP_BANK(3)|DCAP_SIZE(3)|DCAP_SRC_A(DCAP_SRC_A_3DONLY);do swiWaitForVBlank();while(REG_DISPCAPCNT&DCAP_ENABLE);}
// pontos diferentes entre o modo m e o envio lento de referencia (ref ja capturada)
static u32 dif3(const Quad*k,int n,int m,const u16*ref,u32*us){cap3(k,n,m,us);u32 e=0;for(int i=0;i<256*192;i++)e+=((vu16*)VRAM_D)[i]!=ref[i];return e;}
// teste de som: grava em mono (esquerdo) a saida do mixer do proprio DS, capturada pelo ARM7 num anel de 1 s
#define CAPLEN 65536
static u8*capb;static FILE*fcap;static u32 capt;static int caph;static bool capon;
static void cap_start(void){capb=memalign(32,CAPLEN*2);if(!capb)fatal("sem memoria p/ captura");memset(capb,0,CAPLEN*2);DC_FlushRange(capb,CAPLEN*2);fcap=fopen("sd:/sf3dsi/som.bin","wb");SC->caplen=CAPLEN;SC->capbuf=(u32)capb;}
static void cap_poll(void){if(!fcap)return;if(!capon){if(SC->ack){capon=true;capt=ticks();caph=0;}return;}
  u32 pos=(u32)((u64)(u32)(ticks()-capt)*65536/BUS_CLOCK);int h=(pos/(CAPLEN/2))&1;if(h!=caph){DC_InvalidateRange(capb+caph*(CAPLEN/2),CAPLEN/2);fwrite(capb+caph*(CAPLEN/2),1,CAPLEN/2,fcap);caph=h;}}
// ---- Quadro atrasado: a lista enviada so entra em cena no VBlank seguinte. Se o quadro termina depois do VBlank, a lista vai na hora e as texturas,
// paletas e texto ficam marcados para esse mesmo VBlank, copiados pela interrupcao antes de o 3D comecar a desenhar. Mesmo instante de exibicao de um quadro pontual.
static u32 n_bad,n_stg;static u32 sgh[SLOTS];static u32 tsum(const u8*p){u32 h=0;for(int i=0;i<64;i++)h=(h<<5|h>>27)^((const u32*)p)[i];return h;} // teste: todo quadro atrasa e cada bloco marcado e conferido na hora da copia
static struct{const u8*src;u16 s,t;}sg[SLOTS];static int nsg,nsp;static u8 sps[PSLOTS];static u16 spb[PSLOTS][256] ALIGN(32);
#define NCOW 96
static u8 cowm[NCOW][256] ALIGN(32);static int ncow;static volatile u32 shown;volatile u32 vbl;u32 n_cow,n_late,tk_irq,duet;static bool dueup;
void cow(u32 t){if(ncow==NCOW){while(pend);return;}for(int i=0;i<nsg;i++)if(sg[i].t==t){memcpy(cowm[ncow],sg[i].src,256);__asm__ volatile("":::"memory");sg[i].src=cowm[ncow++];break;}cowb[t>>5]&=~(1u<<(t&31));n_cow++;}
static int vbd=200,nst; // blocos por VBlank por DMA; nst = quantos da fila estao preparados
static ITCM_CODE ARM_CODE NOINLINE void cp1(int i){const u8*p=sg[i].src;cpy(p,sg[i].s);if(!ISST(p)){u32 t=sg[i].t;cowb[t>>5]&=~(1u<<(t&31));}}
static void stage(void){upn=1<<30;nsg=nsp=ncow=nst=0;for(int i=0;i<nup;i++){int s=upq[i],z=uqd[s];uqd[s]=0;u32 t=owner[s];if(t==0xffff||(z==2&&!(tslot[t]&0x8000)))continue;sg[nsg].s=s;sg[nsg].t=t;
    if(stv[i]&&!(tslot[t]&0x8000)){sg[nsg++].src=STP(i);nst++;continue;}
    sg[nsg].src=chr+t*256;if(tst){sgh[nsg]=tsum(sg[nsg].src);n_stg++;}nsg++;cowb[t>>5]|=1u<<(t&31);}nsb^=1;uplT+=nup;nup=0;__asm__ volatile("":::"memory");upn=0;
  for(int i=0;i<nupp;i++){int s=upp[i];if(powner[s]==0xffff)continue;memcpy(spb[nsp],pal+powner[s]*256,512);sps[nsp++]=s;}uplP+=nupp;nupp=0;
  tqn=tqw=tqpal=0;tqon=1;ss_upload();tqon=0;dueup=true;}
static int vbt=100; // blocos por VBlank, medido no proprio aparelho
static ITCM_CODE ARM_CODE NOINLINE void due(void){u32 t0=ticks();dueup=false;
  u32 l0=REG_VCOUNT;if(nsg){vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);
    for(int i=0;i<nsg;i++){const u8*p=sg[i].src;if(tst&&tsum(p)!=sgh[i])n_bad++;cp1(i);if(i<4)vck(p,(u8*)VRAM_A+sg[i].s*256);}
    vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);}
  if(nsg>=40&&!tst){int l=REG_VCOUNT-l0;if(l>0&&l0>=192){l=nsg*18/(l+1);if(nst*2>nsg){l=l<60?60:l>400?400:l;vbd=(vbd*3+l)/4;}else{l=l<50?50:l>300?300:l;vbt=(vbt*3+l)/4;}}}
  if(nsp){vramSetBankE(VRAM_E_LCD);vramSetBankF(VRAM_F_LCD);for(int i=0;i<nsp;i++)vcp(spb[i],(u8*)VRAM_E+sps[i]*512,512);vramSetBankE(VRAM_E_TEX_PALETTE);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT4);}
  for(int i=0;i<tqn;i++){vu32*d=(vu32*)(0x06000000+tqd[i]*4);const u32*q=tqb+tqo[i];for(int k=tql[i];k--;)*d++=*q++;}
  if(tqpal){vramSetBankG(VRAM_G_LCD);const u16*c=tqp;for(int p=0;p<32;p++){vu16*d=(vu16*)VRAM_G+0x1000+(p>>1)*256+(p&1)*16;for(int i=0;i<16;i++)d[i]=*c++;}vramSetBankG(VRAM_G_BG_EXT_PALETTE_SLOT23);}
  REG_BG3X=0;REG_BG3Y=tqy;{u32 l=REG_VCOUNT;if(l<192)l+=263;if(l>mx_lin)mx_lin=l;if(l>213)n_tarde++;}t0=ticks()-t0;tk_irq+=t0;duet+=t0;}
// Troca de cena: mais blocos do que cabem num VBlank. Copia os primeiros em VBlanks anteriores, com a imagem antiga na tela (as vagas novas nao estao em uso),
// em vez de deixar a copia invadir o desenho (a tela saia sem texturas).
static u32 n_adi;
// adiantamento: no VBlank que cai no meio da montagem do quadro, envia blocos ja prontos dele (as vagas nao aparecem na lista em cena)
static ITCM_CODE ARM_CODE NOINLINE void pre(int max){if(upn>=nup||max<8)return;vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);
  for(;upn<nup&&max>0;upn++){u32 l=REG_VCOUNT;if(l<192||l>206)break;int s=upq[upn];u32 t=owner[s];if(t==0xffff||uqd[s]!=1||tslot[t]!=s)continue;cpy(stv[upn]?STP(upn):chr+t*256,s);uqd[s]=2;max--;n_adi++;}
  vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);}
static u32 n_div;static void presend(void){while(nsg>(nst*2>nsg?vbd:vbt)){u32 v0=vbl;while(vbl==v0);n_div++;vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);
    for(int i=0,m=nst*2>nsg?vbd:vbt;i<m&&nsg;i++){nsg--;if(ISST(sg[nsg].src))nst--;cp1(nsg);}
    vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);u32 l=REG_VCOUNT;if(l<192)l+=263;if(l>mx_lin)mx_lin=l;if(l>213)n_tarde++;}}
static void onvb(void){vbl++;int n=0;if(pend){if(dueup){n=nsg;due();}shown=vbl;pend=0;}pre(n<300?400:0);}
static void grab(const char*pre,u16*v){char n[40];sprintf(n,"%s%05d.bin",pre,frame);FILE*f=fopen(pn(n),"wb");if(f){fwrite(v,1,256*192*2,f);fclose(f);}}
// captura de teste em duas partes reais do video: camada 3D (banco D) e camada de texto sobre fundo magenta (banco A); as duas sao juntadas no PC
static u32 calE[NMODO],calT[NMODO],varE[NMODO];static u32 calS;static int ncal;static u16*ref3; // calS: prova do conferidor (um bloco trocado de proposito tem de aparecer)
static bool ref3ok(void){if(!ref3)ref3=memalign(32,256*192*2);return ref3!=0;}
// Calibracao ao abrir: listas parecidas com as do jogo (3 camadas de blocos, com fileiras cortadas pela borda, e figuras por cima) e texturas todas diferentes.
// cal.bin (opcional, gerado dos dados do proprio usuario) traz listas reais em que o aparelho errava.
#define CU(m) ((u32)((u64)calT[m]*1000000/BUS_CLOCK))
static void cal3d(void){{int ver=0,m=0;FILE*g=tmode?0:fopen("sd:/sf3dsi/modo3d.txt","r");if(g){fscanf(g,"%d %d",&ver,&m);fclose(g);if(ver==64&&m>=2&&m<NMODO){modo=m;return;}}} // ja calibrado neste cartao
  if(!ref3ok()){modo=4;return;}cpuStartTiming(0);u32 dc=REG_DISPCNT;REG_DISPCNT=dc&~DISPLAY_BG3_ACTIVE;vramSetBankD(VRAM_D_LCD);
  vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);for(int t=0;t<SLOTS;t++)for(int i=0;i<128;i++){u32 a=1+(t*7+i*2)%255,b=1+(t*7+i*2+1+(t>>8)*3)%255;((vu16*)VRAM_A)[t*128+i]=a|b<<8;}
  vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);
  vramSetBankE(VRAM_E_LCD);vramSetBankF(VRAM_F_LCD);for(int i=0;i<PSLOTS*256;i++)((vu16*)VRAM_E)[i]=(i*2654435761u)>>17;vramSetBankE(VRAM_E_TEX_PALETTE);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT4);
  FILE*f=fopen("sd:/sf3dsi/cal.bin","rb");
  for(int c=0;c<8;c++){Quad*k=q[0];int n=0;
    if(c<4){static const s8 ox[4]={7,3,15,0},oy[4]={12,0,5,9};u32 z=c*77+1;
      for(int l=0;l<3;l++)for(int y=-oy[(c+l)&3];y<224;y+=16)for(int x=-ox[(c+l*2)&3];x<384;x+=16){z=z*1664525+1013904223;if(l&&(z>>28)<9)continue;k[n]=(Quad){x,y,x+16,y+16,n%SLOTS,((z>>20)%PSLOTS)*32,(z>>18)&3,l*9+1};n++;}
      for(int g=0;g<4;g++)for(int i=0;i<40;i++){z=z*1664525+1013904223;int x=60+g*70+(i/8)*14-(g==3?240:0),y=30+(i&7)*17;k[n]=(Quad){x,y,x+14,y+17,n%SLOTS,(g+3)*32,(z>>18)&7,40+g*3+(i&3)};n++;}}
    else{u32 h;if(!f||fread(&h,4,1,f)!=1||h>MAXQ||fread(ref3,sizeof(Quad),h,f)!=h)break;memcpy(k,ref3,h*sizeof(Quad));n=h;}
    ncal++;cap3(k,n,5,0);DC_FlushRange(ref3,256*192*2);dmaCopyWords(3,VRAM_D,ref3,256*192*2);DC_InvalidateRange(ref3,256*192*2);
    for(int m=0;m<NMODO;m++)for(int v=0;v<1+(m>1);v++){u32 us;calE[m]+=dif3(k,n,m,ref3,&us);calT[m]=us;}
    k[n-1].tile^=1;calS+=dif3(k,n,5,ref3,0);k[n-1].tile^=1;}
  if(f)fclose(f);
  // se as ordens antigas nao erram aqui, a cena nao reproduz o defeito (ou e emulador): usa BEGIN com folga
  if(!calS)modo=4;else if(calE[0]+calE[1]==0)modo=3;else{modo=5;for(int m=calE[1]?2:3;m<5;m++)if(!calE[m]){modo=m;break;}}
  f=fopen("sd:/sf3dsi/modo3d.txt","w");if(f){fprintf(f,"64 %d\nerros %lu %lu %lu %lu %lu %lu\nprova %lu cenas %d\ntempo_us %lu %lu %lu %lu %lu %lu\n",modo,calE[0],calE[1],calE[2],calE[3],calE[4],calE[5],calS,ncal,CU(0),CU(1),CU(2),CU(3),CU(4),CU(5));fclose(f);}
  vramSetBankD(VRAM_D_MAIN_BG_0x06000000);REG_DISPCNT=dc;}
static int dump;static void gd(const char*pre,const void*v,int n){char m[40];sprintf(m,"%s%05d.bin",pre,frame);FILE*f=fopen(pn(m),"wb");if(f){fwrite(v,1,n,f);fclose(f);}}
static void shot(void){while(pend);if(dump){{static Quad dq[MAXQ] BIG;memcpy(dq,q[cur^1],sizeof dq);gd("dq",dq,nq[cur^1]*sizeof(Quad));}vramSetBankA(VRAM_A_LCD);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_LCD);gd("dv",VRAM_A,SLOTS*256);vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);vramSetBankE(VRAM_E_LCD);vramSetBankF(VRAM_F_LCD);gd("dp",VRAM_E,PSLOTS*512);vramSetBankE(VRAM_E_TEX_PALETTE);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT4);swiWaitForVBlank();swiWaitForVBlank();}u32 dc=REG_DISPCNT; // espera a lista nova entrar: a troca so ocorre no VBlank seguinte ao envio

  REG_DISPCNT=dc&~DISPLAY_BG3_ACTIVE;vramSetBankD(VRAM_D_LCD);REG_DISPCAPCNT=DCAP_ENABLE|DCAP_BANK(3)|DCAP_SIZE(3)|DCAP_SRC_A(DCAP_SRC_A_3DONLY);do swiWaitForVBlank();while(REG_DISPCAPCNT&DCAP_ENABLE);grab("cap",VRAM_D);
  if(tmode&&ref3ok()){cap3(q[cur^1],nq[cur^1],5,0);DC_FlushRange(ref3,256*192*2);dmaCopyWords(3,VRAM_D,ref3,256*192*2);DC_InvalidateRange(ref3,256*192*2);for(int m=0;m<NMODO;m++)varE[m]+=dif3(q[cur^1],nq[cur^1],m,ref3,0);}
  vramSetBankD(VRAM_D_MAIN_BG_0x06000000);for(int i=0;i<4096;i++)SSMAP[i]=0x20;ssmd=~0ull;memset(sstd,-1,sizeof sstd);ss_upload();
  u16 bk=BG_PALETTE[0];BG_PALETTE[0]=0x7c1f;REG_DISPCNT=dc&~DISPLAY_BG0_ACTIVE;vramSetBankA(VRAM_A_LCD);swiWaitForVBlank();REG_DISPCAPCNT=DCAP_ENABLE|DCAP_BANK(0)|DCAP_SIZE(3)|DCAP_SRC_A(DCAP_SRC_A_COMPOSITED);do swiWaitForVBlank();while(REG_DISPCAPCNT&DCAP_ENABLE);grab("ss",VRAM_A);
  for(int s=0;s<512;s++)if(owner[s]!=0xffff){u8*c=chr+owner[s]*256;DC_FlushRange(c,256);dmaCopyWords(3,c,(u8*)VRAM_A+s*256,256);}
  vramSetBankA(VRAM_A_TEXTURE_SLOT0);BG_PALETTE[0]=bk;REG_DISPCNT=dc;}
// medidas de memoria do proprio aparelho (modo de teste): ciclos de CPU por falta de cache e por escrita
static ARM_CODE NOINLINE u32 rdst(const u32*p,int n){u32 t=ticks(),x=0;for(int i=0;i<n;i++)x+=*(vu32*)(p+i*8);(void)x;return ticks()-t;}
static ARM_CODE NOINLINE u32 wrst(u32*p,int n){u32 t=ticks();for(int i=0;i<n;i++)*(vu32*)(p+i*8)=i;return ticks()-t;}
static ARM_CODE NOINLINE u32 wrsq(u32*p,int n){u32 t=ticks();for(int i=0;i<n;i++)*(vu32*)(p+i)=i;return ticks()-t;}
static void memb(void){cpuStartTiming(0);u32*a=(u32*)spr,*b=(u32*)(nwb+NWB_LIST);int n=2048;FILE*f=fopen("sd:/sf3dsi/t_mem.txt","w");if(!f)return;
  for(int k=0;k<3;k++){u32 r[8];DC_FlushAll();r[0]=rdst(a,n);DC_FlushAll();r[1]=rdst(b,n);DC_FlushAll();r[2]=wrst(a,n);DC_FlushAll();r[3]=wrst(b,n);DC_FlushAll();r[4]=wrsq(a,n);DC_FlushAll();r[5]=wrsq(b,n);r[6]=rdst(b,64);r[6]=rdst(b,64);
    fprintf(f,"ciclos x100 (134 MHz): falta RAM %lu NWRAM %lu | escrita solta RAM %lu NWRAM %lu | seguida RAM %lu NWRAM %lu | no cache %lu\n",r[0]*400/n,r[1]*400/n,r[2]*400/n,r[3]*400/n,r[4]*400/n,r[5]*400/n,r[6]*400/64);}
  memset(spr,0,0x80000);fclose(f);}
int main(void){ setCpuClock(true);consoleDemoInit();irqSet(IRQ_VBLANK,onvb);
  printf("CPS-3 -> DSi  prototipo V0.7\n");if(!isDSiMode())fatal("precisa do modo DSi (16 MB)");
  // cada etapa aparece antes de comecar: se travar, a ultima linha diz onde
  {extern u32 __arm9i_start__[],__twl_end__[];extern bool sdmmc_Startup(void);const char*av=(__system_argv->argvMagic==ARGV_MAGIC&&__system_argv->argc>0)?__system_argv->argv[0]:"-";
   printf("ARM9i %08lx carga %08lx\nfim %08lx SCFG %04x %08lx\ncodigo SD %08lx\narq %.27s\n",(u32)__arm9i_start__,*(vu32*)0x02ffe1c8,(u32)__twl_end__,(unsigned)REG_SCFG_CLK,(u32)REG_SCFG_EXT,*(vu32*)((u32)sdmmc_Startup&~3),av);}
  scanKeys();swiWaitForVBlank();swiWaitForVBlank();scanKeys();tmode=(keysHeld()&KEY_SELECT)!=0;if(tmode)printf("MODO DE TESTE: aguarde ~3 min\n");
  printf("1 abrindo o SD...\n");swiWaitForVBlank();swiWaitForVBlank();if(!fatInitDefault())fatal("SD nao abriu");sdok=1;if(!access("sd:/sf3dsi/t_auto.txt",F_OK))tmode=1;printf("2 SD aberto; testando RAM...\n");
  { // teste de memoria: 1 MB de padroes
    u32*m=(u32*)chr,e=0;for(u32 i=0;i<0x200000;i++)m[i]=i*0x9E3779B9u;DC_FlushAll();for(u32 i=0;i<0x200000;i++)e+=m[i]!=i*0x9E3779B9u;printf("RAM 8 MB: %lu erros\n",e);if(e)fatal("teste de RAM");
    // a mesma copia por DMA da V0.6.1, em 1024 pontos espalhados pelos 8 MB: diz se ela era a causa dos blocos velhos
    vramSetBankA(VRAM_A_LCD);for(u32 k=0;k<1024;k++){u32*b=m+k*2048+(k&7)*64;for(int i=0;i<64;i++)b[i]=(k<<16|i)*0x9E3779B9u;DC_FlushRange(b,256);dmaCopyWords(2,b,VRAM_A,256);const vu32*d=(vu32*)VRAM_A;for(int i=0;i<64;i++)if(d[i]!=b[i]){n_dma++;break;}
      for(int i=0;i<64;i++)b[i]=(k<<16|i)*0x85EBCA6Bu;vcp(b,VRAM_A,256);for(int i=0;i<64;i++)if(d[i]!=b[i]){n_cpu++;break;}}
    printf("copia DMA: %lu erros  CPU: %lu\n",n_dma,n_cpu);printf("3 lendo arquivos do jogo...\n");}
  memset(owner,0xff,sizeof owner);memset(powner,0xff,sizeof powner);for(int i=0;i<SLOTS;i++)used[i]=0xfff0;for(int i=0;i<PSLOTS;i++)pused[i]=0xfff0;
  hw_init();for(int i=0;i<2;i++)q[i]=(Quad*)(nwb+NWB_LIST+i*0x8000);printf("NWRAM %s\n",nwok?"em uso":"indisponivel");load_code();if(tmode)memb();
  if(nwok){vramSetBankA(VRAM_A_LCD);for(int k=0;k<2*NWST_N;k++){u32*b=(u32*)(NWST+k*256),t[64];for(int i=0;i<64;i++)t[i]=(k<<16|i)*0x9E3779B9u;vcp(t,b,256);dmaCopyWords(3,b,(u8*)VRAM_A+k*256,256);const vu32*d=(vu32*)((u8*)VRAM_A+k*256);for(int i=0;i<64;i++)if(d[i]!=t[i]){n_nwd++;break;}}stok=!n_nwd;printf("DMA da NWRAM: %lu erros\n",n_nwd);}
  DC_FlushRange(&scmd_,sizeof scmd_);printf("4 som...\n");snd_init(SC);printf("5 video...\n");if(!fifoSendAddress(SND_FIFO,&scmd_))fatal("FIFO de som");printf("CPU: %s\n",use_aot?"recompilada":"interpretador");printf("quadro inicial %d\nclock %s\n",frame,(REG_SCFG_CLK&1)?"134 MHz":"67 MHz");
  videoSetMode(MODE_5_3D);glInit();glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glClearColor(0,0,0,31);glClearPolyID(63);glClearDepth(0x7fff);glViewport(0,0,255,191);
  vramSetBankA(VRAM_A_TEXTURE_SLOT0);vramSetBankB(VRAM_B_TEXTURE_SLOT1);vramSetBankC(VRAM_C_TEXTURE_SLOT2);vramSetBankE(VRAM_E_TEX_PALETTE);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT4);ss_init();
  glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrthof32(0,3<<12,0,(7<<12)/4,-(1<<12),1<<12);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
  printf("calibrando 3D...\n");cal3d();ss_init();printf("3D modo %d\nerros %lu %lu %lu %lu %lu\n",modo,calE[0],calE[1],calE[2],calE[3],calE[4]);
  FILE*log=fopen(pn("log.csv"),"w");if(!log)fatal("log.csv");fprintf(log,"frame,instr,cpu_us,dma_us,sd_us,build_us,upload_us,submit_us,work_us,vblanks,quads,tiles_up,pal_up,chr_bytes,sd_reads,drop,snd_us,idle_us\n");
  FILE*a=fopen(pn("quadros.txt"),"r");int limit=0,cape=0,chk=0;if(a){fscanf(a,"%d %d %d",&limit,&cape,&chk);fclose(a);}tst=chk&4;aper=chk>>3&3;dump=chk>>5&1;
  printf("6 carregando codigo do jogo...\n");pf_boot();printf("7 iniciando\n");rot_load(pn("roteiro.txt"));if(chk&2)cap_start();cpuStartTiming(0);u32 lastv=vbl,secv=vbl;int secf=0,done=0;u32 maxw=0;
  #define US(t) ((u32)(((u64)(t)*1000000)/BUS_CLOCK))
  static u32 rec[600][18];static u32 hs[600];int nr=0;
  // sessao longa (mais de 600 quadros): guarda o tempo de todos os quadros e o detalhe so dos perdidos; com chk&1, a soma da RAM a cada 32
  int lng=limit>600;u16*lw=0;u32*lh=0;int ln=0;if(lng){lw=malloc(limit*2);lh=malloc((limit/32+1)*4);if(!lw||!lh)fatal("memoria do log");}
  // P: medidas do quadro enviado; o registro so fecha quando ele entra em cena, para "vblanks" contar exibicoes reais
  static u32 P[18];static u32 ph;int havep=0;u32 v=vbl;
  #define FIN() do{if(havep){havep=0;v=shown;P[9]=v-lastv;lastv=v;P[6]+=US(duet);P[8]+=US(duet);duet=0;if(P[8]>maxw)maxw=P[8];\
      if(nr<600&&(!lng||(P[9]>1&&done>1500&&!(done&3)))){memcpy(rec[nr],P,sizeof P);hs[nr]=ph;nr++;}\
      if(lng&&ln<limit){u32 w=P[8]/16;lw[ln++]=(w>4095?4095:w)|(P[9]>15?15:P[9])<<12;}}}while(0)
  if(!tmode)panel_init();
  while(1){ scanKeys();panel_touch();
    if(panel_pause){SC->mudo=1;while(pend);while(panel_pause){while(panel_step());swiWaitForVBlank();scanKeys();panel_touch();snd_step();}SC->mudo=0;FIN();lastv=vbl;secv=vbl;secf=0;scanKeys();} // pausa: o jogo e o relogio das medidas param
    set_keys(panel_keys(keysHeld()&0xfff)|rot_keys());
    u32 i0=icount,d0=tk_dma,s0=tk_sd,b0=tk_build,c0=n_chr,r0=n_sd,t0=ticks(),sn0,q0=tk_irq;sn0=tk_snd;ready=0;run_frame();snd_commit();
    for(int i=0;i<nup;i++){u32 o=owner[upq[i]];if(o!=0xffff)chr_need(o<<8,(o+1)<<8);} // blocos trocados depois de montada a lista: a tela mostra o conteudo final do quadro
    u32 t1=ticks(),id0=tk_idle,q1=tk_irq-q0;cap_poll();
    int early=pend; // o anterior ainda espera o VBlank: este quadro esta adiantado
    while(!(aper&1)&&pend&&(REG_VCOUNT<168||REG_VCOUNT>191)&&(snd_step()||chr_step()||panel_step()||pf_step()));if(!early&&!(frame&3))panel_step();id0=tk_idle-id0; // tempo livre: descompressao pendente
    while(pend);FIN();
    if(tst)while(REG_VCOUNT<20||REG_VCOUNT>60);
    u32 vc=REG_VCOUNT,t2=ticks(),u0=uplT,p0=uplP;if(early&&vc>=192&&vc<=196&&nup<=60){upload();ss_upload();}else{stage();presend();n_late++;}
    u32 t3=ticks();if(ready){submit(q[cur],nq[cur]);cur^=1;}int im=enterCriticalSection();if(ready)GFX_FLUSH=GL_TRANS_MANUALSORT;pend=1;leaveCriticalSection(im);u32 t4=ticks();
    {u32*r=P;u32 cpu=t1-t0-q1-(tk_dma-d0)-(tk_sd-s0)-(tk_build-b0)-(tk_snd-sn0),w=t1-t0-q1+t4-t2;r[0]=frame;r[1]=icount-i0;r[2]=US(cpu);r[3]=US(tk_dma-d0);r[4]=US(tk_sd-s0);r[5]=US(tk_build-b0);r[6]=US(t3-t2);r[7]=US(t4-t3);r[8]=US(w);r[10]=nq[cur^1];r[11]=uplT-u0;r[12]=uplP-p0;r[13]=n_chr-c0;r[14]=n_sd-r0;r[15]=drop;r[16]=US(tk_snd-sn0);r[17]=US(id0);havep=1;
      if(chk&1){if(!lng)ph=ram_hash();else if(done<limit&&done%32==31)lh[done/32]=ram_hash();}}
    {u32 z=jq_len();if(z>mx_fila)mx_fila=z;}
    u32*r=P;secf++;done++;
    if(v-secv>=60){if(!panel_on||panel_info)printf("\x1b[8;0HFPS reais %5.1f   \nCPU %6lu us  DMA %5lu us\nSD %6lu us  lista %5lu us\nVRAM %5lu us  GPU %5lu us\nTOTAL %6lu us (max 16715)\ninstr %6lu  quads %4lu \nperdidos %lu  quadro %d  \n",secf*59.83/(v-secv),r[2],r[3],r[4],r[5],r[6],r[7],r[8],r[1],r[10],drop,frame);secv=v;secf=0;}
    if(cape&&done%cape==0&&done<=limit){shot();if(panel_on){char n[40];sprintf(n,"pan%05d.bin",frame);FILE*g=fopen(pn(n),"wb");if(g){panel_dump(g);fclose(g);}}FIN();lastv=vbl;secv=vbl;secf=0;}
    if(limit&&(done==limit||(!lng&&nr==600))&&log){while(pend);FIN();for(int i=0;i<nr;i++){for(int j=0;j<18;j++)fprintf(log,j<17?"%lu,":"%lu\n",rec[i][j]);}fclose(log);log=0;if(lng){FILE*g=fopen(pn("longo.bin"),"wb");if(g){fwrite(&ln,4,1,g);fwrite(lw,2,ln,g);if(chk&1)fwrite(lh,4,ln/32,g);fclose(g);}}if(fcap){fclose(fcap);fcap=0;}if(chk&1&&!lng){FILE*g=fopen("sd:/sf3dsi/hash.txt","w");if(g){for(int i=0;i<nr;i++)fprintf(g,"%lu %08lx\n",rec[i][0],hs[i]);fclose(g);}}FILE*f=fopen(pn("fim.txt"),"w");if(f){fprintf(f,"modo3d %d cenas %d\nerros %lu %lu %lu %lu %lu %lu\nprova %lu\nerros_na_luta %lu %lu %lu %lu %lu %lu\nDMA_erros %lu CPU_erros %lu NWRAM_erros %lu preparo %d\nvram_conferidos %lu errados %lu\nlinha_final_max %lu fora_do_vblank %lu divididos %lu adiantados %lu limite %d %d\nsom: amostras %lu atrasos %lu falhas %lu fila %lu\nfila_max %lu forcados %lu descartes %lu\nscfg %08lx\ntrocas_no_lugar %u vaga_apertada %u esperas %lu nwram %d\natrasados %u copias %u\nmarcados %u errados %u\nquadros %d clock %s\n",modo,ncal,calE[0],calE[1],calE[2],calE[3],calE[4],calE[5],calS,varE[0],varE[1],varE[2],varE[3],varE[4],varE[5],n_dma,n_cpu,n_nwd,stok,n_vc,n_vbad,mx_lin,n_tarde,n_div,n_adi,vbt,vbd,n_sndload,n_sndlate,n_sndfail,n_sndq,mx_fila,n_forced,drop,(u32)REG_SCFG_EXT,n_inpl,n_aper,n_per,nwok,n_late,n_cow,n_stg,n_bad,done,(REG_SCFG_CLK&1)?"134":"67");fclose(f);}if(!panel_on||panel_info)printf("\x1b[18;0Hlog gravado%s\n",tmode?": pode desligar":"");lastv=vbl;}
  }}
