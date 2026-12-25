// Interpretador SH-2 (inclui delay slots, MAC, excecoes). Codigo proprio, a partir do manual do SH-2.
#ifndef DSI_BUILD
static u64 idle_i,poll_i;static int skipidle;static u32 pass_i;static int pass_n;static s64 skipped;static s64 next_ev(void); static u32 loop_pc,loop_h; static int loop_n;
#endif
#define T (SR&1)
#define ST(x) (SR=(SR&~1u)|((x)?1:0))
#define n ((op>>8)&15)
#define m ((op>>4)&15)
static void exec(u32 op,u32 pc);
static void slot(u32 t){u32 p=PC;PC+=2;icount++;cyc++;exec(fetch(p),p);PC=t;}
#ifdef DSI_BUILD
static void ill(u32 op,u32 pc){char b[64];sprintf(b,"ilegal %04lx em %08lx",op,pc);fatal(b);}
#else
static void ill(u32 op,u32 pc){fprintf(stderr,"ilegal %04x em %08x PR %08x f%d\n",op,pc,PR,frame);exit(3);}
#endif
#ifdef DSI_BUILD
#define back(a,b) ((void)0)
#else
static u32 regsum(void){u32 h=SR;for(int i=0;i<16;i++)h=h*31+R[i];return h;}
// laco ocioso: salto para tras com registradores identicos em 3 voltas seguidas e nenhuma escrita (heuristica de medicao)
static void back(u32 pc,u32 t){ return; if(pc-t>64)return; u32 h=regsum(); if(loop_pc==pc&&loop_h==h){if(++loop_n>=3)idle_i+=(pc-t)/2+1;}else loop_n=0; loop_pc=pc;loop_h=h;}
#endif
#ifdef DSI_BUILD
NOINLINE __attribute__((target("arm"))) // fora da ITCM: quase tudo roda recompilado, o espaco rende mais com blocos quentes
#endif
static void exec(u32 op,u32 pc){u32 a,b;s32 d;
 switch(op>>12){
 case 0:switch(op&15){
  case 2:R[n]=m==0?SR:m==1?GBR:VBR;break;
  case 3:if(m==0){a=pc+4+R[n];PR=pc+4;cyc++;slot(a);}else if(m==2){a=pc+4+R[n];cyc++;slot(a);}else ill(op,pc);break;
  case 4:wr8(R[0]+R[n],R[m]);break;case 5:wr16(R[0]+R[n],R[m]);break;case 6:wr32(R[0]+R[n],R[m]);break;
  case 7:MACL=R[n]*R[m];cyc++;break;
  case 8:if(m==0)SR&=~1u;else if(m==1)SR|=1;else MACH=MACL=0;break;
  case 9:if(m==1)SR&=~0x301u;else if(m==2)R[n]=T;break;
  case 10:R[n]=m==0?MACH:m==1?MACL:PR;break;
  case 11:if(m==0){a=PR;cyc++;slot(a);}else if(m==1){PC=pc;cyc+=2;}else{a=rd32(R[15]);R[15]+=4;b=rd32(R[15]);R[15]+=4;cyc+=3;slot(a);SR=b&0x3f3;}break;
  case 12:R[n]=(s8)rd8(R[0]+R[m]);break;case 13:R[n]=(s16)rd16(R[0]+R[m]);break;case 14:R[n]=rd32(R[0]+R[m]);break;
  case 15:{s32 x=rd32(R[n]);R[n]+=4;s32 y=rd32(R[m]);R[m]+=4;s64 r=(s64)(((u64)MACH<<32)|MACL)+(s64)x*y;if(SR&2){if(r>0x7fffffffffffLL)r=0x7fffffffffffLL;if(r<-0x800000000000LL)r=-0x800000000000LL;}MACH=r>>32;MACL=r;cyc+=2;}break;
  default:ill(op,pc);}break;
 case 1:wr32(R[n]+(op&15)*4,R[m]);break;
 case 2:switch(op&15){case 0:wr8(R[n],R[m]);break;case 1:wr16(R[n],R[m]);break;case 2:wr32(R[n],R[m]);break;
  case 4:a=R[m];R[n]-=1;wr8(R[n],a);break;case 5:a=R[m];R[n]-=2;wr16(R[n],a);break;case 6:a=R[m];R[n]-=4;wr32(R[n],a);break;
  case 7:a=R[n]>>31;b=R[m]>>31;SR=(SR&~0x301u)|a<<8|b<<9|(a^b);break;
  case 8:ST(!(R[n]&R[m]));break;case 9:R[n]&=R[m];break;case 10:R[n]^=R[m];break;case 11:R[n]|=R[m];break;
  case 12:a=R[n]^R[m];ST(!(a>>24)||!((a>>16)&255)||!((a>>8)&255)||!(a&255));break;
  case 13:R[n]=R[n]>>16|R[m]<<16;break;case 14:MACL=(u16)R[n]*(u16)R[m];break;case 15:MACL=(s16)R[n]*(s16)R[m];break;default:ill(op,pc);}break;
 case 3:switch(op&15){case 0:ST(R[n]==R[m]);break;case 2:ST(R[n]>=R[m]);break;case 3:ST((s32)R[n]>=(s32)R[m]);break;
  case 4:{u32 M=(SR>>9)&1,Q=(SR>>8)&1,oq=Q,t0;Q=R[n]>>31;R[n]=R[n]<<1|T;t0=R[n];u32 cy;if(oq==M){R[n]-=R[m];cy=R[n]>t0;}else{R[n]+=R[m];cy=R[n]<t0;}Q=Q^M^cy;SR=(SR&~0x101u)|Q<<8|(Q==M);}break;
  case 5:{u64 r=(u64)R[n]*R[m];MACH=r>>32;MACL=r;cyc++;}break;case 6:ST(R[n]>R[m]);break;case 7:ST((s32)R[n]>(s32)R[m]);break;
  case 8:R[n]-=R[m];break;case 10:a=R[n];b=a-R[m];R[n]=b-T;ST(a<b||b<R[n]);break;case 11:a=R[n];b=a-R[m];ST(((a^R[m])&(a^b))>>31);R[n]=b;break;
  case 12:R[n]+=R[m];break;case 13:{s64 r=(s64)(s32)R[n]*(s32)R[m];MACH=r>>32;MACL=r;cyc++;}break;
  case 14:a=R[n];b=a+R[m];R[n]=b+T;ST(b<a||R[n]<b);break;case 15:a=R[n];b=a+R[m];ST((~(a^R[m])&(a^b))>>31);R[n]=b;break;default:ill(op,pc);}break;
 case 4:switch(op&255){
  case 0x00:case 0x20:ST(R[n]>>31);R[n]<<=1;break;case 0x01:ST(R[n]&1);R[n]>>=1;break;case 0x21:ST(R[n]&1);R[n]=(s32)R[n]>>1;break;
  case 0x04:ST(R[n]>>31);R[n]=R[n]<<1|T;break;case 0x05:ST(R[n]&1);R[n]=R[n]>>1|R[n]<<31;break;
  case 0x24:a=R[n]>>31;R[n]=R[n]<<1|T;ST(a);break;case 0x25:a=R[n]&1;R[n]=R[n]>>1|T<<31;ST(a);break;
  case 0x08:R[n]<<=2;break;case 0x18:R[n]<<=8;break;case 0x28:R[n]<<=16;break;case 0x09:R[n]>>=2;break;case 0x19:R[n]>>=8;break;case 0x29:R[n]>>=16;break;
  case 0x10:R[n]--;ST(!R[n]);break;case 0x11:ST((s32)R[n]>=0);break;case 0x15:ST((s32)R[n]>0);break;
  case 0x02:R[n]-=4;wr32(R[n],MACH);break;case 0x12:R[n]-=4;wr32(R[n],MACL);break;case 0x22:R[n]-=4;wr32(R[n],PR);break;
  case 0x03:R[n]-=4;wr32(R[n],SR);break;case 0x13:R[n]-=4;wr32(R[n],GBR);break;case 0x23:R[n]-=4;wr32(R[n],VBR);break;
  case 0x06:MACH=rd32(R[n]);R[n]+=4;break;case 0x16:MACL=rd32(R[n]);R[n]+=4;break;case 0x26:PR=rd32(R[n]);R[n]+=4;break;
  case 0x07:SR=rd32(R[n])&0x3f3;R[n]+=4;break;case 0x17:GBR=rd32(R[n]);R[n]+=4;break;case 0x27:VBR=rd32(R[n]);R[n]+=4;break;
  case 0x0a:MACH=R[n];break;case 0x1a:MACL=R[n];break;case 0x2a:PR=R[n];break;case 0x0e:SR=R[n]&0x3f3;break;case 0x1e:GBR=R[n];break;case 0x2e:VBR=R[n];break;
  case 0x0b:a=R[n];PR=pc+4;cyc++;slot(a);break;case 0x2b:a=R[n];cyc++;slot(a);break;
  case 0x1b:a=rd8(R[n]);ST(!a);wr8(R[n],a|0x80);cyc+=3;break;
  default:if((op&15)==15){s32 x=(s16)rd16(R[n]);R[n]+=2;s32 y=(s16)rd16(R[m]);R[m]+=2;if(SR&2){s64 r=(s64)(s32)MACL+(s64)x*y;if(r>0x7fffffffLL){r=0x7fffffff;MACH|=1;}if(r<-0x80000000LL){r=-0x80000000LL;MACH|=1;}MACL=r;}else{s64 r=(s64)(((u64)MACH<<32)|MACL)+(s64)x*y;MACH=r>>32;MACL=r;}cyc+=2;}else ill(op,pc);}break;
 case 5:R[n]=rd32(R[m]+(op&15)*4);break;
 case 6:switch(op&15){case 0:R[n]=(s8)rd8(R[m]);break;case 1:R[n]=(s16)rd16(R[m]);break;case 2:R[n]=rd32(R[m]);break;case 3:R[n]=R[m];break;
  case 4:a=(s8)rd8(R[m]);if(n!=m)R[m]+=1;R[n]=a;break;case 5:a=(s16)rd16(R[m]);if(n!=m)R[m]+=2;R[n]=a;break;case 6:a=rd32(R[m]);if(n!=m)R[m]+=4;R[n]=a;break;
  case 7:R[n]=~R[m];break;case 8:a=R[m];R[n]=(a&0xffff0000)|((a&255)<<8)|((a>>8)&255);break;case 9:R[n]=R[m]>>16|R[m]<<16;break;
  case 10:a=R[m];b=0-a;R[n]=b-T;ST(0<b||b<R[n]);break;case 11:R[n]=0-R[m];break;case 12:R[n]=(u8)R[m];break;case 13:R[n]=(u16)R[m];break;case 14:R[n]=(s8)R[m];break;case 15:R[n]=(s16)R[m];break;}break;
 case 7:R[n]+=(s8)op;break;
 case 8:d=(s8)op;switch(n){case 0:wr8(R[m]+(op&15),R[0]);break;case 1:wr16(R[m]+(op&15)*2,R[0]);break;case 4:R[0]=(s8)rd8(R[m]+(op&15));break;case 5:R[0]=(s16)rd16(R[m]+(op&15)*2);break;
  case 8:ST(R[0]==(u32)d);break;case 9:if(T){a=pc+4+d*2;PC=a;cyc+=2;if(d<0)back(pc,a);}break;case 11:if(!T){a=pc+4+d*2;PC=a;cyc+=2;if(d<0)back(pc,a);}break;
  case 13:if(T){a=pc+4+d*2;cyc++;slot(a);if(d<0)back(pc,a);}break;case 15:if(!T){a=pc+4+d*2;cyc++;slot(a);if(d<0)back(pc,a);}break;default:ill(op,pc);}break;
 case 9:R[n]=(s16)rd16(pc+4+(op&255)*2);break;
 case 10:d=(s32)(op<<20)>>20;a=pc+4+d*2;cyc++;slot(a);if(d<0)back(pc,a);break;
 case 11:d=(s32)(op<<20)>>20;a=pc+4+d*2;PR=pc+4;cyc++;slot(a);break;
 case 12:a=op&255;switch(n){case 0:wr8(GBR+a,R[0]);break;case 1:wr16(GBR+a*2,R[0]);break;case 2:wr32(GBR+a*4,R[0]);break;case 3:cyc+=7;PC=pc+2;exc(a,-1);break;
  case 4:R[0]=(s8)rd8(GBR+a);break;case 5:R[0]=(s16)rd16(GBR+a*2);break;case 6:R[0]=rd32(GBR+a*4);break;case 7:R[0]=((pc+4)&~3u)+a*4;break;
  case 8:ST(!(R[0]&a));break;case 9:R[0]&=a;break;case 10:R[0]^=a;break;case 11:R[0]|=a;break;
  case 12:ST(!(rd8(GBR+R[0])&a));cyc+=2;break;case 13:b=GBR+R[0];wr8(b,rd8(b)&a);cyc+=2;break;case 14:b=GBR+R[0];wr8(b,rd8(b)^a);cyc+=2;break;case 15:b=GBR+R[0];wr8(b,rd8(b)|a);cyc+=2;break;}break;
 case 13:R[n]=rd32(((pc+4)&~3u)+(op&255)*4);break;
 case 14:R[n]=(s8)op;break;
 default:ill(op,pc);}}
#undef n
#undef m
#undef T
#undef ST
#ifndef DSI_BUILD
static void step(void){
 if(t_dma>=0&&cyc>=t_dma){t_dma=-1;dmastat&=~6;irq10=1;} if(t_spr>=0&&cyc>=t_spr){t_spr=-1;dmastat&=~1;}
 int L=(SR>>4)&15; if(irq12&&L<12)exc(70,12);else if(irq10&&L<10)exc(69,10);else if(dmairq&&L<dmalev){dmairq=0;exc(dmavec,dmalev);}
 u32 p=PC;if(dohot){u32 k=p>>29==6?0x860000+((p&0x3ff)>>1):(p&0x1fffffff)<0x80000?0x800000+((p&0x7ffff)>>1):((p>>24)&31)==6?(p&0xffffff)>>1:0x870000;hot[k]++;}
 if((p>=0x06000840&&p<0x06000e40)||(p>=0x06137d40&&p<0x06137dc0))idle_i++;else if(p<0x80000||(p>=0x06004e00&&p<0x06004e40))poll_i++;
 if(skipidle&&p==0x06000860&&R[11]==0){ // duas voltas identicas de 432 instrucoes = nada a fazer ate o proximo evento
  u32 d=(u32)icount-pass_i; pass_n=d==432?pass_n+1:0; pass_i=(u32)icount;
  if(pass_n>=2){s64 e=next_ev();if(e>cyc){skipped+=e-cyc;cyc=e;}pass_n=0;return;} }
 PC+=2;icount++;cyc++;exec(fetch(p),p);}
#endif
