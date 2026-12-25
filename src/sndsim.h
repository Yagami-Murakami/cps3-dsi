// So no PC: (1) referencia do chip do CPS-3, com cada evento no seu ciclo; (2) modelo dos 16 canais do DS alimentado pelos mesmos comandos enviados ao ARM7. WAV=prefixo grava os dois.
#define ORATE 32768
static SCmd scmd;static int fr0_;static double rfps=59.5907;static s16*wr_,*wd_;static u32 nwr,nwd,wcap,smask=0xffff;static u32 rkey;static double rpos[16];static int rclip,dclip;
static s16 clip(double v,int*n){if(v>32767){(*n)++;v=32767;}if(v<-32768){(*n)++;v=-32768;}return(s16)v;}
static void ref_to(u32 n){if(!wr_)return;if(n>wcap)n=wcap;for(;nwr<n;nwr++){double L=0,Rr=0;for(int v=0;v<16;v++)if(rkey>>v&1){u32 s=sw16(VREG(v,1))-0x400000,e=sw16(VREG(v,5))-0x400000,lp=((VREG(v,3)&0xffff)|VREG(v,4)<<16)-0x400000,st_=VREG(v,3)>>16;
    if(s>=0x4000000||e>0x4000000||e<=s)continue;
    if(s+rpos[v]>=e){if((VREG(v,2)&1)&&lp<e&&lp>=s)rpos[v]-=e-lp;else{rkey&=~(1u<<v);continue;}if(s+rpos[v]>=e){rkey&=~(1u<<v);continue;}}
    int x=(s8)G((s+(u32)rpos[v])^1);rpos[v]+=st_*37286.8924/4096/ORATE;if(!(smask>>v&1))continue;u32 vo=VREG(v,7);L+=x*256.0*(s16)vo/65536;Rr+=x*256.0*(s16)(vo>>16)/65536;}
  wr_[nwr*2]=clip(L,&rclip);wr_[nwr*2+1]=clip(Rr,&rclip);}}
static double nowt(void){return(frame-fr0_+(double)cyc/419530);}
static void ref_sync(void){ref_to((u32)(nowt()*ORATE/rfps));}
static void ref_key(u32 k){static u32 old;for(int v=0;v<16;v++)if((k&~old)>>v&1)rpos[v]=0;rkey=(rkey&k)|(k&~old);old=k;}
static struct{u32 on;double p;SVoice o;}ch[16];
static void sim_init(void){if(getenv("RFPS"))rfps=atof(getenv("RFPS"));if(getenv("SMASK"))smask=strtoul(getenv("SMASK"),0,16);fr0_=frame;wcap=ORATE*60;if(getenv("WAV")){wr_=calloc(wcap,4);wd_=calloc(wcap,4);}snd_init(&scmd);ref_key(BS32(*(u32*)(snd+0x200))>>16);}
static void sim_frame(void){snd_commit();for(int i=0;i<16;i++){SVoice*v=scmd.v[(scmd.seq-1)%SNDQ]+i;if(v->act&2)ch[i].on=0;else if(v->act){if(v->act&1){ch[i].on=1;ch[i].p=0;ch[i].o=*v;}ch[i].o.tmr=v->tmr;ch[i].o.vol=v->vol;ch[i].o.pan=v->pan;}}
  if(!wd_)return;u32 n=(u32)((frame-fr0_+1)*(double)ORATE/rfps);if(n>wcap)n=wcap; // aplicado no VBlank seguinte
  if(!nwd)nwd=(u32)(ORATE/rfps);
  for(;nwd<n;nwd++){double L=0,Rr=0;for(int i=0;i<16;i++)if(ch[i].on){SVoice*o=&ch[i].o;double lp=o->pnt*4.0,ln=o->len*4.0;if(ch[i].p>=lp+ln){if(o->cnt>>27&1)ch[i].p-=ln;else{ch[i].on=0;continue;}}
      int x=(s8)pool[o->sad+(u32)ch[i].p];ch[i].p+=16756991.0/(65536-o->tmr)/ORATE;if(!(smask>>i&1))continue;static const int dv[4]={1,2,4,16};double g=x*256.0*((o->vol&127)==127?128:o->vol&127)/128/dv[o->vol>>8];int pn=o->pan==127?128:o->pan;L+=g*(128-pn)/128;Rr+=g*pn/128;}
    wd_[nwd*2]=clip(L,&dclip);wd_[nwd*2+1]=clip(Rr,&dclip);}}
static void wav(const char*n,s16*d,u32 c){FILE*f=(fopen)(n,"wb");u32 h[11]={0x46464952,36+c*4,0x45564157,0x20746d66,16,0x00020001,ORATE,ORATE*4,0x00100004,0x61746164,c*4};fwrite(h,1,44,f);fwrite(d,4,c,f);fclose(f);}
static void sim_end(void){if(!wr_)return;ref_to((u32)((frame-fr0_)*(double)ORATE/rfps));char b[300];sprintf(b,"%s_ref.wav",getenv("WAV"));wav(b,wr_,nwr);sprintf(b,"%s_ds.wav",getenv("WAV"));wav(b,wd_,nwd);fprintf(stderr,"som: amostras carregadas %u, falhas %u, atrasos %u, saturados ref %d ds %d\n",n_sndload,n_sndfail,n_sndlate,rclip,dclip);}
