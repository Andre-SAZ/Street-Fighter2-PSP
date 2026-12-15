#!/usr/bin/env bash
set -euo pipefail

EBOOT_PATH="${1:-build_psp/EBOOT.PBP}"
ASSETS_PATH="${2:-assets}"
GAME_DIR_NAME="sf2_turbo"

if [[ ! -f "$EBOOT_PATH" ]]; then
    echo "[ERRO] EBOOT.PBP nao encontrado em: $EBOOT_PATH" >&2
    echo "       Compile primeiro com: psp-cmake -B build_psp -S . && cmake --build build_psp -j" >&2
    exit 1
fi

EBOOT_ABS="$(realpath "$EBOOT_PATH")"
SIZE_HUMAN="$(du -h "$EBOOT_ABS" | cut -f1)"
ASSETS_ABS=""
if [[ -d "$ASSETS_PATH" ]]; then
    ASSETS_ABS="$(realpath "$ASSETS_PATH")"
fi

find_linux_psp_mount() {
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

        for candidate in "$root"/*; do
            [[ -d "$candidate/PSP/GAME" ]] && { echo "$candidate"; return 0; }
        done

        for candidate in "$root"/*/*; do
            [[ -d "$candidate/PSP/GAME" ]] && { echo "$candidate"; return 0; }
        done
    done

    return 1
}

find_wsl_psp_drive() {
    command -v cmd.exe >/dev/null 2>&1 || return 1
    command -v wslpath >/dev/null 2>&1 || return 1

    local found
    found="$(
        cd /mnt/c 2>/dev/null || true
        cmd.exe /c "for %d in (D E F G H I J K L M N O P Q R S T U V W X Y Z) do @if exist %d:/PSP/GAME echo %d:" < /dev/null 2>/dev/null \
            | tr -d '\r ' | head -n 1 || true
    )"
    if [[ "$found" =~ ^[A-Z]:$ ]]; then
        echo "$found"
        return 0
    fi
    return 1
}

# 1. Native Linux / mounted path (or explicit PSP_MOUNT)
if MOUNT_DIR="$(find_linux_psp_mount)"; then
    DEST_DIR="$MOUNT_DIR/PSP/GAME/$GAME_DIR_NAME"
    mkdir -p "$DEST_DIR"
    cp -f "$EBOOT_ABS" "$DEST_DIR/EBOOT.PBP"
    if [[ -n "$ASSETS_ABS" ]]; then
        rm -rf "$DEST_DIR/assets"
        cp -r "$ASSETS_ABS" "$DEST_DIR/assets"
    fi
    sync
    echo "[OK] EBOOT.PBP ($SIZE_HUMAN) + assets/ copiados para: $DEST_DIR/"
    echo "[OK] sync concluido — seguro para desconectar o cabo USB."
    exit 0
fi

# 2. WSL2 automatic Windows USB drive fallback (no sudo mount needed)
if [[ -z "${PSP_MOUNT:-}" ]] && WIN_DRIVE="$(find_wsl_psp_drive)"; then
    WIN_EBOOT_DIR="$(wslpath -w "$(dirname "$EBOOT_ABS")")"
    WIN_EBOOT_NAME="$(basename "$EBOOT_ABS")"
    WIN_DEST_DIR="${WIN_DRIVE}\\PSP\\GAME\\${GAME_DIR_NAME}"

    (
        cd /mnt/c 2>/dev/null || true
        rc=0
        robocopy.exe "${WIN_EBOOT_DIR}" "${WIN_DEST_DIR}" "${WIN_EBOOT_NAME}" /NFL /NDL /NJH /NJS /NC /NS < /dev/null >/dev/null || rc=$?
        if (( rc >= 8 )); then
            echo "[ERRO] Falha ao copiar EBOOT.PBP via robocopy (codigo $rc)" >&2
            exit 1
        fi
        if [[ -n "$ASSETS_ABS" ]]; then
            WIN_ASSETS="$(wslpath -w "$ASSETS_ABS")"
            WIN_DEST_ASSETS="${WIN_DEST_DIR}\\assets"
            rc=0
            robocopy.exe "${WIN_ASSETS}" "${WIN_DEST_ASSETS}" /MIR /NFL /NDL /NJH /NJS /NC /NS < /dev/null >/dev/null || rc=$?
            if (( rc >= 8 )); then
                echo "[ERRO] Falha ao sincronizar assets via robocopy (codigo $rc)" >&2
                exit 1
            fi
        fi
    )
    sync
    echo "[OK] PSP detectado via WSL no drive ${WIN_DRIVE}"
    echo "[OK] EBOOT.PBP ($SIZE_HUMAN) + assets/ copiados para: ${WIN_DEST_DIR}\\"
    echo "[OK] Gravacao concluida — use 'Remover Hardware com Seguranca' no Windows ou saia do modo USB no PSP."
    exit 0
fi

echo "[ERRO] Memory Stick do PSP nao detectado automaticamente." >&2
echo "       Conecte o PSP em modo USB (Settings -> USB Connection) ou informe o caminho manualmente:" >&2
echo "       PSP_MOUNT=/caminho/do/psp cmake --build build_psp --target deploy" >&2
exit 1
