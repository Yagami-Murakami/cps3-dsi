// WD33C93 (select-and-transfer, PIO) + leitor de CD minimo. Os setores vem de sd:/sf3dsi/cd.bin, extraido do disco do usuario por tools/make_sd.py:
// u32 total de setores, u32 quantos setores guardados, e para cada um u32 endereco + 2048 bytes. So a conferencia de disco da BIOS le o CD.
static u8 sr_[32],sq[4096];static u32 sa,sn,sp_,isosec,ncd,sc_miss;static int sint,sact;static u8*cdb;
static void scsi_init(void){FILE*f=fopen("sd:/sf3dsi/cd.bin","rb");u32 h[2];if(!f)return;if(fread(h,1,8,f)==8&&h[1]<=16){isosec=h[0];ncd=h[1];cdb=malloc(ncd*2052);if(fread(cdb,2052,ncd,f)!=ncd)ncd=0;}fclose(f);}
static void sfin(void){sact=0;sint=1;sr_[0x17]=0x16;sr_[0x10]=0x60;}
static void cdrd(u32 l,u8*d){for(u32 i=0;i<ncd;i++){u8*q=cdb+i*2052;if((q[0]|q[1]<<8|q[2]<<16|(u32)q[3]<<24)==l){memcpy(d,q+4,2048);return;}}memset(d,0,2048);sc_miss++;}
static void cdcmd(void){u8*c=sr_+3;memset(sq,0,256);sn=sp_=0;u32 tc=sr_[0x12]<<16|sr_[0x13]<<8|sr_[0x14];sr_[0x0f]=0;
  if((sr_[0x15]&7)!=1){sint=1;sr_[0x17]=0x42;return;}
  switch(c[0]){
   case 0x12:sq[0]=5;sq[1]=0x80;sq[2]=2;sq[4]=31;memcpy(sq+8,"GENERIC CD-ROM          1.0 ",28);sn=c[4];break;
   case 0x03:sq[0]=0x70;sq[7]=10;sn=c[4];break;
   case 0x25:{u32 l=isosec-1;sq[0]=l>>24;sq[1]=l>>16;sq[2]=l>>8;sq[3]=l;sq[6]=8;sn=8;}break;
   case 0x08:case 0x28:{u32 l=c[0]==8?((c[1]&31)<<16|c[2]<<8|c[3]):(u32)c[2]<<24|c[3]<<16|c[4]<<8|c[5],k=c[0]==8?c[4]:c[7]<<8|c[8];if(k>2){k=2;sc_miss++;}for(u32 i=0;i<k;i++)cdrd(l+i,sq+i*2048);sn=k*2048;}break;
   case 0x1a:sq[0]=11;sn=c[4];break;case 0x15:sn=c[4];break;
   case 0x43:sq[1]=0x12;sq[2]=sq[3]=1;sq[5]=0x14;sq[6]=1;sq[13]=0x14;sq[14]=0xaa;sq[16]=isosec>>24;sq[17]=isosec>>16;sq[18]=isosec>>8;sq[19]=isosec;sn=20;break;
   case 0x42:sq[1]=0x15;sn=c[8];break;}
  if(sn>tc)sn=tc;if(sn)sact=1;else sfin();}
static u32 scsir(int data){if(!data)return(sint?0x80:0)|(sact?0x21:0);
  u32 r=sa;if(r==0x19){u8 v=0;if(sact){v=sq[sp_++&4095];if(sp_>=sn)sfin();}return v;}
  u8 v=sr_[r&31];if(r==0x17){sint=0;if(v==0x16){sr_[0x17]=0x85;sint=1;}}if(r!=0x18)sa=(sa+1)&31;return v;}
static void scsiw(int data,u8 v){if(!data){sa=v&31;return;}
  if(sa==0x19){if(sact){sq[sp_++&4095]=v;if(sp_>=sn)sfin();}return;}
  sr_[sa]=v;if(sa==0x18){if(v==0){int o=sr_[0];memset(sr_,0,32);sr_[0]=o;sr_[0x17]=(o&8)?1:0;sint=1;sact=0;}else if(v==8||v==9)cdcmd();}
  else sa=(sa+1)&31;}
