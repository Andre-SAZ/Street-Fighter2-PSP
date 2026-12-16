# Street Fighter II Turbo — PSP Native Port (C++ / pspdev / SDL2)

![Platform](https://img.shields.io/badge/Platform-PlayStation%20Portable%20(PSP)-003791?style=flat-square)
![Language](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![SDK](https://img.shields.io/badge/SDK-pspdev%20%2B%20SDL2-4B8BBE?style=flat-square)
![Target](https://img.shields.io/badge/Target-60%2F84%20FPS%20Deterministic-2EA44F?style=flat-square)
[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/D6T72CJFGG)

Recriação nativa em **C++17** da engine de combate de **Street Fighter II Turbo** para o **PlayStation Portable (PSP)** utilizando **pspdev SDK**, **SDL2**, **SDL2_image** e **SDL2_mixer**, compilando diretamente para `EBOOT.PBP` com arte XMB (`ICON0.PNG` / `PIC1.PNG`), compatível com **PPSSPP** e hardware real (**PSP-1000/2000/3000**).

---

## Princípios de Arquitetura

- **Simulação 100% desacoplada da renderização:** `src/core/`, `src/ai/` e `src/net/` não têm nenhuma dependência de SDL2 ou PSP, rodando em passo fixo (*fixed timestep*) de **60 Hz** (ou **66–84 Hz** no modo Turbo `1★–4★`).
- **Física Determinística em Ponto Fixo (24.8):** Zero `float`/`double` na lógica de combate (`1 px = 256 subpixels`).
- **Estado Serializável (`GameState` — 376 bytes):** Structs 100% planas sem ponteiros (`std::is_trivially_copyable`), prontas para snapshot/restore via `memcpy` na engine de **Rollback Netcode**.
- **Golpes e Lutadores Orientados a Dados (*Data-Driven*):** 22 golpes em `kMoveTable` e 12 lutadores em `kFighterProfiles` — permitindo ao **Modo World Tour 2D** trocar golpes entre mestres livremente no mesmo avatar.
- **Orçamento de RAM (PSP-1000 — 32 MB):** Zero alocações dinâmicas no loop principal; carregamento sob demanda de apenas **2 lutadores ativos + 1 cenário + 1 trilha BGM em streaming**.
- **Resolução Lógica Nativa `480×272`:** Pixels 1:1 nítidos na tela do PSP sobre uma arena com scroll horizontal de `768 px` e chão com efeito de perspectiva (*line-scroll*).
- **Paths Case-Sensitive:** Todos os arquivos e pastas em `snake_case` minúsculo para o Memory Stick do PSP real.

---

## Recursos Implementados

### Combate & Elenco (12 Lutadores)
- **Elenco completo do SF2 Turbo:** Ryu, E. Honda, Blanka, Guile, Ken, Chun-Li, Zangief, Dhalsim, Balrog, Vega, Sagat e M. Bison.
- **Sistema de 6 botões (Fraco / Médio / Forte):** escala real de dano, *Chain Cancels* entre golpes fracos, *Special Cancels*, ataques agachados (*Low* com rasteira/knockdown) e aéreos (*High/Overhead*).
- **Todos os arquétipos de comandos especiais:** `↓↘→` (QCF), `↓↙←` (QCB), `→↓↘` (Dragon Punch / Shoryuken), **Charge** (`← →` Sonic Boom / Sumo Headbutt / Rolling Attack / Dash Straight / Psycho Crusher e `↓ ↑` Flash Kick / Flying Barcelona), **Mash** (Lightning Legs) e **Agarrões indefensáveis** (incluindo *Back-Throw* com troca de lado).
- **Mecânicas clássicas:** *Hitstop*, *Hitstun*, *Blockstun*, *Proximity Guard*, *Corner Pushback*, *Dizzy* (atordoamento com estrelinhas e *mash* para recuperar), *Knockdown* com invencibilidade de *wake-up*, *Hit Sparks*, *Block Sparks* e projéteis coloridos por golpe.

### Menus, Modos & Áudio
- **Menus fiéis ao SF2 Turbo:** Tela de Título (`NORMAL`, `TURBO 1★–4★`, `VS BATTLE`, `WORLD TOUR`, `OPTION`), `OPTION MODE` (velocidade Turbo, dificuldade `1–7★`, controles `6 BUTTONS` / `4 BUTTONS`, overlay de hitboxes), **Player Select** com Mapa Mundi + 12 bandeiras + grade `2×6` + preview ao vivo dos lutadores, **Avião voando no Mapa**, **VS Screen**, **Win Quotes**, **Continue? 9..0** e **Ending** após a escada Arcade com os 4 Chefes (`Balrog → Vega → Sagat → M. Bison`).
- **Áudio completo:** 12 SFX arcade (incluindo impactos Fraco, Médio e Forte, especiais, knockdown, dizzy, fight, K.O. e menus) + 3 trilhas BGM em streaming (`menu`, `fight` e `fight_pinch` acelerada quando HP ≤ 25%).
- **Fase 2 — Rollback Netcode (`src/net/rollback.*`):** engine estilo GGPO (~3 KB de RAM, 8 frames de rollback) validada bit-a-bit via testes determinísticos no host.
- **Fase 3 — Modo World Tour 2D (`src/world_tour/`):** hub top-down *Metro Plaza* com 5 Mestres — aproxime-se, aperte `□` para equipar os golpes deles no seu avatar e `X` para lutar 1v1 com seu moveset customizado.

---

## Estrutura do Projeto

```text
Street-Fighter2-PSP/
├── CMakeLists.txt                     # Build psp-cmake -> EBOOT.PBP (com ICON0/PIC1), deploy USB e testes host
├── assets/                            # Sprites, 12 cenários + dojo, 12 SFX, 3 BGMs e arte XMB (snake_case)
├── scripts/
│   ├── deploy_usb.sh                  # Deploy automático USB (Linux nativo + WSL2) com sync
│   ├── extract_snes_sprites.py        # Extrator 4bpp + OAM dos 12 lutadores direto da ROM SNES (.sfc)
│   ├── extract_snes_audio.py          # Decodificador SPC700 BRR -> WAV 16-bit da ROM SNES (.sfc)
│   ├── generate_assets.py             # Gerador fallback de spritesheets pixel-art
│   ├── generate_audio_bank.py         # Gerador dos 12 SFX e 3 trilhas BGM em loop
│   └── generate_stages_and_xmb.py     # Gerador dos 12 cenários por país e ICON0.PNG / PIC1.PNG
├── tests/
│   └── core_tests.cpp                 # Testes determinísticos (memcpy, rollback, specials, charge/mash, CPU AI)
└── src/
    ├── main.cpp                       # Gerenciador de cenas + fixed timestep 60–84 Hz
    ├── core/                          # Núcleo determinístico puro em C++ (sem SDL2/PSP, sem float)
    ├── ai/                            # IA determinística da CPU (1–7★, por arquétipo)
    ├── net/                           # Engine de Rollback Netcode (Fase 2)
    ├── world_tour/                    # Modo World Tour 2D top-down (Fase 3)
    ├── platform/                      # Camada PSP / SDL2 (vídeo 480x272, áudio SDL2_mixer, controle PSP)
    └── render/                        # AssetManager, SpriteRenderer, MenuRenderer e DebugRenderer
```

---

## Como Compilar, Extrair Assets e Fazer Deploy

### 1. Extrair Sprites Reais da sua ROM SNES (Opcional)
O repositório não inclui ROMs nem sprites proprietários. Se você tiver sua cópia de `Street Fighter II Turbo (USA).sfc`:

```bash
# Extrai todos os 12 lutadores em 4bpp direto da ROM para assets/fighters/
python3 scripts/extract_snes_sprites.py --rom "/caminho/Street Fighter II Turbo (USA).sfc" --fighter all

# Opcional: decodifica os 92 streams de áudio BRR da ROM para WAV
python3 scripts/extract_snes_audio.py --rom "/caminho/Street Fighter II Turbo (USA).sfc" --out assets/sfx_rom
```

### 2. Compilar o `EBOOT.PBP` para PSP

```bash
psp-cmake -B build_psp -S .
cmake --build build_psp -j
```

### 3. Deploy Automático no PSP via USB (Linux / WSL2)

```bash
# Detecta automaticamente PSP/GAME em /run/media, /media, /mnt ou drives USB do Windows via WSL2
cmake --build build_psp --target deploy

# Ou especificando o ponto de montagem manualmente:
PSP_MOUNT=/caminho/do/psp cmake --build build_psp --target deploy
```

### 4. Testes Determinísticos no Host (Linux)

```bash
cmake -B build_host -S .
cmake --build build_host -j
./build_host/sf2_core_tests
```

---

## Controles (PSP / PPSSPP)

| Botão PSP | Ação |
| :--- | :--- |
| **D-Pad / Analógico** | Andar, agachar, pular, bloquear (segurar para trás) e comandos especiais (`↓↘→`, `→↓↘`, `↓↙←`, Charge) |
| **Quadrado / Triângulo / R** | Soco Fraco (`LP`) / Médio (`MP`) / Forte (`HP`) |
| **X / Bola / L** | Chute Fraco (`LK`) / Médio (`MK`) / Forte (`HK`) |
| **Perto + `←`/`→` + `△`/`R`** | Agarrão (*Throw* / *Back-Throw* indefensável) |
| **SELECT** | Em *VS Battle / Training*: alterna P2 (**CPU** → **Parado** → **Auto-Block** → **Controlar P2**) |
| **L + R** | Liga/desliga o overlay de hitboxes + *Input History* em tempo real |
| **START** | Reinicia a luta / confirma nos menus |
| **START + SELECT** | Sai do jogo com segurança |

---

## Apoie o Projeto / Support

Se você curte esse projeto homebrew para PSP e quer apoiar o desenvolvimento contínuo, considere me pagar um café! ☕🎮

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/D6T72CJFGG)
