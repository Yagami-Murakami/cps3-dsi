// ARM7: nucleo minimo do sistema + aplicacao dos comandos de som no VBlank
#include <nds.h>
#include "../source/snd.h"
static SCmd*volatile cmd;static u32 seq;
static void onaddr(void*a,void*u){(void)u;cmd=(SCmd*)a;seq=cmd->seq;cmd->done=seq;}
static void apply(void){SCmd*c=cmd;if(!c)return;
  if(c->capbuf&&!c->ack){REG_SNDCAP0DAD=c->capbuf;REG_SNDCAP0LEN=c->caplen/4;REG_SNDCAP1DAD=c->capbuf+c->caplen;REG_SNDCAP1LEN=c->caplen/4;REG_SOUNDXCNT(1)=0;REG_SOUNDXCNT(3)=0;REG_SOUNDXTMR(1)=REG_SOUNDXTMR(3)=(u16)-512;REG_SOUNDXCNT(1)=REG_SOUNDXCNT(3)=0;REG_SNDCAP0CNT=0x80;REG_SNDCAP1CNT=0x80;c->ack=1;}
  static u32 mudo;if(c->mudo!=mudo){mudo=c->mudo;if(mudo)REG_SOUNDCNT&=~0x7f;else REG_SOUNDCNT|=0x7f;}
  // um quadro de comandos por VBlank; se acumular 3 ou mais, recupera um extra
  u32 n=c->seq-seq;if(!n)return;if(n>SNDQ){seq=c->seq-SNDQ;n=SNDQ;}for(n=n>2?2:1;n--;seq++){SVoice*vs=c->v[seq%SNDQ];
  for(int i=0;i<16;i++){SVoice*v=vs+i;u32 a=v->act;if(!a||(c->capbuf&&(i==1||i==3)))continue;
    if(a&2){REG_SOUNDXCNT(i)=0;continue;}
    if(a&1){REG_SOUNDXCNT(i)=0;REG_SOUNDXSAD(i)=v->sad;REG_SOUNDXPNT(i)=v->pnt;REG_SOUNDXLEN(i)=v->len;REG_SOUNDXTMR(i)=v->tmr;REG_SOUNDXCNT(i)=v->cnt|v->vol|(u32)v->pan<<16|SOUNDXCNT_ENABLE;}
    else{REG_SOUNDXTMR(i)=v->tmr;*(vu16*)&REG_SOUNDXCNT(i)=v->vol;REG_SOUNDXPAN(i)=v->pan;}}}
  c->done=seq;}
static void vbl(void){apply();inputGetAndSend();}
int main(void){enableSound();readUserSettings();ledBlink(0);touchInit();irqInit();fifoInit();systemCounterSetup();installSoundFIFO();installSystemFIFO();
  fifoSetAddressHandler(SND_FIFO,onaddr,0);setPowerButtonCB(0);initClockIRQSystemTask();irqSet(IRQ_VBLANK,vbl);irqEnable(IRQ_VBLANK);
  while(1)cothread_yield_irq(IRQ_VBLANK);}
