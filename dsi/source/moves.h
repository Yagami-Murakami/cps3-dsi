// Golpes dos lutadores para o painel de toque. Tabela propria; cada comando e conferido no proprio jogo por tools/golpes.sh.
#pragma once
enum{QCF,DP,QCB,RDP,HCF,HCB,SPIN,SPIN2,QCF2,CHG_BF,CHG_DU,AIR_QCF,AIR_QCB,AIR_QCF2,DIVE,MASH,TELE_F,TELE_B,RAGE,KKZ};
enum{BP,BK};
typedef struct{const char*name;unsigned char mot,btn,sa,noex;}Move; // sa: 0 golpe, 1-3 Super Art, 4 Super de qualquer Art (gasta tudo)
typedef struct{const char*name;const Move*m;unsigned char n;}Fighter;
#define MV(n) static const Move n[]
MV(mAlex)={{"FLASH CHOP",QCF,BP},{"POWER BOMB",HCB,BP,0,1},{"SPIRAL DDT",HCB,BK,0,1},{"AIR KNEE",DP,BK},{"AIR STAMPEDE",CHG_DU,BK},{"SLASH ELBOW",CHG_BF,BK},{"HYPER BOMB",SPIN,BP,1},{"BOOMER.RAID",QCF2,BP,2},{"STUN GUN",QCF2,BP,3}};
MV(mRyu)={{"HADOKEN",QCF,BP},{"SHORYUKEN",DP,BP},{"TATSUMAKI",QCB,BK},{"JOUDAN KICK",HCF,BK},{"TATSU AEREO",AIR_QCB,BK},{"SHINKU HADOU",QCF2,BP,1},{"SHIN SHORYU",QCF2,BP,2},{"DENJIN HADOU",QCF2,BP,3}};
MV(mYun)={{"ZESSHOU",QCF,BP},{"TETSUZANKOU",DP,BP},{"NISHOUKYAKU",DP,BK},{"KOBOKUSHI",QCB,BP,0,1},{"ZENPOU",HCB,BK,0,1},{"RAIGEKI",DIVE,BK,0,1},{"YOU HOU",QCF2,BP,1},{"SOURAI",QCF2,BP,2},{"GENEI JIN",QCF2,BP,3}};
MV(mDudley)={{"MACHINE GUN",HCF,BP},{"JET UPPER",DP,BP},{"CROSS COUNT.",HCB,BP,0,1},{"SHORT SWING",HCB,BK},{"DUCKING",HCF,BK,0,1},{"ROCKET UPPER",QCF2,BP,1},{"ROLL.THUNDER",QCF2,BP,2},{"CORKSCREW",QCF2,BP,3}};
MV(mNecro)={{"DENJI BLAST",DP,BP,0,1},{"TORNADO HOOK",HCF,BP},{"FLYING VIPER",QCB,BP},{"RISING COBRA",QCB,BK},{"SNAKE FANG",HCF,BK,0,1},{"MAGNETIC ST.",QCF2,BP,1},{"SLAM DANCE",QCF2,BP,2},{"ELEC.SNAKE",QCF2,BP,3}};
MV(mHugo)={{"GIANT PALM",QCB,BP},{"LARIAT",QCF,BK},{"MOONSAULT",SPIN,BP,0,1},{"MEAT SQUASH",SPIN,BK,0,1},{"BACKBREAKER",DP,BK,0,1},{"ULTRA THROW",HCB,BK,0,1},{"GIGAS BREAK.",SPIN2,BP,1},{"MEGATON PR.",QCF2,BK,2},{"HAMMER MT.",QCF2,BP,3}};
MV(mIbuki)={{"KUNAI AEREO",AIR_QCF,BP},{"KUBI ORI",QCF,BP},{"TSUJI GOE",DP,BP,0,1},{"KAZEKIRI",DP,BK},{"TSUMUJI",QCB,BK},{"HIEN",RDP,BK},{"KASUMI GAKE",QCF,BK,0,1},{"RAIDA",HCB,BP,0,1},{"KASUMI SUZ.",AIR_QCF2,BP,1},{"YOROI TOOSHI",QCF2,BP,2},{"YAMI SHIGURE",QCF2,BP,3}};
MV(mElena)={{"SCRATCH WH.",DP,BK},{"RHINO HORN",HCF,BK},{"MALLET SMASH",HCB,BP},{"SPIN SCYTHE",QCB,BK},{"LYNX TAIL",RDP,BK},{"SPIN.BEAT",QCF2,BK,1},{"BRAVE DANCE",QCF2,BK,2},{"HEALING",QCF2,BP,3}};
MV(mOro)={{"NICHIRIN",CHG_BF,BP},{"ONIYANMA",CHG_DU,BP},{"JINCHUU W.",QCF,BK},{"NIOU RIKI",HCB,BP,0,1},{"KISHINRIKI",QCF2,BP,1},{"YAGYOU DAMA",QCF2,BP,2},{"TENGU STONE",QCF2,BP,3}};
MV(mYang)={{"TOUROU ZAN",QCF,BP},{"SENKYUUTAI",QCF,BK},{"KAIHOU",DP,BK,0,1},{"BYAKKO",QCB,BP,0,1},{"ZENPOU",HCB,BK,0,1},{"RAIGEKI",DIVE,BK,0,1},{"RAISHIN",QCF2,BP,1},{"TENSHIN S.",QCF2,BK,2},{"SEIEI ENBU",QCF2,BP,3}};
MV(mKen)={{"HADOKEN",QCF,BP},{"SHORYUKEN",DP,BP},{"TATSUMAKI",QCB,BK},{"TATSU AEREO",AIR_QCB,BK},{"SHORYU REPPA",QCF2,BP,1},{"SHINRYUKEN",QCF2,BK,2},{"SHIPPU JINR.",QCF2,BK,3}};
MV(mSean)={{"SEAN TACKLE",HCF,BP},{"DRAGON SMASH",DP,BP},{"TORNADO",QCB,BK},{"RYUUBIKYAKU",QCF,BK},{"ZENTEN",QCB,BP,0,1},{"HADOU BURST",QCF2,BP,1},{"SHORYU CANN.",QCF2,BP,2},{"HYPER TORN.",QCF2,BP,3}};
MV(mUrien)={{"MET.SPHERE",QCF,BP},{"CHARIOT",CHG_BF,BK},{"KNEE DROP",CHG_DU,BK},{"HEADBUTT",CHG_DU,BP},{"TYRANT",QCF2,BP,1},{"TEMPORAL TH.",QCF2,BP,2},{"AEGIS",QCF2,BP,3}};
MV(mGouki)={{"GOU HADOKEN",QCF,BP,0,1},{"SHAKUNETSU",HCB,BP,0,1},{"GOU SHORYU",DP,BP,0,1},{"TATSUMAKI",QCB,BK,0,1},{"HYAKKISHUU",DP,BK,0,1},{"ZANKUU AEREO",AIR_QCF,BP,0,1},{"ASHURA >",TELE_F,BP,0,1},{"ASHURA <",TELE_B,BP,0,1},{"MES.HADOU",QCF2,BP,1},{"MES.SHORYU",QCF2,BP,2},{"MES.GOURASEN",QCF2,BK,3},{"SHUN GOKU S.",RAGE,BP,4},{"KONGOU KOKU.",KKZ,BP,4}};
MV(mChun)={{"KIKOKEN",HCF,BP},{"HYAKURETSU",MASH,BK,0,1},{"HAZANSHUU",HCB,BK},{"SPIN BIRD",CHG_DU,BK},{"KIKOSHOU",QCF2,BP,1},{"HOUYOKU SEN",QCF2,BK,2},{"TENSEI RANKA",QCF2,BK,3}};
MV(mMakoto)={{"HAYATE",QCF,BP},{"FUKIAGE",DP,BP},{"OROSHI",QCB,BP},{"KARAKUSA",HCB,BK,0,1},{"TSURUGI AER.",AIR_QCB,BK},{"SEICHUUSEN",QCF2,BP,1},{"ABARE TOSAN.",QCF2,BK,2},{"TANDEN RENKI",QCF2,BP,3}};
MV(mQ)={{"DASH HEAD",CHG_BF,BP},{"DASH LEG",CHG_BF,BK},{"BARRAGE",QCB,BP},{"CAPTURE",HCB,BK,0,1},{"CRIT.COMBO",QCF2,BP,1},{"DEADLY DBL",QCF2,BP,2},{"TOTAL DESTR.",QCF2,BP,3}};
MV(mTwelve)={{"N.D.L.",QCF,BP},{"A.X.E.",QCB,BP},{"D.R.A. AEREO",AIR_QCB,BK},{"X.N.D.L.",QCF2,BP,1},{"X.F.L.A.T.",AIR_QCF2,BK,2},{"X.C.O.P.Y.",QCF2,BP,3}};
MV(mRemy)={{"LUZ ALTA",CHG_BF,BP},{"LUZ BAIXA",CHG_BF,BK},{"RISING RAGE",CHG_DU,BK},{"COLD BLUE",QCB,BK},{"LUZ JUSTICE",QCF2,BP,1},{"SUPREME RAGE",QCF2,BK,2},{"BLUE NOCT.",QCF2,BK,3}};
#undef MV
#define FT(n,m) {n,m,sizeof m/sizeof*m}
static const Fighter fighters[21]={{"GILL",0,0},FT("ALEX",mAlex),FT("RYU",mRyu),FT("YUN",mYun),FT("DUDLEY",mDudley),FT("NECRO",mNecro),FT("HUGO",mHugo),FT("IBUKI",mIbuki),FT("ELENA",mElena),FT("ORO",mOro),FT("YANG",mYang),FT("KEN",mKen),FT("SEAN",mSean),FT("URIEN",mUrien),FT("AKUMA",mGouki),FT("AKUMA",mGouki),FT("CHUN-LI",mChun),FT("MAKOTO",mMakoto),FT("Q",mQ),FT("TWELVE",mTwelve),FT("REMY",mRemy)};
#undef FT
// passos: direcoes relativas ao adversario + botoes
enum{Fw=1,Bk=2,Dn=4,Up=8,ATK=16,ALL=32,LPB=64,LKB=128,HPB=256};
typedef struct{unsigned short b,n;}Step;
static Step steps[40];static int nstep;
static void ad(int b,int n){if(nstep<40){steps[nstep].b=b;steps[nstep++].n=n;}}
static const unsigned char ring8[8]={Fw,Dn|Fw,Dn,Dn|Bk,Bk,Up|Bk,Up,Up|Fw};
static void mk_steps(int mot){nstep=0;ad(0,2);switch(mot){
  case AIR_QCF:ad(Up|Fw,4);ad(0,8);case QCF:ad(Dn,2);ad(Dn|Fw,2);ad(Fw|ATK,3);break;
  case AIR_QCB:ad(Up|Fw,4);ad(0,8);case QCB:ad(Dn,2);ad(Dn|Bk,2);ad(Bk|ATK,3);break;
  case DP:ad(Fw,2);ad(Dn,2);ad(Dn|Fw|ATK,3);break;
  case RDP:ad(Bk,2);ad(Dn,2);ad(Dn|Bk|ATK,3);break;
  case HCF:ad(Bk,2);ad(Dn|Bk,2);ad(Dn,2);ad(Dn|Fw,2);ad(Fw|ATK,3);break;
  case HCB:ad(Fw,2);ad(Dn|Fw,2);ad(Dn,2);ad(Dn|Bk,2);ad(Bk|ATK,3);break;
  // 360: 2 quadros por direcao e botao antes de sair do chao. 720: gira durante a recuperacao de um soco fraco, senao o lutador pula.
  case SPIN:for(int i=0;i<6;i++)ad(ring8[i],2);ad(Up|ATK,3);break;
  case SPIN2:ad(LPB,2);for(int i=0;i<16;i++)ad(ring8[i&7],2);ad(Fw|ATK,3);break;
  case AIR_QCF2:ad(Up|Fw,4);ad(0,4);case QCF2:ad(Dn,2);ad(Dn|Fw,2);ad(Fw,2);ad(Dn,2);ad(Dn|Fw,2);ad(Fw|ATK,3);break;
  case CHG_BF:ad(Bk,56);ad(Fw|ATK,3);break;
  case CHG_DU:ad(Dn,56);ad(Up|ATK,3);break;
  case DIVE:ad(Up|Fw,4);ad(0,16);ad(Dn|Fw|ATK,3);break;
  case MASH:for(int k=0;k<7;k++){ad(ATK,2);ad(0,2);}break;
  case TELE_F:ad(Fw,2);ad(Dn,2);ad(Dn|Fw|ALL,3);break;
  case TELE_B:ad(Bk,2);ad(Dn,2);ad(Dn|Bk|ALL,3);break;
  case RAGE:ad(LPB,2);ad(0,3);ad(LPB,2);ad(0,3);ad(Fw,3);ad(LKB,2);ad(HPB,3);break;
  case KKZ:ad(Dn,3);ad(0,3);ad(Dn,3);ad(0,3);ad(Dn|ALL,3);break;}
  ad(0,2);}
// bits de um passo -> teclas do DS. str: forca 0-2; ex: dois botoes juntos
static unsigned move_keys(int b,int btn,int str,int ex,int right){static const unsigned short T[2][3]={{0x800,0x400,0x200},{2,1,0x100}};const unsigned short*q=T[btn==BK];unsigned h=0;
  if(b&Fw)h|=right?0x10:0x20;if(b&Bk)h|=right?0x20:0x10;if(b&Dn)h|=0x80;if(b&Up)h|=0x40;if(b&ATK)h|=ex?q[0]|q[1]:q[str];if(b&ALL)h|=q[0]|q[1]|q[2];
  if(b&LPB)h|=T[0][0];if(b&LKB)h|=T[1][0];if(b&HPB)h|=T[0][2];return h;}
