# 60 FPS no DSi XL: análise de viabilidade (V0.1)

**Conclusão:** 60 FPS são plausíveis, mas ainda não demonstrados. Com interpretador são inviáveis (15 FPS medidos).
O vídeo já está perto de caber no quadro. A decisão depende de o recompilador SH-2 chegar a cerca de 16 a 19 ciclos ARM por instrução; hoje são 102.

## Como foi medido
- Jogo real (disco CAP-33S-2 do usuário), modo demonstração, em um núcleo próprio no PC e no protótipo do DSi.
- DSi: melonDS nightly em modo DSi, ARM9 a 134 MHz. **O melonDS não garante os tempos do hardware**, sobretudo faltas de cache e leitura do SD. Nada foi testado em um DSi XL físico.
- Orçamento por quadro: 16,7 ms, ou cerca de 2,24 milhões de ciclos ARM9.

## CPU SH-2
| Medida (luta, 900 quadros) | Mediana | p99 | Máximo |
|---|---|---|---|
| Instruções executadas pelo CPS-3 | ~374.600 | ~376.800 | ~386.400 |
| Instruções úteis, sem a espera do escalonador | 72.405 | 87.128 | 119.080 |

- Cerca de 80% do tempo da CPU original é espera: voltas idênticas de 432 instruções até o próximo evento.
- Pular essa espera não alterou a imagem: 45 de 45 capturas idênticas em 900 quadros. Não é frameskip.
- Mistura das instruções: ALU/mov 46%, leituras 21%, escritas 11%, literais 8%, desvios 12%, mul/div 2%.
- Código tocado em luta: ~134 KB de SH-2, contra 8 KB de cache de instruções no ARM9. **Este é o maior risco no hardware real.**

## Protótipo V0.1 no DSi emulado
| Por quadro, em µs | Luta: mediana | p95 | Máximo | Transição: mediana | Máximo |
|---|---|---|---|---|---|
| CPU SH-2 (interpretador) | 53.007 | 62.885 | 94.312 | 34.163 | 283.062 |
| DMA/descompressão de gráficos | 1.382 | 3.668 | 5.561 | 0 | 377.452 |
| Leitura do SD | 0 | 8.554 | 19.903 | 0 | 66.262 |
| Montagem da lista de quads | 6.155 | 6.806 | 6.885 | 7.492 | 9.051 |
| Envio para a VRAM | 162 | 363 | 584 | 0 | 2.014 |
| Envio ao motor 3D | 1.869 | 2.110 | 2.144 | 1.920 | 2.265 |
| **Total de trabalho** | **63.805** | 78.121 | 103.097 | 43.796 | 536.190 |

FPS equivalente: 15,3 em luta e 20,2 na transição. Nenhum quadro coube em 16,7 ms.

## Vídeo
- Cada tile CPS-3 vira um quad texturizado: 939 na mediana, 1.160 no pico medido (limite do hardware: 2.048). Nenhum foi descartado.
- Zoom, espelhamento e transparência ficam por conta do hardware. As cores são BGR555 nos dois sistemas, sem conversão.
- Em luta, só ~24 tiles por quadro precisam ir para a VRAM.
- A tela de 384x224 é reduzida para 256x192, então há perda de detalhe.

## Áudio (não medido nem implementado)
O CPS-3 usa 16 vozes PCM e o DS tem 16 canais PCM por hardware, controlados pelo ARM7. A expectativa é de custo baixo no ARM9; o risco é ler as amostras do SD a tempo.

## RAM
Ocupação estática de ~13,3 MB dos 16 MB: 8 MB de RAM de caracteres, 3 MB de cache de programa, 1,75 MB de BIOS/RAM/sprites/cores e 0,5 MB de cache gráfico.
O código recompilado precisa sair do que sobra ou da cache de programa.

## Alternativas
| Caminho | Avaliação |
|---|---|
| Interpretador | Inviável: 102 ciclos por instrução. Mesmo 3x mais rápido, não chega. |
| Dynarec | Preserva a execução original. Gasta RAM e tempo de tradução durante o jogo. |
| **Recompilação antecipada no PC (recomendada)** | O PC traduz os blocos do programa do usuário e o DSi os carrega do SD; o interpretador cobre o que faltar. Sem custo de tradução em jogo, permite otimizar mais. |
| Port nativo a partir de descompilação | Maior potencial, porém exige reescrever a camada de plataforma e depende de código de terceiros. Fica como último recurso. |

## Plano para chegar a 60
Meta em luta: CPU <= 10 ms, lista <= 2,5 ms, DMA <= 1,5 ms, GPU+VRAM <= 2 ms.
1. Recompilador SH-2 -> ARM, comparado com o interpretador instrução a instrução no PC.
2. Montar só o que mudou nos mapas de fundo (hoje são refeitos a cada quadro).
3. Leitura antecipada do SD, para tirar os picos de até 20 ms em luta.
4. Áudio no ARM7.
5. Medição em um DSi XL físico, que decide se a meta é real.

Carregamentos entre cenas (~1,9 MB descomprimidos de uma vez) vão perder quadros mesmo com a CPU resolvida, a menos que sejam diluídos.

# Resultado da V0.2: recompilador SH-2 → ARM

Medido no melonDS em modo DSi a 134 MHz, 300 quadros por cena, sem frameskip. Os 2 primeiros quadros de cada cena (cache vazio, cerca de 55 ms) ficam fora da estatística.

| Cena | CPU (mediana) | Lista | Total (mediana) | Total p95 | Total máx. | Exibidos em 1 VBlank |
|---|---|---|---|---|---|---|
| Ibuki x Yun (demo) | 3,7 ms | 3,2 ms | 9,9 ms | 13,2 ms | 17,5 ms | 99,7% |
| Akuma x Necro | 3,3 ms | 3,9 ms | 10,1 ms | 13,8 ms | 19,3 ms | 99,3% |
| Transição (seleção/VS) | 2,5 ms | 4,9 ms | 9,5 ms | 11,6 ms | 34,8 ms | 98,7% |

Na V0.1 a luta levava 63,8 ms (15,3 FPS). O limite por quadro é 16,7 ms.

**Isto ainda não é "60 FPS reais no DSi XL".** O melonDS não reproduz com exatidão as faltas de cache nem a velocidade do cartão SD. O aparelho pode ser mais lento, e só o log do hardware decide.

## O que mudou
- 25.822 blocos do jogo traduzidos no PC para 2 MB de código ARM (3,3 instruções ARM por instrução SH-2). O que não foi traduzido roda no interpretador.
- Paletas com esmaecimento por tabela, em vez de divisões por cor (picos de 23 ms → 5 ms).
- Cache único do SD em páginas de 4 KB, usando também os blocos livres da RAM gráfica, com busca rápida no FAT.
- Montagem da lista reescrita: 6,1 → 3,2 ms.
- Camada de texto, barras de vida e retratos num fundo do DS.

## Erros da V0.1 corrigidos
- O número do tilemap era lido do campo errado e as faixas ficavam deslocadas: faltavam partes dos cenários.
- A camada de texto e barras não era desenhada.
Por isso as imagens da V0.1 estavam incompletas, e seus tempos de vídeo não são diretamente comparáveis.

## Como a correção foi conferida
- Bloco a bloco: cada bloco ARM executado num emulador de CPU ao lado do interpretador, comparando registradores, escritas e RAM. 7 cenas de 60 quadros na versão final, 3,4 milhões de execuções, nenhuma divergência. O bit T não é comparado nessa versão otimizada; foi comparado na variante `--exact-t`.
- PC x DSi emulado: RAM do jogo idêntica em 300 de 300 quadros em 3 cenas (sem contar as áreas de pilha).
- Só uma parte dos blocos foi exercitada nesses testes. Personagens, golpes e telas não visitados continuam sem teste.

## Próximos passos
1. Log do DSi XL físico.
2. Ouvir e ajustar o som no aparelho (o áudio entrou na V0.3).
3. Descompactação espalhada entre quadros nas transições (pico de 93 KB num quadro).
4. Partida completa com controles, todos os personagens e cenários.
5. Início pela BIOS e perfis BALANCED / FULL SPEED / LOW RES.

# V0.3: áudio

As 16 vozes do CPS-3 usam os 16 canais de som do DS, uma para um. Não há mixagem por CPU: o ARM9 carrega as amostras do SD e o ARM7 aplica os comandos no VBlank.

| Cena (300 quadros, melonDS) | Som (mediana / p95 / máx.) | Total (mediana / máx.) | Exibidos em 1 VBlank |
|---|---|---|---|
| Ibuki x Yun | 0,03 / 1,07 / 1,7 ms | 9,9 / 17,4 ms | 100% |
| Akuma x Necro | 0,03 / 1,17 / 4,9 ms | 10,3 / 20,9 ms | 99,0% |
| Transição | 0,02 / 0,60 / 2,3 ms | 9,5 / 35,1 ms | 98,7% |

## Como foi conferido
- Referência no PC: modelo do chip escrito a partir do comportamento observado e do que se conhece dele. Não foi comparada com gravação de uma placa real.
- Ordem dos bytes das amostras escolhida por teste em 63 amostras do jogo (os pares são trocados).
- Saída do mixer do DSi emulado capturada pelo hardware de captura e comparada em janelas de 1 s, em 3 cenas de 9 s: envelope 0,97 a 0,98 (mediana; pior janela 0,80), espectro 0,78 a 0,79. Nesse teste as vozes 1 e 3 ficam mudas, pois a captura usa os temporizadores delas.
- RAM do jogo idêntica em 300 de 300 quadros em 3 cenas; 2,6 milhões de execuções de blocos sem divergência.

- Escuta: o usuário ouviu o WAV da luta Akuma x Alex (modelo dos canais do DS no PC, todas as vozes) e confirmou que o som está certo. Falta ouvir no aparelho.

## Limites
- O som sai um quadro depois da imagem calculada, e cada quadro perdido atrasa a música 16,7 ms.
- Como a tela do DSi roda a 59,83 Hz e a do arcade a 59,59 Hz, jogo e música ficam 0,4% mais rápidos.
- Algumas somas de vozes saturam nos picos, como no modelo de referência.
- A BIOS passou a ser lida do SD por páginas, para liberar 512 KB para as amostras.

# V0.4: quadros perdidos

Medido no melonDS, 590 quadros por cena, sem contar os 2 primeiros. "Inédita" quer dizer que a cena não foi usada para ajustar o código.

| Cena | Mediana / p95 / máx. | Perdidos | |
|---|---|---|---|
| Luta st/4800 | 8,9 / 10,4 / 14,9 ms | 0 | |
| Luta pg1/6000 | 7,8 / 9,4 / 14,4 ms | 0 | |
| Luta pg1/9600 | 8,2 / 11,1 / 14,9 ms | 0 | |
| Luta pg1/10800 | 9,0 / 10,7 / 16,2 ms | 0 | |
| Luta pg1/4800 | 8,1 / 9,4 / 12,9 ms | 0 | inédita |
| Luta pg1/7200 | 8,4 / 11,0 / 17,4 ms | 0 | inédita |
| Luta pg1/8400 | 7,9 / 9,6 / 19,1 ms | 1 | inédita |
| Transição st/4200 | 9,2 / 11,9 / 94,5 ms | 10 (18 na V0.3) | |
| Transição st/1800 | 5,3 / 9,7 / 35,7 ms | 1 (2 na V0.3) | |
| Transição st/5400 | 8,8 / 11,9 / 40,3 ms | 4 | inédita |
| Transição st/3000 | 6,8 / 14,0 / 18,1 ms | 3 | inédita |
| Transição st/6000 | 8,1 / 10,8 / 138,5 ms | 8 | inédita |

## O que mudou
- Descompressão adiada para o tempo livre, completada na hora se a tela ou o jogo precisar do trecho.
- Área de código do jogo carregada na abertura e páginas vizinhas lidas no tempo livre.
- Quatro laços de cópia do próprio jogo com versão nativa: mesmos acessos, ordem e ciclos.
- Espera do escalonador pulada só quando registradores e RAM se repetem de uma volta para a outra (o contador de voltas é somado).
- Camada de texto: só os blocos visíveis são enviados.
- Corrigido um defeito das versões anteriores: ao mudar um gráfico, a lista antiga aparecia por um quadro com o gráfico novo.

## Como foi conferido
- RAM, paletas e texto idênticos com e sem os atalhos em 5 cenas de 590 quadros; os 8 MB de gráficos idênticos aos da V0.3 em 6 cenas (antes da última correção, que só afeta a VRAM).
- RAM idêntica entre PC e DSi emulado em 900 de 900 quadros (3 cenas).
- 2,57 milhões de execuções de blocos sem divergência (7 cenas). Esse teste não cobre os quatro laços nativos, conferidos pela comparação de RAM.
- 264 de 264 capturas iguais às da V0.3, esta recompilada só para esperar um quadro antes de capturar.
- Som: envelope 0,97 a 0,99 (mediana) contra a referência.

## Limites
- Nas trocas de tela o arcade descomprime até 1,9 MB num quadro; o DSi leva até 9 atualizações de tela.
- A camada de texto entra na tela um quadro antes da camada 3D.
- O melonDS não reproduz com exatidão os tempos de memória e cartão. Só o aparelho confirma estes números.


# V0.5: da BIOS ao fim da luta, com controles
O jogo agora liga pela BIOS no DSi emulado, sem estado salvo, e foi jogado por roteiro de teclas (as mesmas teclas do DS): ficha, START, escolha de personagem e lutas completas.
Três partidas de 13.000 quadros (3,6 minutos cada), com golpes sorteados. Todos os números são do melonDS, que não reproduz os tempos do aparelho com exatidão.

| Partida | Mediana | 95% dos quadros até | No tempo de 1 VBlank (depois da BIOS) | Perdidos | Perdidos antes das correções |
|---|---|---|---|---|---|
| 1 | 9,1 ms | 12,2 ms | 99,5% | 64 de 12.520 | 611 |
| 2 | 8,9 ms | 10,9 ms | 99,7% | 38 de 12.520 | 98 |
| 3 | 8,9 ms | 11,6 ms | 99,5% | 66 de 12.520 | 126 |

Não são 60 FPS constantes. O que ainda se perde: golpes especiais com muitos gráficos novos (20 a 32 quadros por ocorrência, a 17-18 ms) e trocas de tela (até 106 ms; os resumos param em 65,5 ms por limite do registro). A BIOS perde 30 dos seus 478 quadros.

## O que mudou
- **Partida desde a BIOS**: identificação das memórias flash, controlador SCSI com os dois setores que a BIOS confere, DMA e temporizador do SH-2. Tempo até o jogo: 10,4 s.
- **Espera da BIOS** pulada com prova exata (registradores e RAM iguais entre voltas).
- **Controles**: botões conferidos um a um na tela INPUT TEST do jogo; B/A/R estavam fora de ordem e foram corrigidos.
- **Código recompilado** escolhido por amostra de 11 partidas. Blocos executados menos de 16 vezes ficam no interpretador: de 2111 KB para 1596 KB. Numa partida fora da amostra, a fração interpretada ficou entre 0,001% e 0,17%.
- **Descompressão**: leitura em pares, repetições por palavras e um índice por bloco gráfico no lugar da busca na fila. Na cena mais pesada caiu de 5,9 para 3,3 ms.

## Como foi conferido
- RAM do DSi emulado igual à do PC em 1218 de 1218 conferências (a cada 32 quadros, três partidas inteiras).
- 7,4 milhões de blocos comparados com um emulador de ARM, da BIOS às lutas, sem divergência.
- Gráficos descompactados (8 MB) iguais aos do descompressor antigo em três partidas de 5000 quadros.
- 176 de 176 capturas iguais às da V0.4; envelope do som 0,97.
- Nenhum trecho do jogo dentro do `.nds`.

## Limites
- Nada foi medido no aparelho físico.
- Só parte dos personagens apareceu nas partidas; um golpe nunca visto pode cair no interpretador e perder quadros.
- A coluna "antes das correções" foi medida com o mesmo roteiro, no primeiro binário desta versão.

# V0.6: quadros atrasados sem perda
Partidas de 13.000 quadros desde a BIOS, no melonDS. "Perdido" = quadro que ficou mais de um VBlank na tela; "VBlanks a mais" soma quanto cada um demorou além do normal. Contagem a partir do fim da BIOS (12.520 quadros).

| Partida | Mediana | No tempo | Perdidos | VBlanks a mais | Perdidos na V0.5 |
|---|---|---|---|---|---|
| 1 | 9,0 ms | 99,89% | 14 | 25 | 64 |
| 2 | 8,8 ms | 99,94% | 7 | 8 | 38 |
| 3 | 8,8 ms | 99,92% | 10 | 16 | 66 |
| 4 (inédita) | 8,8 ms | 99,92% | 10 | 19 | não medida |
| 5 (inédita) | 9,2 ms | 99,90% | 12 | 21 | não medida |
| 6 (inédita) | 8,2 ms | 99,92% | 10 | 17 | não medida |

As partidas 4 a 6 não entraram na amostra do recompilador nem em nenhum ajuste. Quase tudo o que resta está nas trocas de tela; a exceção medida são 2 quadros num golpe especial da partida 1. A BIOS perde 25 quadros (153 VBlanks).

## O que mudou
- **Folga de um quadro que já existia**: a lista 3D enviada num VBlank só é exibida no seguinte. Antes, um quadro que terminasse 1 ms depois do VBlank esperava outro inteiro. Agora a lista é enviada na hora, e texturas, paletas e texto são copiados pela interrupção do VBlank em que ela entra em cena. A exibição acontece no mesmo instante de um quadro pontual: sem pular quadro, sem fila extra e sem atraso adicional nos controles.
- Se o jogo muda um gráfico antes dessa cópia, o conteúdo original é guardado primeiro.
- **Quatro laços nativos novos** (montagem de sprites e preenchimentos), com os mesmos acessos e ciclos do original.

## Como foi conferido
- Teste com todos os quadros forçados a atrasar: 176 de 176 capturas iguais às da V0.5 e nenhuma textura errada em mais de 1 milhão conferidas.
- RAM do DSi emulado igual à do PC em 1218 de 1218 conferências.
- RAM, paleta, texto e sprites iguais com e sem os laços nativos em 37.500 quadros. Esse conferidor não cobria a memória de sprites; um erro num dos laços novos apareceu na medição, foi corrigido, e a memória de sprites passou a ser conferida.
- 7,8 milhões de blocos comparados com um emulador de ARM, sem divergência. Som: envelope 0,98.

## Limites
- Nada foi medido no aparelho físico.
- Trocas de tela: até 1,9 MB para descomprimir e dezenas de leituras do SD em um ou dois quadros.

# V0.6.1: partida no aparelho

No DSi XL a V0.6 parou logo depois do título, ou seja, ao abrir o SD ou no teste dos 8 MB de RAM.
- Diferença encontrada: por causa de 14 MB de vetores, o código que lê o SD (seção `.twl`) era carregado em 0x02E60564. O padrão do BlocksDS, usado por um homebrew que declara o mesmo tipo de início, é 0x02400000.
- Mudança: os vetores grandes agora ficam depois desse código (`BIG` em `hw.h`). Ele passa a rodar em 0x020E2774 e a ser carregado em 0x02400000.
- **Causa provável, não confirmada**: o emulador carrega as duas versões sem erro, então só o aparelho pode confirmar.
- A tela mostra endereços, SCFG, o começo do código do SD e as etapas 1 a 7. Se travar, a última linha indica onde.
- melonDS: roteiros p1 e p3 com 13000 quadros, 14 e 10 perdidos de 12520; RAM 187/187 em três roteiros com todos os quadros atrasados à força; 176/176 capturas iguais às da V0.6.

# V0.6.2: blocos velhos na tela do aparelho

A V0.6.1 abriu no DSi XL (confirma na pratica a correcao da partida). Primeira medida real, 7200 quadros:
- Luta: mediana de 17 a 21 ms por quadro, 45 a 55 FPS (no melonDS: cerca de 9 ms). **O emulador e cerca de duas vezes mais rapido que o aparelho**: os numeros de FPS das versoes anteriores nao valem para o hardware.
- 6196 dos 7200 quadros terminaram atrasados.
- Defeito grafico: blocos com conteudo antigo (poses anteriores, colunas ja roladas do cenario), que se acumulam na luta. Nao reproduzido no melonDS, nem sem tempo livre nem com atraso forcado.
- Mudanca: a copia de texturas e paletas para a VRAM passou de DMA para CPU, que le pelo cache. **Hipotese, a confirmar no aparelho.**
- Medidas novas em `fim.txt`: teste de DMA e de CPU em 1024 pontos na partida, releitura de ate 4 blocos por quadro na VRAM, linha em que a copia termina, tamanho da fila de descompressao.
- Com todos os quadros atrasados a forca e soma de conferencia ligada, 882 de 5000 copias passaram do VBlank no emulador: segundo defeito possivel em quadros pesados.
- Modo de teste: segurar SELECT ao abrir. Joga `t_roteiro.txt` e grava `t_cap*.bin`, `t_ss*.bin`, `t_fim.txt`, `t_longo.bin` (com soma da RAM) para comparar com o emulador.

# V0.6.3: textura do quadrado errado

Resultado do modo de teste da V0.6.2 no DSi XL (3600 quadros, 24 capturas):
- **A hipotese da V0.6.2 (DMA/cache) estava errada**: 0 erros em 1024 copias por DMA e 0 blocos errados em 6329 relidos da VRAM. O defeito continuou.
- RAM do jogo igual a do emulador em toda a luta; mesmas contagens de blocos, envios e quadrados. O erro estava so no desenho 3D (`tools/quaddiff.py`): os quadrados errados aparecem, na maioria, com a textura do quadrado SEGUINTE da lista.
- Causa: `TEXIMAGE_PARAM`/`PLTT_BASE` do quadrado seguinte chegavam logo depois do ultimo vertice do anterior, que ainda estava no geometrizador. O melonDS nao reproduz isso.
- Correcao: textura e paleta sao trocadas logo antes do ultimo vertice do proprio quadrado; antes de trocar o tipo de poligono ha uma pausa de 24 comandos. **Falta confirmar no aparelho.**
- 13 copias de textura terminavam depois do VBlank (ate a linha 243). Agora: blocos prontos sao adiantados no VBlank que cai no meio do quadro, o que nao cabe e dividido em VBlanks anteriores, e o limite por VBlank e calibrado no aparelho.
- Vagas da VRAM: troca por sorteio em vez de rodizio (menos reenvio na fase com chuva).
- melonDS: RAM igual em 606/606 conferencias; imagens iguais em 48/48, 32/32 e 176/176; perdidos 33 (p1) e 11 (n21) de 6720; nenhuma copia fora do VBlank.
- Velocidade no aparelho ainda abaixo de 60 FPS: cerca de 20 ms por quadro na luta (CPU ~10, montagem da lista ~7, envio ao 3D ~1,4).

# V0.6.4: calibracao do 3D no proprio aparelho

- Fotos da V0.6.3 no DSi XL: menos blocos trocados, mas ainda muitos. Trocar a textura antes do ultimo vertice (V0.6.3) nao bastou. O modo de teste nao foi rodado com a V0.6.3, entao a melhora nao esta medida em pontos.
- Hipotese: o quadrado anterior ainda esta sendo fechado (~36 ciclos no modelo do melonDS) quando chega a textura do seguinte. No mesmo modelo, BEGIN_VTXS espera esse fechamento. **Isso e inferencia pelo modelo do emulador, falta confirmar no aparelho.**
- Nova ordem: BEGIN, textura/paleta, vertices, em cada quadrado, com 4 niveis de folga (modos 2 a 5; o 5 espera o geometrizador parar).
- `cal3d()`: ao abrir pela primeira vez, desenha cenas de prova em cada modo, captura e compara com o modo 5, e usa o mais rapido sem erro. Grava em `sf3dsi/modo3d.txt`. Uma troca proposital de bloco prova que o conferidor enxerga erros.
- Limite: a referencia e o proprio modo 5. Se ele tambem errar no aparelho, a calibracao nao percebe sozinha; por isso o modo de teste compara com as imagens do emulador.
- melonDS: 0 erros em todos os modos, como esperado (ele nao reproduz o defeito), e escolhe o modo 3. Binario final: RAM igual em 224/224 conferencias, imagens iguais em 48/48 e 20/20 (modo de teste). Compilacao anterior, igual exceto por uma limpeza de cache na calibracao: 381/381 e 32/32; perdidos 42 de 6720 (p1) e 99 de 4520 (p3).
- Custo no melonDS: envio de uma lista de prova de 1,1 ms (V0.6.3) para 1,9 ms (modo 3), 3,4 ms (modo 4) ou 3,9 ms (modo 5).
- Velocidade no aparelho: a sessao jogada com a V0.6.3 teve trechos de 47 a 55 FPS. Ainda nao sao 60 FPS constantes.

# V0.6.4 no aparelho: causa do defeito grafico confirmada
- Calibracao no DSi XL: ordens antigas (V0.6.1 e V0.6.3) com 121402 e 119138 pontos errados; ordens com BEGIN antes da textura (modos 2 a 5) com 0. Escolhido o modo 2.
- Modo de teste: 0 erros nas listas reais da luta; 19 de 24 capturas identicas ao emulador, as outras 5 com 14 a 123 pontos de diferenca (causa nao confirmada; suspeita: vagas liberadas cedo demais, ver abaixo).
- Velocidade no aparelho: 43 a 52 FPS. Mediana por quadro na luta: CPU 11 a 12 ms, lista 7,2 a 7,5 ms, envio 1,2 a 1,3 ms, total 21,8 a 22,5 ms.

# V0.6.5: lista unica e memoria rapida
- O jogo dispara a copia da lista de sprites 4 vezes por quadro, logo no inicio, e montavamos as 4 (as 3 primeiras identicas; antes da ultima so mudam registradores). Agora os registradores sao guardados no disparo e a montagem e feita uma vez, antes da primeira escrita na RAM de sprites ou no fim do quadro.
- Isso tambem corrige a idade das vagas da VRAM, que avancava 4 vezes por quadro e podia liberar um bloco ainda em cena.
- Codigo recompilado: 16 KB na ITCM (68,8% das execucoes nos perfis), 242 KB na NWRAM (30,2%), o resto na RAM (1%). O interpretador saiu da ITCM.
- NWRAM (bancos B e C, 512 KB) testada ao abrir e posta no cache pela MPU. Tabela de saltos, vagas dos blocos e listas tambem ficam nela.
- Simulacao do cache de instrucoes (12 quadros de luta): de 7688 faltas por quadro, todas na RAM principal, para cerca de 6200 na NWRAM e 150 na RAM.
- melonDS nao simula cache nem a diferenca entre as memorias, entao **o ganho real so sera conhecido no aparelho**. Nele a mediana caiu de 8,9 para 6,5 ms (q11) e de 10,0 para 7,5 ms (p1). O modo de teste grava `t_mem.txt` com o custo real de cada memoria.
- Conferencias: 1998078 execucoes de blocos comparadas com o interpretador (bit T ignorado, pois so e gravado quando lido); RAM igual em 225/225, 156/156, 112/112, 112/112 e 65/65; imagens 48/48, 32/32 e 28/28 (reserva sem NWRAM). Perdidos: 35 de 6720 (p1), 8 de 3120 (q11).

# V0.6.5 no aparelho
- Lutas a 57 a 59,8 FPS (antes 43 a 52), com mediana de 9 a 10 ms por quadro. NWRAM em uso.
- Custo real em ciclos de CPU a 134 MHz: falta de cache 92 na RAM e 40 na NWRAM; escrita solta 36 na RAM e 8 na NWRAM.
- As 5 capturas que diferem do emulador tem os mesmos 123, 123, 68, 14 e 17 pontos da V0.6.4. A idade das vagas, corrigida na V0.6.5, **nao era a causa**. Deve ser diferenca entre o 3D real e o do melonDS; nao foi provado.
- Perdas que restavam: quadros com 125 a 158 blocos novos (cabiam 93 por VBlank), leituras do SD e a deteccao de espera, que somava 512 KB de RAM duas vezes.

# V0.7: som, blocos por VBlank, espera, painel e icone
- Som: os comandos agora entram numa fila de 8 quadros; antes, dois quadros no mesmo VBlank faziam o segundo apagar o primeiro. A leitura das amostras segue o tempo real, nao o quadro do jogo; comeca com trecho maior; continua no tempo livre; e tem silencio depois da parte carregada. Contadores no `fim.txt`.
- Blocos novos: sao copiados para a NWRAM (128 KB) ao serem encontrados e vao para a VRAM por DMA no VBlank. A copia e testada ao abrir e por amostras; um erro volta ao metodo antigo. No melonDS cabem cerca de 180 por VBlank. No aparelho ainda nao foi medido.
- Espera: em vez de somar a RAM, uma volta interpretada anota cada palavra escrita e confere que tudo voltou ao mesmo valor; a volta seguinte da o custo exato. Estado identico ao da V0.6.5 em todos os 14400 quadros comparados.
- Painel de toque para os 19 lutadores. `tools/golpes.sh` executa cada golpe no motor do PC: EX e Super tem de gastar barra, golpe normal tem de mostrar animacao que nenhum soco ou chute comum usa. 222 confirmados; as duas direcoes do Ashura usam a mesma animacao, entao a direcao nao foi distinguida.
- Conferencias: 1000825 blocos contra o interpretador; RAM 225/225, 112/112 e 65/65; imagens 48/48, 32/32, 28/28, reserva sem NWRAM 28/28 e modo de teste 20/20.
- No melonDS a partida p1 perdeu 84 de 6720 quadros, contra 35 na V0.6.5: la a copia antiga pela CPU cabia ate 300 blocos por VBlank, porque o emulador nao cobra o custo da memoria. No aparelho o limite antigo era 93. So o teste nele dira se houve ganho.
