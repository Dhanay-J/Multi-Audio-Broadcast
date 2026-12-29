#!/usr/bin/env bash
# build.sh - Convenience wrapper around CMake for Multi Audio Broadcast.
# Usage: ./build.sh [build|clean|rebuild|run]
set -euo pipefail

# ---------------- Configuration (edit here) ----------------
BUILD_TYPE="Release"                 # Debug | Release | RelWithDebInfo | MinSizeRel
BUILD_DIR="build"                    # CMake build directory
SOURCE_DIR="."                       # CMake source directory
GENERATOR=""                         # e.g. "Ninja" or "Unix Makefiles"; empty = default
JOBS=""                              # Parallel jobs; empty = auto
CMAKE_EXTRA_FLAGS=""                 # Extra flags passed to configure, e.g. "-DFOO=ON"
TARGET="multi_audio_broadcast"       # CMake target name
RUN_ARGS=""                          # Arguments passed to the executable on `run`
# -----------------------------------------------------------

# Detect OS-specific executable name
if [[ "${OS:-}" == "Windows_NT" ]]; then
    EXE_NAME="${TARGET}.exe"
else
    EXE_NAME="${TARGET}"
fi

# Resolve job count if not set
if [[ -z "${JOBS}" ]]; then
    if command -v nproc >/dev/null 2>&1; then
        JOBS="$(nproc)"
    elif command -v sysctl >/dev/null 2>&1; then
        JOBS="$(sysctl -n hw.ncpu 2>/dev/null || echo 2)"
    else
        JOBS=2
    fi
fi

# Build the configure command as an array
configure_cmd=(cmake -S "${SOURCE_DIR}" -B "${BUILD_DIR}"
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}")
if [[ -n "${GENERATOR}" ]]; then
    configure_cmd+=(-G "${GENERATOR}")
fi
if [[ -n "${CMAKE_EXTRA_FLAGS}" ]]; then
    # shellcheck disable=SC2206
    configure_cmd+=(${CMAKE_EXTRA_FLAGS})
fi

do_configure() {
    echo "[build.sh] Configuring (${BUILD_TYPE}) in ${BUILD_DIR}"
    "${configure_cmd[@]}"
}

do_build() {
    if [[ ! -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
        do_configure
    fi
    echo "[build.sh] Building target '${TARGET}' with ${JOBS} job(s)"
    cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" --target "${TARGET}" -- -j "${JOBS}"
}

do_clean() {
    echo "[build.sh] Removing ${BUILD_DIR}"
    rm -rf "${BUILD_DIR}"
}

do_run() {
    local exe="${BUILD_DIR}/${EXE_NAME}"
    if [[ ! -x "${exe}" ]]; then
        echo "[build.sh] Executable not found, building first..."
        do_build
    fi
    echo "[build.sh] Running ${exe}"
    # shellcheck disable=SC2086
    "${exe}" ${RUN_ARGS}
}

cmd="${1:-build}"
case "${cmd}" in
    build)
        do_build
        ;;
    configure)
        do_configure
        ;;
    clean)
        do_clean
        ;;
    rebuild)
        do_clean
        do_build
        ;;
    run)
        do_build
        do_run
        ;;
    *)
        echo "Usage: $0 [build|configure|clean|rebuild|run]"
        exit 1
        ;;
esac

echo "[build.sh] Done: ${cmd}"