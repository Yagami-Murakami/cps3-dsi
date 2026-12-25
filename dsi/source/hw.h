// Barramento CPS-3 para o DSi. Memorias em palavras little-endian (16 bits em a^2, 8 bits em a^3); chr em ordem natural (igual a textura do DS).
#pragma once
#define NOINLINE __attribute__((noinline))
#include <nds.h>
#include <stdio.h>
#include <string.h>
typedef s64 cyc_t;
#define BS32 __builtin_bswap32
#ifndef NF0
#define NF0 440   // cache do SD: paginas fixas de 4 KB (programa e graficos juntos); blocos livres da RAM grafica entram como paginas extras
#endif
// Vetores grandes ficam depois do codigo proprio do DSi (.twl, que inclui a leitura do SD). Assim esse codigo fica no comeco da RAM,
// onde os carregadores de homebrew o entregam; na V0.6 ele ia para 0x02E60564, depois de 14 MB de vetores.
#ifdef HOSTPC
#define BIG
#else
#define BIG __attribute__((section(".twl_bss.big")))
#endif
#define CODEMAX (1700*1024) // codigo ARM gerado no PC
typedef struct{u32 r[16],sr,t,pr,gbr,vbr,mach,macl,pc;s32 budget;void*pmap;u32 tmp0,tmp1;const u32*hash;u32 starve;u32 delta;}State; // deslocamentos usados por stubs.s e recomp.py
extern State st;
#define R st.r
#define PC st.pc
#define PR st.pr
#define SR st.sr
#define GBR st.gbr
#define VBR st.vbr
#define MACH st.mach
#define MACL st.macl
extern u32 icount,n_exit,n_interp; extern s32 cyc; extern int use_aot; extern int frame;
extern u8 ram[],spr[],chr[]; extern u16 pal[]; extern u8 misc[];
extern u16*tslot,pslot[512]; // posicao na VRAM; bit 15 = precisa reenviar (0xffff = fora da VRAM)
extern u8 ssr[]; extern u64 ssmd;extern u32 sstd[16],sspd,ssreg[16],n_claim; void claim(u32 b);void chr_need(u32 a,u32 b);int chr_step(void);u32 jq_len(void);int pf_step(void);void pf_boot(void);void rot_load(const char*n);u32 rot_keys(void);extern u32 cowb[1024];extern volatile u32 pend;void cow(u32 t);void set_keys(u32 h);extern u32 n_pf;extern u32 n_forced,tk_idle; extern u8 cused[128];
extern u32 tk_dma,tk_sd,tk_build,n_chr,n_sd,n_page,n_gpage;
void load_code(void);void nw_init(void);extern int nwok;extern u8*nwb;extern u32 misl[24],n_per;
// NWRAM do ARM9 (512 KB, 32 bits, bem mais rapida que a RAM principal): 0x03700000 = codigo quente, 0x03740000 (nwb) = tabela de saltos, vagas dos blocos e listas de desenho
#define NWST ((u8*)0x03720000) // 2 x 64 KB: blocos preparados para a copia por DMA no VBlank (quadro a caminho da tela e quadro em montagem)
#define NWST_N 256
#define NWB_HASH 0
#define NWB_TSLOT 0x20000
#define NWB_LIST 0x30000
u32 ram_hash(void);void hw_init(void); void run_frame(void); void build_list(void); void set_inputs(u32 in,u32 ex);
void snd_key(u32 k);void snd_commit(void);extern u32 tk_snd,n_sndload,n_sndfail,n_sndlate,n_sndq;int snd_step(void);
extern void fatal(const char*);
static inline u32 ticks(void){return cpuGetTiming();}
