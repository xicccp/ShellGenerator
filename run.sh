#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
BINARY="${BUILD_DIR}/ShellGenerator"

CLEAN=0
BUILD_ONLY=0
APP_ARGS=()

for arg in "$@"; do
    case "$arg" in
        --clean|--rebuild)
            CLEAN=1
            ;;
        --build-only)
            BUILD_ONLY=1
            ;;
        -h|--help)
            cat <<EOF
Usage: ./run.sh [options] [-- app_args...]

Builds (if needed) and launches ShellGenerator.

Options:
  --clean, --rebuild   Remove build/ and reconfigure from scratch before building
  --build-only         Configure and build without launching the application
  -h, --help           Show this help message
EOF
            exit 0
            ;;
        *)
            APP_ARGS+=("$arg")
            ;;
    esac
done

if ! command -v cmake >/dev/null 2>&1; then
    echo "Error: cmake is not installed. On Ubuntu/Debian, install with:" >&2
    echo "  sudo apt install cmake build-essential qt6-base-dev" >&2
    exit 1
fi

if [[ "$CLEAN" -eq 1 && -d "$BUILD_DIR" ]]; then
    echo "Cleaning ${BUILD_DIR}..."
    rm -rf "$BUILD_DIR"
fi

if [[ ! -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
    echo "Configuring project..."
    if ! cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR"; then
        echo "" >&2
        echo "Configuration failed. Make sure Qt 6 development packages are installed." >&2
        echo "On Ubuntu/Debian: sudo apt install cmake build-essential qt6-base-dev" >&2
        exit 1
    fi
fi

echo "Building ShellGenerator..."
cmake --build "$BUILD_DIR" --parallel

if [[ "$BUILD_ONLY" -eq 1 ]]; then
    echo "Build complete: ${BINARY}"
    exit 0
fi

# Clean VS Code Snap env vars that break host GTK/Qt apps on Ubuntu
if [[ "${SNAP_NAME:-}" == "code" ]]; then
    unset GSETTINGS_SCHEMA_DIR GTK_PATH GTK_EXE_PREFIX GTK_IM_MODULE_FILE \
          GIO_MODULE_DIR GDK_PIXBUF_MODULEDIR GDK_PIXBUF_MODULE_FILE LOCPATH
    if [[ -n "${XDG_DATA_DIRS_VSCODE_SNAP_ORIG:-}" ]]; then
        export XDG_DATA_DIRS="$XDG_DATA_DIRS_VSCODE_SNAP_ORIG"
    fi
fi

echo "Launching ShellGenerator..."
exec "$BINARY" "${APP_ARGS[@]}"
