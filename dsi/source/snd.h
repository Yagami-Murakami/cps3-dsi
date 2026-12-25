// Som: 16 vozes PCM de 8 bits do CPS-3 mapeadas 1:1 nos 16 canais de hardware do DS. O ARM9 prepara, o ARM7 aplica no VBlank.
#pragma once
typedef struct{u32 sad,len;u16 pnt,tmr,vol;u8 pan,act;u32 cnt;}SVoice; // act: 1 iniciar, 2 parar, 4 atualizar volume/passo
#define SNDQ 8 // um conjunto de comandos por quadro; o ARM7 aplica em ordem, entao dois quadros no mesmo VBlank nao se sobrescrevem
typedef struct{volatile u32 seq,capbuf,caplen,ack,done,mudo,pad[2];SVoice v[SNDQ][16];}SCmd;
#define SND_FIFO FIFO_USER_01
