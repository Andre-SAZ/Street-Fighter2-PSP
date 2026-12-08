#!/usr/bin/env bash
set -euo pipefail

EBOOT_PATH="${1:-build_psp/EBOOT.PBP}"
GAME_DIR_NAME="sf2_turbo"

if [[ ! -f "$EBOOT_PATH" ]]; then
    echo "[ERRO] EBOOT.PBP nao encontrado em: $EBOOT_PATH" >&2
    echo "       Compile primeiro com: psp-cmake -B build_psp -S . && cmake --build build_psp -j" >&2
    exit 1
fi

find_psp_mount() {
    if [[ -n "${PSP_MOUNT:-}" ]]; then
        if [[ -d "$PSP_MOUNT" ]]; then
            echo "$PSP_MOUNT"
            return 0
        fi
        echo "[ERRO] PSP_MOUNT aponta para um diretorio inexistente: $PSP_MOUNT" >&2
        return 1
    fi

    local candidate
    local search_roots=(/run/media /media /mnt)
    for root in "${search_roots[@]}"; do
        [[ -d "$root" ]] || continue

        # Direct mount under root (e.g., /media/PSP or /mnt/e)
        for candidate in "$root"/*; do
            [[ -d "$candidate/PSP/GAME" ]] && { echo "$candidate"; return 0; }
        done

        # User-scoped mount (e.g., /run/media/<user>/PSP or /media/<user>/PSP)
        for candidate in "$root"/*/*; do
            [[ -d "$candidate/PSP/GAME" ]] && { echo "$candidate"; return 0; }
        done
    done

    return 1
}

if ! MOUNT_DIR="$(find_psp_mount)"; then
    echo "[ERRO] Memory Stick do PSP nao detectado automaticamente (procurado PSP/GAME em /run/media, /media e /mnt)." >&2
    echo "       Conecte o PSP em modo USB ou informe o caminho manualmente:" >&2
    echo "       PSP_MOUNT=/caminho/do/psp cmake --build build_psp --target deploy" >&2
    exit 1
fi

DEST_DIR="$MOUNT_DIR/PSP/GAME/$GAME_DIR_NAME"
mkdir -p "$DEST_DIR"
cp -f "$EBOOT_PATH" "$DEST_DIR/EBOOT.PBP"
sync

SIZE_HUMAN="$(du -h "$DEST_DIR/EBOOT.PBP" | cut -f1)"
echo "[OK] EBOOT.PBP ($SIZE_HUMAN) copiado com sucesso para: $DEST_DIR/EBOOT.PBP"
echo "[OK] sync concluido — seguro para desconectar o cabo USB."
