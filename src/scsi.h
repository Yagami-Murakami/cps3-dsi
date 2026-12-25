// WD33C93 (modo select-and-transfer, PIO) + CD-ROM SCSI minimo lendo a imagem do usuario. Codigo proprio.
static u8 sr_[32],sq[0x40000];static u32 sa,sn,sp_;static int sint,sact,sin_;static FILE*iso;static u32 isosec;static int sclog=80;
static void sfin(void){sact=0;sint=1;sr_[0x17]=0x16;sr_[0x10]=0x60;}
static void scmd(void){ u8*c=sr_+3; memset(sq,0,256); sn=0;sp_=0;sin_=1; u32 tc=sr_[0x12]<<16|sr_[0x13]<<8|sr_[0x14]; sr_[0x0f]=0;
  if(sclog-->0)fprintf(stderr,"[f%d] scsi id%d cdb %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x tc=%u\n",frame,sr_[0x15],c[0],c[1],c[2],c[3],c[4],c[5],c[6],c[7],c[8],c[9],tc);
  if((sr_[0x15]&7)!=1){sint=1;sr_[0x17]=0x42;return;}
  switch(c[0]){
   case 0x12:sq[0]=5;sq[1]=0x80;sq[2]=2;sq[4]=31;memcpy(sq+8,"GENERIC CD-ROM          1.0 ",28);sn=c[4];break;
   case 0x03:sq[0]=0x70;sq[7]=10;sn=c[4];break;
   case 0x25:{u32 l=isosec-1;sq[0]=l>>24;sq[1]=l>>16;sq[2]=l>>8;sq[3]=l;sq[6]=8;sn=8;}break;
   case 0x08:case 0x28:{u32 l=c[0]==8?((c[1]&31)<<16|c[2]<<8|c[3]):(u32)c[2]<<24|c[3]<<16|c[4]<<8|c[5],k=c[0]==8?c[4]:c[7]<<8|c[8];if(k>128)k=128;_fseeki64(iso,(s64)l*2048,0);fread(sq,2048,k,iso);sn=k*2048;}break;
   case 0x1a:sq[0]=11;sn=c[4];break; case 0x15:sin_=0;sn=c[4];break;
   case 0x43:sq[1]=0x12;sq[2]=sq[3]=1;sq[5]=0x14;sq[6]=1;sq[13]=0x14;sq[14]=0xaa;sq[16]=isosec>>24;sq[17]=isosec>>16;sq[18]=isosec>>8;sq[19]=isosec;sn=20;break;
   case 0x42:sq[1]=0x15;sn=c[8];break;
   case 0:case 0x1b:case 0x1e:case 0x2b:case 0x47:case 0x48:case 0x4b:break;
   default:fprintf(stderr,"scsi cmd? %02x\n",c[0]);}
  if(sn>tc)sn=tc; if(sn){sact=1;}else sfin(); }
static u32 scsir(int data){ if(!data)return (sint?0x80:0)|(sact?0x21:0);
  u32 r=sa; if(r==0x19){u8 v=0;if(sact){v=sq[sp_++];if(sp_>=sn)sfin();}return v;}
  u8 v=sr_[r&31]; if(r==0x17){sint=0;if(v==0x16){sr_[0x17]=0x85;sint=1;}} if(r!=0x18)sa=(sa+1)&31; return v;}
static void scsiw(int data,u8 v){ if(!data){sa=v&31;return;}
  if(sa==0x19){if(sact){sq[sp_++]=v;if(sp_>=sn)sfin();}return;}
  sr_[sa]=v; if(sa==0x18){ if(v==0){int o=sr_[0];memset(sr_,0,32);sr_[0]=o;sr_[0x17]=(o&8)?1:0;sint=1;sact=0;} else if(v==8||v==9)scmd(); else if(sclog-->0)fprintf(stderr,"[f%d] wd cmd %02x\n",frame,v); }
  else sa=(sa+1)&31;}
