# Motor CPS-3 para Nintendo DSi / DSi XL

[English](README.md) · **Português (Brasil)**

Roda código de arcade CPS-3 em um Nintendo DSi de verdade. O programa SH-2 é recompilado antes para ARMv5, e figuras, cenários, texto e som usam o hardware do DSi. Sem vídeo pronto, sem pular quadros e sem desacelerar o jogo.

**Situação:** só o Street Fighter III: 3rd Strike foi testado. Os outros jogos de CPS-3 precisam das próprias chaves, endereços de espera, perfis e painel de golpes.

> **Não há dados do jogo aqui.** Você precisa da sua imagem do CD e da sua BIOS. Projeto não oficial, sem ligação com a Capcom ou a Nintendo.

## Resultados medidos

| Versão | Onde | Lutas |
|---|---|---|
| V0.6.4 | DSi XL real | 43 a 52 FPS |
| V0.6.5 | DSi XL real | 57 a 59,8 FPS, mediana de 9 a 10 ms por quadro |
| V0.7 (este código) | DSi XL real | jogada pelo autor sem problemas relatados; FPS ainda não registrado |

O arcade roda a 59,59 Hz. Carregamentos e algumas transições ainda perdem quadros.

## Compilar

Feito no Windows, com Git Bash. É preciso:

- [BlocksDS](https://blocksds.skylyrac.net/) instalado pelo MSYS2 em `C:\msys64\opt\wonderful`
- Python 3 com `pip install numpy pillow ziglang` (e `unicorn` para a conferência bloco a bloco)

```bash
bash tools/preparar.sh seu-jogo.chd sua-bios.u2
```

Copie **o conteúdo** de `data_local/sd` para a raiz do cartão SD e abra `cps3-dsi.nds` em modo DSi, com acesso ao SD. O `code.bin` só funciona com o `.nds` compilado junto com ele.

**Nunca distribua `data_local/`**: ali ficam arquivos derivados do seu jogo.

## Controles

Direcional · Y/X/L socos · B/A/R chutes · SELECT ficha · START · segure SELECT ao abrir para o modo de teste. Na tela de baixo, toque em um golpe para executá-lo ou no retrato para ver o desempenho.

O funcionamento interno está no [README em inglês](README.md) e o registro completo em [docs/ANALISE-VIABILIDADE.md](docs/ANALISE-VIABILIDADE.md).

## Licença

[GPL-3.0](LICENSE). Os dois Makefiles do DSi vêm do BlocksDS (CC0-1.0).
