// Registra os acessos do interpretador para conferir o codigo recompilado
typedef struct{u32 a,v;u8 sz;u8 used;}Acc; static Acc rlog[8192],wlog[8192];static int nr_,nw_;static s32 cycdummy,*cycp=&cyc;
static u32 h_r(u32 a,int z){u32 v=z==4?rd32(a):z==2?rd16(a):rd8(a);if(nr_<8192)rlog[nr_++]=(Acc){a,v,z,0};return v;}
static void h_w(u32 a,u32 v,int z){if(nw_<8192)wlog[nw_++]=(Acc){a,z==4?v:z==2?v&0xffff:v&0xff,z,0};if(z==4)wr32(a,v);else if(z==2)wr16(a,v);else wr8(a,v);}
#define rd32(a) h_r(a,4)
#define rd16(a) h_r(a,2)
#define rd8(a) h_r(a,1)
#define wr32(a,v) h_w(a,v,4)
#define wr16(a,v) h_w(a,v,2)
#define wr8(a,v) h_w(a,v,1)
#define cyc (*cycp)
