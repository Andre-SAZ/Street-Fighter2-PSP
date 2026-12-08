# Street Fighter II Turbo — PSP Native Port (C++ / pspdev / SDL2)

![Platform](https://img.shields.io/badge/Platform-PlayStation%20Portable%20(PSP)-003791?style=flat-square)
![Language](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![SDK](https://img.shields.io/badge/SDK-pspdev%20%2B%20SDL2-4B8BBE?style=flat-square)
![Target](https://img.shields.io/badge/Target-60%20FPS%20Deterministic-2EA44F?style=flat-square)

Recriação nativa em **C++17** da engine de combate de **Street Fighter II Turbo** para o **PlayStation Portable (PSP)**, utilizando o **pspdev SDK** e **SDL2**, compilando diretamente para `EBOOT.PBP` (compatível com **PPSSPP** e hardware real).

---

## Princípios de Arquitetura

O projeto foi desenhado desde o primeiro commit para suportar não apenas o combate 1v1 clássico a **60 FPS**, mas também expansões futuras como **Multiplayer com Rollback Netcode (UDP / Ad-Hoc)** e **Modo World Tour 2D**:

- **Simulação 100% desacoplada da renderização:** Toda a lógica de combate vive em `src/core/` (sem dependências de SDL2 ou PSP), rodando em passo fixo (*fixed timestep*) de **60 Hz**.
- **Física Determinística em Ponto Fixo:** Posições, velocidades e gravidade usam inteiros em subpixels (`1 px = 256 unidades`), sem `float` na lógica de jogo.
- **Estado Serializável (`GameState`):** Todo o estado da partida fica em structs planas sem ponteiros (`std::is_trivially_copyable`), permitindo salvar/restaurar com `memcpy` para rollback netcode.
- **Golpes Orientados a Dados (*Data-Driven*):** Frame data (*startup*, *active*, *recovery*), hitboxes/hurtboxes, dano, *hitstun*/*blockstun*, *knockback* e inputs são definidos como dados — facilitando avatares com golpes trocáveis no futuro.
- **Orçamento de RAM (PSP-1000 — 32 MB):** Zero alocações dinâmicas (`new`/`malloc`) no loop de 60 FPS; carregamento sob demanda apenas dos 2 lutadores ativos e do cenário atual.
- **Resolução Lógica Nativa `480x272`:** Escala 1:1 nítida na tela do PSP e pronta para widescreen.
- **Ergonomia do D-Pad do PSP:** *Input buffer* generoso (8–10 frames) para comandos de meia-lua (`↓ ↘ →`) e controles remapeáveis (6 botões clássicos ou modo simplificado de 4 botões).

---

## Estrutura do Projeto

```text
Street-Fighter2-PSP/
├── CMakeLists.txt                  # Build reproduzível com psp-cmake -> EBOOT.PBP
├── assets/                         # Sprites, áudio e fontes (snake_case, fases futuras)
└── src/
    ├── main.cpp                    # Loop principal (fixed timestep 60 Hz)
    ├── core/                       # Simulação determinística pura em C++ (sem SDL2/PSP)
    ├── platform/                   # Camada PSP / SDL2 (vídeo 480x272 e input)
    │   ├── video_sdl.h
    │   └── video_sdl.cpp
    └── render/                     # Renderizador desacoplado (lê const GameState&)
```

> Todos os caminhos de pastas e arquivos seguem `snake_case` minúsculo para compatibilidade com o sistema de arquivos *case-sensitive* do Memory Stick no PSP real.

---

## Como Compilar

### Pré-requisitos
- [pspdev SDK](https://pspdev.github.io/) instalado com `$PSPDEV` configurado no `PATH`
- `psp-cmake`, `psp-g++`, `make`
- `SDL2` para PSP instalada via `psp-pacman`

### Build do `EBOOT.PBP`

```bash
psp-cmake -B build_psp -S .
cmake --build build_psp -j
```

O binário final será gerado em:

```text
build_psp/EBOOT.PBP
```

Basta abrir `build_psp/EBOOT.PBP` no **PPSSPP** ou copiar para `ms0:/PSP/GAME/SF2_TURBO_PSP/EBOOT.PBP` no console.

---

## Roadmap

### Fase 1 — MVP Núcleo de Combate (1v1 a 60 FPS)
- [x] **Passo 1:** Setup do projeto, `CMakeLists.txt` com `psp-cmake` e Hello World SDL2 em `480x272` gerando `EBOOT.PBP`
- [ ] **Passo 2:** Núcleo determinístico (`fixed.h`, `GameState` serializável, `InputBuffer` de 10 frames e tabela *data-driven* de golpes)
- [ ] **Passo 3:** Protótipo "Footsies" em caixinhas (`pushbox` amarela, `hurtbox` azul, `hitbox` vermelha) — andar, agachar, pular, auto-facing, bloqueio em pé/agachado, golpe normal, Hadouken, *hitstun*/*blockstun*, barra de vida e modo dummy/troca rápida para P2
- [ ] **Passo 4:** Integração de sprites, animações e áudio

### Fases Futuras
- [ ] **Fase 2:** Multiplayer (Ad-Hoc / Online via UDP com rollback netcode)
- [ ] **Fase 3:** Modo World Tour 2D (exploração top-down + avatar com golpes trocáveis)
