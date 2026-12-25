<p align="center"><img src="assets/banner.png" alt="CPS-3 Engine for Nintendo DSi" width="100%"></p>

<h3 align="center">Código de arcade CPS-3 rodando em um Nintendo DSi de verdade 🔥</h3>

<p align="center">
<a href="#-desempenho"><img src="https://img.shields.io/badge/DSi_XL-57_a_59%2C8_FPS-2ea043?style=for-the-badge" alt="DSi_XL: 57 a 59,8 FPS"></a>
<a href="#%EF%B8%8F-como-funciona"><img src="https://img.shields.io/badge/CPU-SH--2_para_ARMv5-f88810?style=for-the-badge" alt="CPU: SH-2 para ARMv5"></a>
<a href="#-painel-de-golpes"><img src="https://img.shields.io/badge/Lutadores-19-c84008?style=for-the-badge" alt="Lutadores: 19"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/Licenca-GPL--3.0-1f6feb?style=for-the-badge" alt="Licenca: GPL-3.0"></a>
</p>

<div align="center">

[🇺🇸 English](README.md) · **🇧🇷 Português**

</div>

<p align="center"><img src="assets/gameplay.gif" alt="Chun-Li lutando contra Yang com o painel de golpes na tela de baixo" width="560"></p>
<p align="center"><em>🎮 O programa de verdade rodando, quadro a quadro, gravado no emulador melonDS. Todos os golpes saem por toque no painel.</em></p>

---

## ✨ Destaques

- 🧠 **Processador recompilado:** o programa SH-2 é traduzido antes para código ARM nativo.
- 🎨 **Gráficos no hardware:** personagens, cenários e textos desenhados pelo vídeo do DSi.
- 🔊 **Som com 16 vozes** nos canais do próprio console.
- 👆 **Painel de golpes por toque:** especiais, EX e Super Arts de 19 lutadores.
- 🚫 **Sem truque:** nada de vídeo pronto, quadro pulado ou jogo desacelerado.

> [!IMPORTANT]
> 💿 **Use o seu próprio jogo.** Não há ROM, BIOS nem arquivo do jogo neste repositório. As imagens mostram o jogo rodando a partir da cópia do autor; personagens e arte pertencem à Capcom. Projeto não oficial, sem ligação com a Capcom ou a Nintendo.

## 👊 Painel de golpes

<p align="center"><img src="assets/panels.png" alt="Painéis de golpes de Chun-Li, Akuma e Alex" width="100%"></p>

Toque em um golpe e o jogo recebe o comando de verdade, um passo por quadro.

- 🔴 Botões vermelhos são socos, 🔵 azuis são chutes.
- ↔️ As setas viram conforme o lado do lutador.
- 💪 Escolha fraco, médio, forte ou **EX**.
- ⚡ A sua Super Art acende quando a barra está pronta.
- ⏸️ Pause pela tela de baixo, ou toque no retrato para ver o desempenho.

## 🚀 Desempenho

| Versão | Onde | Lutas |
|---|---|---|
| V0.6.4 | 🎮 DSi XL real | 43 a 52 FPS |
| V0.6.5 | 🎮 DSi XL real | **57 a 59,8 FPS**, mediana de 9 a 10 ms por quadro |
| V0.7 (este código) | 🎮 DSi XL real | jogada pelo autor sem problemas relatados; FPS ainda não registrado |

O arcade roda a 59,59 Hz.

🧪 **Conferido na V0.7:** 1.000.825 blocos recompilados iguais aos de um SH-2 de referência (Unicorn), e RAM igual à do PC em todas as comparações feitas no melonDS.

## 🕹️ Jogos

| Jogo | Situação |
|---|---|
| Street Fighter III: 3rd Strike | ✅ Jogável |
| Outros jogos de CPS-3 | 🔬 Não testados. Cada um precisa das próprias chaves, endereços de espera, perfis e painel |

## 🐞 Problemas conhecidos

- No clarão que abre um Super, pode aparecer uma faixa preta embaixo por uma fração de segundo. Ela é visível no GIF acima.
- Carregamentos e algumas transições ainda perdem quadros.
- As configurações do arcade não são gravadas ao desligar.
- A imagem de 384×224 é reduzida para 256×192.

## 🛠️ Compilar

Feito no Windows, com Git Bash. É preciso:

- 📦 [BlocksDS](https://blocksds.skylyrac.net/), instalado pelo MSYS2 em `C:\msys64\opt\wonderful`
- 🐍 Python 3 com `pip install numpy pillow ziglang` (e `unicorn` para a conferência bloco a bloco)

```bash
bash tools/preparar.sh seu-jogo.chd sua-bios.u2
```

1. 📁 Copie **o conteúdo** de `data_local/sd` para a raiz do cartão SD.
2. ▶️ Abra `cps3-dsi.nds` em modo DSi, com acesso ao SD.
3. 🪙 Aperte SELECT duas vezes para as fichas e depois START.

> [!WARNING]
> Nunca distribua `data_local/`: ali ficam arquivos derivados do seu jogo. O `code.bin` só funciona com o `.nds` compilado junto com ele.

## 🎮 Controles

| Botão | Ação |
|---|---|
| ✚ Direcional | Mover |
| Y / X / L | 👊 Soco fraco / médio / forte |
| B / A / R | 🦵 Chute fraco / médio / forte |
| SELECT | 🪙 Ficha |
| START | ▶️ Começar |
| Segurar SELECT ao abrir | 🧪 Modo de teste |

## ⚙️ Como funciona

```mermaid
flowchart LR
    A["💿 Seu CD e BIOS"] --> B["🔧 Ferramentas no PC"]
    B --> C["⚡ Código ARM"]
    B --> D["🖼️ Gráficos e som"]
    C --> E["🎮 DSi"]
    D --> E
    E --> F["📺 Jogo em cima"]
    E --> G["👆 Painel embaixo"]
```

- **Processador:** `tools/recomp.py` traduz os blocos mais usados; o resto roda em um interpretador. O código mais quente fica nas memórias rápidas do DSi (ITCM e NWRAM).
- **Vídeo:** os gráficos viram quadrados com textura, e a VRAM guarda os blocos em uso. Os novos são preparados na NWRAM e enviados por DMA no VBlank.
- **Esperas:** um laço de espera só é pulado depois de provado que uma volta não muda o estado da máquina.

📖 Registro completo do projeto: [docs/ANALISE-VIABILIDADE.md](docs/ANALISE-VIABILIDADE.md). Os comandos de teste estão no [README em inglês](README.md).

## 📜 Licença

[GPL-3.0](LICENSE) para o código. Os dois Makefiles do DSi vêm do [BlocksDS](https://blocksds.skylyrac.net/) (CC0-1.0).

<p align="center">⭐ <strong>Gostou? Deixe uma estrela!</strong> ⭐</p>
