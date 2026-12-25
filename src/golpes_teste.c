// Validador: roda o mesmo hw.c do DSi no PC (interpretador por blocos) e, com LOCK=1, executa cada bloco ARM gerado no Unicorn e compara tudo.
// Uso: pclock dir_sd quadros [elf simbolos]   (LOCK=1 liga a comparacao; EVERY=n compara 1 a cada n execucoes por bloco apos as 200 primeiras)
#define HOSTPC 1
#include <stdio.h>
static const char*sdroot;static FILE*xopen(const char*n,const char*m){char b[600];sprintf(b,"%s%s",sdroot,n+3);extern FILE*fopen(const char*,const char*);return (fopen)(b,m);}
#define fopen(a,b) xopen(a,b)
#define fatal hw_fatal
void hw_fatal(const char*);
#ifndef HWC
#define HWC "../dsi/source/hw.c"
#endif
#include HWC
#include "../dsi/source/snd.c"
#include "../src/sndsim.h"
#ifdef OLDHW
#define CHRIDLE
#define CHRDRAIN
#else
#define CHRIDLE for(int z=rand()%12;z--;)chr_step()||pf_step()
#define CHRDRAIN while(chr_step())
#endif
#undef fopen
typedef void*HMODULE;__declspec(dllimport) HMODULE LoadLibraryA(const char*);__declspec(dllimport) void*GetProcAddress(HMODULE,const char*);__declspec(dllimport) unsigned long GetLastError(void);__declspec(dllimport) void*VirtualAlloc(void*,size_t,unsigned long,unsigned long);
void hw_fatal(const char*m){fprintf(stderr,"ERRO %s pc=%08x q=%d\n",m,PC,frame);exit(1);}
void build_list(void){}
void x_enter(u32 a,State*s,u8*r){} void x_ind(void){}
typedef void*uc;static int(*uo)(int,int,uc*),(*um)(uc,u64,size_t,u32),(*uw)(uc,u64,const void*,size_t),(*ur)(uc,u64,void*,size_t),(*umap)(uc,u64,size_t,u32,void*),(*urw)(uc,int,const void*),(*urr)(uc,int,void*),(*us)(uc,u64,u64,u64,size_t),(*uh)(uc,size_t*,int,void*,void*,u64,u64);
static u8 dbgram[0x80000];static uc U;static u8*M2,*rom2;static int lock;static u32 A_st,A_ram,A_enter,A_rd[3],A_wr[3],A_exec;static u64 checked;static u32*bcount;static int every=1;
typedef struct{u32 pc;State s;int w0,w1;}Snap;static Snap snap[512];static int nsnap;
enum{LR=10,PCR=11,SPR=12,R0=66};
static u32 cur_pc;
static void die(const char*m,u32 a,u32 b,int i){fprintf(stderr,"DIVERGENCIA bloco %08x (arm %08x) q%d: %s ref=%08x arm=%08x\n",btab[i*3],btab[i*3+1],frame,m,a,b);exit(2);}
static int curi;
static void apply(Acc*w){u8*r=M2+(A_ram-0x02000000);if(!ISRAM(w->a))return;if(w->sz==4)*(u32*)(r+(w->a&0x7fffc))=w->v;else if(w->sz==2)*(u16*)(r+((w->a&0x7fffe)^2))=w->v;else r[(w->a&0x7ffff)^3]=w->v;}
static void ret(uc u){u32 l;urr(u,LR,&l);urw(u,PCR,&l);}
static void hk(uc u,u64 ad,u32 sz,void*d){u32 r0,r1;urr(u,R0,&r0);urr(u,R0+1,&r1);u32 a=(u32)ad;
  for(int k=0;k<3;k++){int z=4>>k;
    if(a==A_rd[k]){int f=0;for(int i=0;i<nr_;i++)if(!rlog[i].used&&rlog[i].a==r0&&rlog[i].sz==z){rlog[i].used=1;u32 v=rlog[i].v;if(z==2)v=(s16)v;if(z==1)v=(s8)v;urw(u,R0,&v);f=1;break;}if(!f)die("leitura sem par",0,r0,curi);ret(u);return;}
    if(a==A_wr[k]){u32 v=z==4?r1:z==2?r1&0xffff:r1&0xff;int f=0;for(int i=0;i<nw_;i++)if(!wlog[i].used&&wlog[i].a==r0&&wlog[i].sz==z&&wlog[i].v==v){wlog[i].used=1;f=1;if(ISRAM(r0))apply(wlog+i);break;}if(!f)die("escrita sem par",v,r0,curi);ret(u);return;}}
  if(a==A_exec){for(int i=0;i<nsnap;i++)if(snap[i].pc==r1){u32 x[23];memcpy(x,&snap[i].s,92);uw(u,A_st,x,92);for(int w=snap[i].w0;w<snap[i].w1;w++){wlog[w].used=1;apply(wlog+w);}ret(u);return;}die("exec sem par",r0,r1,curi);}}
static void lock_enter(int i){curi=i;s32 c0=cyc,cost=btab[i*3+2]&0xffff;int n=btab[i*3+2]>>16;if(next_e-cyc<cost){st.starve=1;st.pc=btab[i*3+1]+8;return;}
  int chk=lock&&(bcount[i]<200||bcount[i]%every==0);bcount[i]++;State s0=st;
  if(lock)for(int k=0;k<nw_;k++)if(!wlog[k].used)apply(wlog+k); // escritas de fora (excecoes, trechos interpretados)
  nr_=nw_=nsnap=0;u32 p0=PC;cyc=c0+cost;st.budget=next_e-cyc;
  {static int no=-1;if(no<0)no=lock||getenv("NOIDM");static const u32 ip[8]={0x60d5440,0x60dbb48,0x60d541a,0x60b9c3e,0x6087712,0x6087796,0x6138b12,0x6091530};if(!no)for(int z=0;z<8;z++)if(PC==ip[z]){a_idm(z,cost);cyc=next_e-st.budget;}}cycp=&cycdummy;
  static int pre=-1;if(pre<0)pre=getenv("PRE")!=0;if(pre)fprintf(stderr,"%d %08x n%d nw%d sp%08x\n",frame,PC,n,nw_,R[15]);
  for(int k=0;k<n;k++){u32 p=PC,op=fetch(p);PC=p+2;int w0=nw_;exec(op,p);icount++;if(nsnap<512){snap[nsnap].pc=p;snap[nsnap].s=st;snap[nsnap].w0=w0;snap[nsnap++].w1=nw_;}
    if(k==n-1&&(op>>8==0x8d||op>>8==0x8f)&&PC==p+2){n++;}}
  cycp=&cyc;st.budget=next_e-cyc;(void)p0;
  if(!chk){return;}
  checked++;u32 x[31]={0};memcpy(x,&s0,92);x[17]=0;x[23]=PC;x[24]=cost;uw(U,A_st,x,100);u32 lr=0x03000000,sp=0x02ff7f00,a=btab[i*3+1];urw(U,LR,&lr);urw(U,SPR,&sp);urw(U,R0,&a);a=A_st;urw(U,R0+1,&a);a=A_ram;urw(U,R0+2,&a);
  int e=us(U,A_enter,lr,0,20000);u32 pcf;urr(U,PCR,&pcf);if(pre==9)fprintf(stderr,"%d %08x\n",frame,btab[i*3]);if(e||pcf!=lr){char b[80];sprintf(b,"erro unicorn %d pc",e);die(b,lr,pcf,i);}
  ur(U,A_st,x,124);u32 pc=x[23];if(x[29]){int f=-1;for(int k=0;k<nb;k++)if(btab[k*3+1]+8==pc){f=k;break;}if(f<0)die("starve?",0,pc,i);pc=btab[f*3];x[24]+=btab[f*3+2]&0xffff;}
  static const char*nm[]={"r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","r13","r14","r15","sr","t","pr","gbr","vbr","mach","macl"};u32*y=(u32*)&st;
  for(int k=0;k<23;k++){if(k==17)continue;u32 m=~0u;if(k==16&&getenv("NOT"))m=~1u;if((x[k]&m)!=(y[k]&m))die(nm[k],y[k],x[k],i);}
  if(pc!=PC)die("pc",PC,pc,i);if(x[24])die("orcamento",0,x[24],i);
  static int full=-2;if(full==-2)full=getenv("FULL")?atoi(getenv("FULL")):-1;if(frame==full&&memcmp(M2+(A_ram-0x02000000),ram,0x80000)){for(int q=0;q<0x80000;q+=4)if(*(u32*)(M2+(A_ram-0x02000000)+q)!=*(u32*)(ram+q)){fprintf(stderr,"end %08x ref %08x arm %08x nw %d sp0 %08x sp %08x\n",0x2000000+q,*(u32*)(ram+q),*(u32*)(M2+(A_ram-0x02000000)+q),nw_,s0.r[15],R[15]);for(int z=0;z<nw_&&z<12;z++)fprintf(stderr," w %08x=%08x/%d\n",wlog[z].a,wlog[z].v,wlog[z].sz);break;}die("RAM toda",0,0,i);}
  u8*r=M2+(A_ram-0x02000000);for(int k=0;k<nw_;k++){u32 q=wlog[k].a;wlog[k].used=1;if(ISRAM(q)){if(*(u32*)(r+(q&0x7fffc))!=*(u32*)(ram+(q&0x7fffc)))die("RAM",q,*(u32*)(r+(q&0x7fffc)),i);}}
}
static void rsync_(u32*p){if(lock&&M2)*(u32*)(M2+(A_ram-0x02000000)+((u8*)p-ram))=*p;}
static u32 sym(const char*f,const char*n){FILE*h=fopen(f,"r");char b[200];u32 a;while(fscanf(h,"%x %199s",&a,b)==2)if(!strcmp(b,n)){fclose(h);return a;}fprintf(stderr,"simbolo %s\n",n);exit(1);}

static int spv;
#ifdef VT
#define SPINV spv
#endif
#include "../dsi/source/moves.h"
static int base[4096],nbase,bt=-1,only=-1,hcfv;
#define B8(x) ram[((x)&0x7ffff)^3]
#define W16(x) (B8(x)<<8|B8((x)+1))
static void S16(u32 a,int v){B8(a)=v>>8;B8(a+1)=v;}
#define P1 0x02068c6c
#define P2 0x02069104
static int CH,SA,gm,gt,gs,gst,res0,anim,m0,mc0,ex,minx,mg,vs;static int seenA[512],na;
static int sel(int f){return f>=1060;}
static u32 dkeys(int b,int btn,int ex){int right=(s16)W16(P1+0x64)<=(s16)W16(P2+0x64);return move_keys(b,btn,1,ex,right);}
static void gk(int k){u32 h=0;int f=frame;
  if(f>=760&&f<900)h=((f-760)%30<9)?4:0;
  else if(f>=920&&f<1040){h=((f-920)%40<7)?8:0;}
  else if(f>=1140&&f<1500&&!B8(0x020154a7))h=(f%24<5)?0x800:0;
  if(gs==9){static const int D[5]={0,Dn,Fw,Bk,Up|Fw};int n=bt/70,q=bt%70;int b=n%6,d=D[n/6];S16(P1+0x64,480);S16(P2+0x64,n&32?640:540);
    if(d==(Up|Fw)){if(q<4)h=dkeys(d,0,0);else if(q>=14&&q<17)h=b<3?0x800>>b:b==3?2:b==4?1:0x100;}else{if(q>=6&&q<12)h=dkeys(d,0,0);if(q>=8&&q<11)h|=b<3?0x800>>b:b==3?2:b==4?1:0x100;}
    if(bt>=0){int a=W16(P1+0x202),i=0;for(;i<nbase;i++)if(base[i]==a)break;if(i==nbase&&nbase<4096)base[nbase++]=a;}
    if(++bt>=70*30){gs=1;gt=0;}}
  if(gs){int st=B8(0x020154a7);
    if(gs==1){static int t;gt++;S16(P1+0x64,480);S16(P2+0x64,fighters[CH].m[gm].mot==SPIN||fighters[CH].m[gm].mot==SPIN2||fighters[CH].m[gm].mot==HCB?540:640);if(gt>70){gs=2;gt=gst=0;res0=0;na=0;mk_steps(fighters[CH].m[gm].mot);}}
    if(gs==2){const Move*m=fighters[CH].m+gm;if(gst<nstep){h=dkeys(steps[gst].b,m->btn,ex);if(++gt>=steps[gst].n){gt=0;gst++;}}else gt++;}}
  set_keys(h);
  if(vs&&f>=960&&f<1000&&(f%40)<7)inputs&=~0x20000000u;
  if(vs&&f>=1140&&f<1500&&f%24>=12&&f%24<17&&!B8(0x020154a7))inputs&=~0x00001000u;
}
static void gk2(void){int f=frame;if(f>=1060&&f<1420&&!B8(0x020154a7)&&CH>=0){B8(0x02011387)=CH;B8(0x0201138b)=SA;}
  if(B8(0x020154a7)!=2){return;}
  if(!gs){gs=9;gt=0;bt=0;gm=0;spv=getenv("SPV")?atoi(getenv("SPV")):0;if(W16(P1+0x3c0)!=CH){printf("ERRO lutador %d pedido %d\n",W16(P1+0x3c0),CH);exit(0);}}
  B8(P1+0x9f)=160;B8(P2+0x9f)=160;B8(0x02011377)=99;
  const Move*m=fighters[CH].m+gm;
  if(gs==1){int mx=B8(0x020695bd);if(m->sa){B8(0x020695b5)=0;B8(0x020286ab)=mx;B8(0x020695bf)=mx;}else{B8(0x020695b5)=50;B8(0x020286ab)=0;B8(0x020695bf)=0;}if(ex==0&&!m->sa)B8(0x020695b5)=0;m0=B8(0x020695b5);mc0=B8(0x020695bf);minx=m0;mg=0;}
  if(gs==2){int g=B8(0x020695b5),c=B8(0x020695bf);if(g<minx)minx=g;if(g>mg)mg=g;if(c<mc0)res0=1;int a=W16(P1+0x202);if(!na||seenA[na-1]!=a)if(na<500)seenA[na++]=a;
    if(gst>=nstep&&gt>(m->sa?100:80)){int ok=m->sa?res0:ex?(m0-minx>=30):0;printf("%-8s SA%d %-13s %s %s",fighters[CH].name,SA+1,m->name,m->sa?"super":ex?"EX":"normal",m->sa||ex?(ok?"OK":"FALHOU"):"");if(!ex&&!m->sa)printf("barra+%d",mg);{int nv=0;printf(" novas");for(int i=0;i<na;i++){int j=0;for(;j<nbase;j++)if(base[j]==seenA[i])break;if(j==nbase){printf(" %x",seenA[i]);nv++;}}if(!nv)printf(" NENHUMA");}printf("\n");fflush(stdout);
      gs=1;gt=0;do{if(!ex&&!m->sa&&!m->noex)ex=1;else{ex=0;gm++;}if(gm>=fighters[CH].n)exit(0);m=fighters[CH].m+gm;}while((m->sa&&m->sa<4&&m->sa!=SA+1)||(SA&&!m->sa));}}}
int main(int c,char**v){CH=atoi(getenv("CH"));SA=atoi(getenv("SA"));vs=!getenv("CPU");sdroot=v[1];int N=atoi(v[2]);lock=getenv("LOCK")!=0;if(getenv("EVERY"))every=atoi(getenv("EVERY"));hw_init();load_code();sim_init();
#ifndef OLDHW
  pf_boot();rot_load("sd:/sf3dsi/roteiro.txt");fprintf(stderr,"paginas %d\n",nact);
#endif
  if(getenv("INTERP"))use_aot=0;bcount=calloc(30000,4);
  if(lock){HMODULE h=LoadLibraryA(getenv("UCDLL"));if(!h){fprintf(stderr,"dll %lu\n",GetLastError());return 1;}
   #define P(x,n) *(void**)&x=(void*)GetProcAddress(h,n)
   P(uo,"uc_open");P(um,"uc_mem_map");P(uw,"uc_mem_write");P(ur,"uc_mem_read");P(umap,"uc_mem_map_ptr");P(urw,"uc_reg_write");P(urr,"uc_reg_read");P(us,"uc_emu_start");P(uh,"uc_hook_add");
   if(uo(1,1<<8,&U)){fprintf(stderr,"uc_open\n");return 1;}M2=VirtualAlloc(0,0x1000000,0x3000,4);rom2=VirtualAlloc(0,0x1000000,0x3000,4);
   umap(U,0x02000000,0x1000000,7,M2);umap(U,0x10000000,0x1000000,7,rom2);um(U,0x01ff0000,0x10000,7);um(U,0x03000000,0x1000,7);um(U,0x03700000,0x80000,7);
   fseek(fprog,0,0);fread(rom2,1,0x1000000,fprog);
   FILE*f=fopen(v[3],"rb");u8 eh[52];fread(eh,1,52,f);u32 ph=*(u32*)(eh+28);int pn=*(u16*)(eh+44);for(int i=0;i<pn;i++){u32 p[8];fseek(f,ph+i*32,0);fread(p,4,8,f);if(p[0]!=1||!p[4])continue;u8*b=malloc(p[4]);fseek(f,p[1],0);fread(b,1,p[4],f);if(uw(U,p[2],b,p[4]))fprintf(stderr,"seg %08x %x fora\n",p[2],p[4]);free(b);}fclose(f);
   A_st=sym(v[4],"st");A_ram=sym(v[4],"ram");A_enter=sym(v[4],"x_enter");A_exec=sym(v[4],"a_exec");const char*z[]={"32","16","8"};for(int k=0;k<3;k++){char b[20];sprintf(b,"a_rd%s",z[k]);A_rd[k]=sym(v[4],b);sprintf(b,"a_wr%s",z[k]);A_wr[k]=sym(v[4],b);}
   u32 pm=sym(v[4],"pmap"),ha=0,cb=sym(v[4],"codebuf");for(u32 i=0;i<4096;i++){u32 q=0x10000000+i*4096;uw(U,pm+i*4,&q,4);}ha=0x03740000;uw(U,ha,hasht,HASHB);uw(U,sega[0],segi,sega[1]);uw(U,sega[2],segn,sega[3]);uw(U,cb,codebuf,sizeof codebuf);uw(U,A_ram,ram,0x80000);
   uw(U,A_st+100,&pm,4);uw(U,A_st+112,&ha,4);u32 dl=A_ram-0x02000000;uw(U,A_st+120,&dl,4);
   size_t hh;for(int k=0;k<3;k++){uh(U,&hh,4,hk,0,A_rd[k]&~1u,A_rd[k]&~1u);uh(U,&hh,4,hk,0,A_wr[k]&~1u,A_wr[k]&~1u);A_rd[k]&=~1u;A_wr[k]&=~1u;}uh(U,&hh,4,hk,0,A_exec&~1u,A_exec&~1u);A_exec&=~1u;}
  u32 e0=0,i0=0;for(int k=0;k<N;k++){memset(slc,0,sizeof slc);u32 in0=icount,ch0=n_chr;static u32*pb;if(getenv("HOTF")){if(!pb)pb=calloc(30000,4);memcpy(pb,bcount,120000);}gk(k);run_frame();gk2();if(getenv("HOTF")&&strstr(getenv("HOTF"),({static char q[12];sprintf(q,"%d",frame);q;}))){printf("== %d\n",frame);for(int z=0;z<7;z++){int m=0;u32 mv=0;for(int i=0;i<nb;i++){u32 w=(bcount[i]-pb[i])*(btab[i*3+2]>>16);if(w>mv)mv=w,m=i;}printf("%08x x%u n%u = %u\n",btab[m*3],bcount[m]-pb[m],btab[m*3+2]>>16,mv);pb[m]=bcount[m];}}sim_frame();CHRIDLE;if(getenv("SLOW")){printf("%d i%u chr%u",frame,icount-in0,n_chr-ch0);for(int w=0;w<2;w++)for(int a=0;a<256;a++){u32 v=slc[w][a][0]+slc[w][a][1];if(v>99)printf(" %c%02x:%u",w?'W':'R',a,v);}printf("\n");}if(getenv("DUMP")&&frame%60==0){char dn[99];sprintf(dn,"%s/d%05d.ram",getenv("DUMP"),frame);FILE*g=(fopen)(dn,"wb");fwrite(ram,1,0x80000,g);fclose(g);}if(getenv("HASH")){u32 h=0;for(int q=0;q<0x20000;q++)h=h*31+pal[q];for(int q=0;q<0x10000;q++)h=h*31+ssr[q];for(int q=0;q<0x20000;q++)h=h*31+((u32*)spr)[q];printf("%d %08x %08x\n",frame,ram_hash(),h);}e0=n_exit;i0=n_interp;{static u32 a,b;if(getenv("SDS"))printf("%u %u\n",n_page-a,n_gpage-b);a=n_page;b=n_gpage;}
    if(lock){u8*r=M2+(A_ram-0x02000000);if(every==1){for(int q=0;q<nw_;q++)if(!wlog[q].used)apply(wlog+q);nw_=0;if(memcmp(r,ram,0x80000)){for(int q=0;q<0x80000;q+=4)if(*(u32*)(r+q)!=*(u32*)(ram+q)){fprintf(stderr,"RAM difere em %08x q%d\n",0x2000000+q,frame);break;}return 3;}}else memcpy(r,ram,0x80000);}}
  if(getenv("CHR")){CHRDRAIN;for(int b=0;b<128;b++)if(!cused[b])claim(b);FILE*g=(fopen)(getenv("CHR"),"wb");fwrite(chr,1,0x800000,g);fclose(g);}sim_end();if(getenv("SDS"))return 0;
  int cov=0;for(int i=0;i<nb;i++)cov+=bcount[i]>0;fprintf(stderr,"lacos %u esperas %u | ok %d quadros, %llu blocos conferidos, %d de %d blocos cobertos, interp %u\n",n_idm,n_per,N,checked,cov,nb,n_interp);return 0;}
