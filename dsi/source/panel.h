// Painel de golpes por toque na tela de baixo.
#pragma once
#include <nds.h>
void panel_init(void);          // liga o painel (depois do carregamento)
u32 panel_keys(u32 held);       // uma vez por quadro do jogo: teclas fisicas -> teclas a enviar
int panel_step(void);           // desenha um pedaco pendente (menos de 1 ms); 0 = nada a fazer
void panel_touch(void);         // le o toque; use depois de scanKeys()
extern int panel_on,panel_info,panel_pause; // ligado; mostrando os numeros de desempenho; jogo em pausa
void panel_dump(FILE*f);        // teste: imagem do painel + paleta
