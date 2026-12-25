// Painel de golpes por toque. O lutador, a Super Art, a barra e as posicoes saem da memoria do jogo; o golpe tocado vira uma
// sequencia de direcoes e botoes, um passo por quadro do jogo (o jogo recebe um comando normal, nada e alterado na memoria dele).
#include <stdio.h>
#include <string.h>
#include "panel.h"
#include "hw.h"
#include "font5x7.h"
#include "moves.h"
#define B8(a) ram[((a)&0x7ffff)^3]
#define W16(a) (B8(a)<<8|B8((a)+1))
#define P1 0x02068c6c
#define P2 0x02069104
int panel_on,panel_info,panel_pause;
static u8 back[256*192] BIG ALIGN(32);static u8 rosto[21][128+1536] BIG;static int temrosto;
static u16*scr;static PrintConsole con;
enum{BLACK,BG,CARD,EDGE,WHITE,YELLOW,CYAN,GOLD,GRAY,SEL,SELEDGE,ARROW,PAUSEBG,PAUSEFG,RED,REDDARK,REDLIGHT,BLUE,BLUEDARK,BLUELIGHT,RING,BARBG,SHADOW,GREEN,COLORS};
static const u16 pal_[COLORS]={RGB15(0,0,0),RGB15(1,2,5),RGB15(2,7,14),RGB15(5,17,27),RGB15(31,31,31),RGB15(31,27,6),RGB15(9,29,31),RGB15(27,21,4),RGB15(15,17,20),RGB15(2,14,17),RGB15(8,30,29),RGB15(31,30,20),
  RGB15(31,27,8),RGB15(9,6,1),RGB15(28,7,5),RGB15(15,2,3),RGB15(31,17,12),RGB15(2,22,31),RGB15(1,9,18),RGB15(13,29,31),RGB15(3,5,10),RGB15(1,8,9),RGB15(0,0,2),RGB15(10,28,10)};
// ---- desenho no rascunho em RAM; so o retangulo mudado vai para a VRAM
static inline void px(int x,int y,u8 c){if((unsigned)x<256&&(unsigned)y<192)back[y*256+x]=c;}
static void rect(int x,int y,int w,int h,u8 c){for(int j=0;j<h;j++)memset(back+(y+j)*256+x,c,w);}
static void box(int x,int y,int w,int h,u8 f,u8 b){rect(x,y,w,h,b);rect(x+1,y+1,w-2,h-2,f);}
static void show(int x,int y,int w,int h){w=(w+(x&3)+3)&~3;x&=~3;for(int j=y;j<y+h;j++){const u32*s=(u32*)(back+j*256+x);vu32*d=(vu32*)((u8*)scr+j*256+x);for(int n=w/4;n--;)*d++=*s++;}}
static int text(int x,int y,const char*s,u8 c,int tall){for(;*s;s++,x+=6){unsigned g=(u8)*s-32u;if(g>=96)continue;for(int r=0;r<7;r++){int b=kGlyph[g][r];for(int k=0;b;k++,b=(b<<1)&31)if(b&16)for(int j=0;j<tall;j++)px(x+k,y+r*tall+j,c);}}return x;}
static void center(int cx,int y,const char*s,u8 c){text(cx-(int)strlen(s)*3,y,s,c,1);}
static void arrow(int x,int y,int dx,int dy,u8 c){static const u8 R7[7]={0x08,0x0c,0x7e,0x7f,0x7e,0x0c,0x08},D7[7]={0x40,0x60,0x31,0x1b,0x0f,0x07,0x3f};
  for(int r=0;r<7;r++)for(int k=0;k<7;k++){int on;if(dx&&dy)on=D7[dy>0?r:6-r]>>(6-(dx>0?k:6-k))&1;else if(dx)on=R7[r]>>(6-(dx>0?k:6-k))&1;else on=R7[k]>>(6-(dy>0?r:6-r))&1;if(on)px(x+k,y+r,c);}}
static u8 botao[2][35*35] BIG; // botoes de fliperama prontos: sombra, aro, cupula e reflexo
static void disc(u8*b,int cx,int cy,int r,u8 c){for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)if(x*x+y*y<=r*r+r/2){int X=17+cx+x,Y=16+cy+y;if((unsigned)X<35&&(unsigned)Y<35)b[Y*35+X]=c;}}
static void mkbotao(int k){u8*b=botao[k];memset(b,255,35*35);disc(b,1,2,16,SHADOW);disc(b,0,0,16,RING);disc(b,0,0,14,k?BLUEDARK:REDDARK);disc(b,0,-1,12,k?BLUE:RED);disc(b,-1,-2,8,k?BLUELIGHT:REDLIGHT);
  for(int y=-10;y<=-2;y++)for(int x=-10;x<=-1;x++){int d=x*x+y*y;if(d>=70&&d<=95)b[(15+y)*35+17+x]=WHITE;}
  const u8*g=(const u8*)kGlyph[(k?'K':'P')-32];for(int r=0;r<7;r++)for(int c=0;c<5;c++)if(g[r]&(16>>c))b[(12+r)*35+15+c]=WHITE;}
// ---- estado
static int fg=-1,sa,forca=1,ex_,pag,luta,dir_=1,barra,bmax=1,est,emax=1;static int ativo=-1,cnt,cwait;
static u8 ord[16];static int nord; // ordem na tela: tres golpes, a Super Art escolhida, os outros golpes e as outras Artes
static u32 dirty;enum{D_HEAD=1,D_BAR=2,D_SIDE=4,D_CARD=8,D_BOT=128,D_ALL=255};
static int gst,gfr;
static void order(void){const Fighter*f=fighters+fg;int g=0;nord=0;for(int i=0;i<f->n;i++)if(!f->m[i].sa&&g<3){ord[nord++]=i;g++;}
  for(int i=0;i<f->n;i++)if(f->m[i].sa==sa+1)ord[nord++]=i;for(int i=0,k=0;i<f->n;i++)if(!f->m[i].sa&&k++>=3)ord[nord++]=i;
  for(int i=0;i<f->n;i++)if(f->m[i].sa==4)ord[nord++]=i;for(int i=0;i<f->n;i++)if(f->m[i].sa&&f->m[i].sa<4&&f->m[i].sa!=sa+1)ord[nord++]=i;}
#define PAGES ((nord+3)/4)
static int pronto(const Move*m){return !m->sa||(m->sa==4?est>=emax&&emax>0:m->sa==sa+1&&est>0);}
static void command(int x,int y,const Move*m){int dr=dir_;
  #define A(a,b) (arrow(x,y,dr?(a):-(a),b,ARROW),x+=8)
  switch(m->mot){case AIR_QCF:A(1,-1);case QCF:A(0,1);A(1,1);A(1,0);break;case AIR_QCB:A(1,-1);case QCB:A(0,1);A(-1,1);A(-1,0);break;
    case DP:case TELE_F:A(1,0);A(0,1);A(1,1);break;case RDP:case TELE_B:A(-1,0);A(0,1);A(-1,1);break;
    case HCF:A(-1,0);A(-1,1);A(0,1);A(1,1);A(1,0);break;case HCB:A(1,0);A(1,1);A(0,1);A(-1,1);A(-1,0);break;
    case SPIN:x=text(x,y,"360",ARROW,1)+2;break;case SPIN2:x=text(x,y,"720",ARROW,1)+2;break;
    case AIR_QCF2:A(1,-1);case QCF2:A(0,1);A(1,1);A(1,0);A(0,1);A(1,1);A(1,0);break;
    case CHG_BF:A(-1,0);A(1,0);break;case CHG_DU:A(0,1);A(0,-1);break;case DIVE:A(1,-1);A(1,1);break;case MASH:x=text(x,y,"VARIOS",ARROW,1)+2;break;
    case RAGE:x=text(x,y,"LP LP",ARROW,1)+2;A(1,0);text(x+1,y,"LK HP",ARROW,1);return;case KKZ:A(0,1);A(0,1);A(0,1);break;}
  static const char*const N[2][4]={{"LP","MP","HP","PP"},{"LK","MK","HK","KK"}};int all=m->mot==TELE_F||m->mot==TELE_B||m->mot==KKZ;
  text(x+1,y,all?"PPP":N[m->btn==BK][ex_&&!m->sa&&!m->noex?3:forca],m->btn==BP?WHITE:CYAN,1);}
static void d_bar(void){char t[16];int cheio=est>0;rect(130,7,60,30,BG);if(fg<0)return;sprintf(t,"SUPER %d",sa+1);text(130,9,t,cheio?YELLOW:WHITE,1);box(130,19,56,8,BARBG,CYAN);int w=est>=emax?54:barra*54/bmax;if(w>54)w=54;if(w>0)rect(131,20,w,6,cheio?YELLOW:SELEDGE);
  for(int i=0;i<emax&&i<9;i++)box(130+i*6,30,5,5,i<est?YELLOW:BARBG,CYAN);show(128,7,64,30);}
static void d_side(void){rect(96,29,32,7,BG);arrow(96,29,dir_?1:-1,0,WHITE);text(105,29,dir_?"DIR":"ESQ",WHITE,1);show(96,29,32,7);}
static void d_head(void){rect(0,0,256,43,BG);box(6,5,44,34,BLACK,GOLD);
  if(fg>0){if(temrosto){vu16*p=BG_PALETTE_SUB+COLORS;const u16*c=(u16*)rosto[fg];const u8*g=rosto[fg]+128;for(int i=1;i<64;i++)p[i]=c[i];for(int y=0;y<32;y++)for(int x=0;x<42;x++)if(g[y*48+x+5])px(7+x,6+y+1,COLORS+g[y*48+x+5]);}
    else{for(int y=-13;y<=13;y++)for(int x=-13;x<=13;x++)if(x*x+y*y<176)px(28+x,22+y,x*x+y*y<130?RED:GOLD);char t[2]={fighters[fg].name[0],0};text(26,16,t,WHITE,2);}
    text(54,7,fighters[fg].name,WHITE,2);}
  text(54,29,panel_pause?"PAUSADO":luta?"LUTA":"ESPERA",WHITE,1);d_bar();d_side();
  rect(194,9,55,28,PAUSEBG);if(panel_pause)center(221,19,"> VOLTA",PAUSEFG);else{rect(200,19,2,7,PAUSEFG);rect(204,19,2,7,PAUSEFG);text(210,19,"PAUSA",PAUSEFG,1);}show(0,0,256,43);}
static int aviso;
static void d_card(int n){int at=pag*4+n,x=n&1?130:7,y=n&2?99:45;if(fg<1){if(n==0){aviso=1;rect(0,45,256,106,BG);center(128,80,"ESCOLHA UM LUTADOR",WHITE);center(128,96,"OS GOLPES APARECEM AQUI",GRAY);show(0,45,256,106);}return;}
  if(aviso){aviso=0;rect(0,45,256,106,BG);show(0,45,256,106);}if(at>=nord){rect(x,y,119,51,BG);show(x,y,119,51);return;}
  const Move*m=fighters[fg].m+ord[at];int ok=pronto(m),outra=m->sa&&m->sa<4&&m->sa!=sa+1;
  box(x,y,119,51,at==ativo?SEL:CARD,at==ativo?YELLOW:m->sa&&ok?GOLD:EDGE);
  const u8*b=botao[m->btn==BK];for(int j=0;j<35;j++)for(int i=0;i<35;i++)if(b[j*35+i]!=255)px(x+4+i,y+8+j,b[j*35+i]);
  text(x+43,y+6,m->name,outra?GRAY:m->sa?YELLOW:WHITE,1);command(x+43,y+21,m);
  const char*h="TOQUE=GOLPE";u8 c=WHITE;if(outra){static char t[3][12]={"SUPER ART 1","SUPER ART 2","SUPER ART 3"};h=t[m->sa-1];c=GRAY;}else if(m->sa){h=ok?"PRONTO":m->sa==4?"BARRA CHEIA":"ENCHA SUPER";c=ok?YELLOW:GRAY;}
  else if(m->mot==AIR_QCF||m->mot==AIR_QCB||m->mot==DIVE){h="AEREO";c=CYAN;}else if(m->mot==CHG_BF||m->mot==CHG_DU){h="CARGA AUTO";c=CYAN;}
  text(x+43,y+39,h,c,1);show(x,y,119,51);}
static void d_bot(void){static const char*const N[4]={"LP/LK","MP/MK","HP/HK","EX"};static const u8 X[4]={7,54,101,148},W[4]={45,45,45,38};rect(0,153,256,39,BG);
  for(int n=0;n<4;n++){int on=n==3?ex_:!ex_&&n==forca;box(X[n],155,W[n],28,on?SEL:CARD,on?SELEDGE:n==3?GOLD:EDGE);if(on)box(X[n]+1,156,W[n]-2,26,SEL,SELEDGE);center(X[n]+W[n]/2,166,N[n],on?CYAN:n==3?YELLOW:WHITE);}
  if(fg>0&&PAGES>1){char t[8];sprintf(t,"%d/%d >",pag+1,PAGES);box(188,155,61,28,BG,GOLD);center(219,166,t,YELLOW);}show(0,153,256,39);}
int panel_step(void){if(!panel_on||panel_info||!dirty)return 0;int b=__builtin_ctz(dirty);dirty&=~(1u<<b);
  switch(1<<b){case D_HEAD:dirty&=~(D_BAR|D_SIDE);d_head();break;case D_BAR:d_bar();break;case D_SIDE:d_side();break;case D_BOT:d_bot();break;default:d_card(b-3);}return 1;}
static void bitmap(void){videoSetModeSub(MODE_5_2D);vramSetBankH(VRAM_H_SUB_BG);vramSetBankI(VRAM_I_SUB_BG_0x06208000);int b=bgInitSub(3,BgType_Bmp8,BgSize_B8_256x256,0,0);scr=bgGetGfxPtr(b);
  memset(back,BG,sizeof back);show(0,0,256,192);for(int i=0;i<COLORS;i++)BG_PALETTE_SUB[i]=pal_[i];dirty=D_ALL;}
void panel_init(void){FILE*f=fopen("sd:/sf3dsi/rostos.bin","rb");if(f){temrosto=fread(rosto,1,sizeof rosto,f)==sizeof rosto;fclose(f);}mkbotao(0);mkbotao(1);bitmap();panel_on=1;}
static void console(void){videoSetModeSub(MODE_0_2D);vramSetBankI(VRAM_I_LCD);consoleInit(&con,0,BgType_Text4bpp,BgSize_T_256x256,15,0,false,true);printf("Desempenho (toque para voltar)\n");}
static void start(int at){const Move*m=fighters[fg].m+ord[at];if(!luta||!pronto(m))return;
  dir_=(s16)W16(P1+0x64)<=(s16)W16(P2+0x64);mk_steps(m->mot);gst=gfr=0;ativo=at;dirty|=D_CARD*15;
  if(m->mot==CHG_BF||m->mot==CHG_DU){int c=m->mot==CHG_BF?cnt&0xff:cnt>>8;steps[0].n=0;steps[1].n=c>50?4:54-c;} // aproveita a carga que o jogador ja vinha segurando
  if((m->mot==AIR_QCF||m->mot==AIR_QCB||m->mot==AIR_QCF2||m->mot==DIVE)&&(s16)W16(P1+0x68)>0)gst=3;} // ja no ar
static void touch(int x,int y){
  if(y<43){if(x>=190){panel_pause^=1;dirty|=D_HEAD;}else if(x<52){panel_info=1;panel_pause=0;dirty|=D_HEAD;console();}return;}
  if(y>=153){if(x>=187){if(fg>0&&PAGES>1){pag=(pag+1)%PAGES;ativo=-1;dirty|=D_CARD*15|D_BOT;}}else{if(x>=147)ex_^=1;else{ex_=0;forca=x<53?0:x<100?1:2;}dirty|=D_CARD*15|D_BOT;}return;}
  if(fg<1||panel_pause)return;int at=pag*4+(y>=97?2:0)+(x>=128);if(at<nord)start(at);}
void panel_touch(void){if(!panel_on)return;int x=-1,y=0;if(keysDown()&KEY_TOUCH){touchPosition t;touchRead(&t);x=t.px;y=t.py;}
#ifdef TOQUE // teste no emulador: linhas "quadro x y"
  static int tq[256][3],n=-1,p;if(n<0){n=0;FILE*f=fopen("sd:/sf3dsi/toque.txt","r");if(f){while(n<256&&fscanf(f,"%d %d %d",tq[n],tq[n]+1,tq[n]+2)==3)n++;fclose(f);}}
  extern int frame;if(p<n&&frame>=tq[p][0]){x=tq[p][1];y=tq[p++][2];}
#endif
  if(x<0)return;
#ifdef TOQUE
  {FILE*f=fopen("sd:/sf3dsi/pantoque.txt","a");if(f){fprintf(f,"%d %d %d luta %d ativo %d\n",frame,x,y,luta,ativo);fclose(f);}}
#endif
  if(panel_info){panel_info=0;bitmap();}else touch(x,y);}
u32 panel_keys(u32 held){if(!panel_on)return held;
  int l=B8(0x020154a7)==2,c=l?W16(P1+0x3c0):B8(0x02011387),s=B8(0x0201138b);if(c<1||c>20)c=fg;if(s>2)s=sa<0?0:sa;
  if(c!=fg||s!=sa){if(c!=fg)pag=0;fg=c;sa=s;ativo=-1;if(fg>0)order();dirty=D_ALL;}
  if(l!=luta){luta=l;ativo=-1;dirty|=D_HEAD|D_CARD*15;}
  int b=0,e=0,bm=bmax,em=emax;if(l){b=B8(0x020695b5);e=B8(0x020695bf);bm=B8(0x020695b3);em=B8(0x020695bd);if(!bm)bm=1;}
  if(b!=barra||bm!=bmax||e!=est||em!=emax){if(e!=est||em!=emax)dirty|=D_CARD*15;barra=b;bmax=bm;est=e;emax=em;dirty|=D_BAR;}
  if(cwait)cwait--;if(l&&ativo<0&&!cwait){int d=(s16)W16(P1+0x64)<=(s16)W16(P2+0x64);if(d!=dir_){dir_=d;cwait=12;dirty|=D_SIDE|D_CARD*15;}}
  // tempo de carga que o jogador ja segura (tras e baixo)
  {int cb=cnt&0xff,cd=cnt>>8,tr=dir_?0x20:0x10;cb=held&tr?cb+(cb<99):0;cd=held&0x80?cd+(cd<99):0;cnt=cb|cd<<8;}
  if(ativo<0)return held;
  if(!l||(keysDown()&0xfff)){ativo=-1;dirty|=D_CARD*15;return held;} // botao fisico cancela o golpe automatico
  while(gst<nstep&&gfr>=steps[gst].n){gst++;gfr=0;}
  if(gst>=nstep){ativo=-1;dirty|=D_CARD*15;return held;}
  gfr++;return move_keys(steps[gst].b,fighters[fg].m[ord[ativo]].btn,forca,ex_&&!fighters[fg].m[ord[ativo]].sa,dir_);}
void panel_dump(FILE*f){fwrite(back,1,sizeof back,f);u16 p[256];for(int i=0;i<256;i++)p[i]=BG_PALETTE_SUB[i];fwrite(p,1,512,f);}
