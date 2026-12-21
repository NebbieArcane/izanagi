#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${ROOT}/build"
BUILD_TYPE="${1:-Release}"
JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

CMAKE_ARGS=(-S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}")

macos_qt_prefix_ok() {
  local prefix="$1"
  [[ -n "${prefix}" && ( -d "${prefix}/lib/cmake/Qt6" || -d "${prefix}/lib/cmake/Qt6Core" ) ]]
}

# Su macOS Qt non e' nel path di default di CMake (Homebrew o kit ufficiale).
if [[ "$(uname -s)" == "Darwin" ]]; then
  if [[ -z "${CMAKE_PREFIX_PATH:-}" ]] || ! macos_qt_prefix_ok "${CMAKE_PREFIX_PATH}"; then
    QT_PREFIX=""
    if [[ -n "${QT_ROOT_DIR:-}" ]] && macos_qt_prefix_ok "${QT_ROOT_DIR}"; then
      QT_PREFIX="${QT_ROOT_DIR}"
    elif command -v brew >/dev/null 2>&1; then
      for formula in qt qt@6 qt6; do
        if brew --prefix "${formula}" >/dev/null 2>&1; then
          candidate="$(brew --prefix "${formula}")"
          if macos_qt_prefix_ok "${candidate}"; then
            QT_PREFIX="${candidate}"
            break
          fi
        fi
      done
    fi
    if [[ -z "${QT_PREFIX}" ]]; then
      echo "Qt 6 non trovato. Apple Silicon: brew install qt cmake. Intel: Qt 6.12 ufficiale + CMAKE_PREFIX_PATH." >&2
      exit 1
    fi
    export CMAKE_PREFIX_PATH="${QT_PREFIX}"
  fi
  echo "Usando Qt da: ${CMAKE_PREFIX_PATH}"
  CMAKE_ARGS+=(-DCMAKE_PREFIX_PATH="${CMAKE_PREFIX_PATH}")
  if [[ "$(uname -m)" == "x86_64" ]]; then
    CMAKE_ARGS+=(-DCMAKE_OSX_ARCHITECTURES=x86_64)
  fi
fi

cmake "${CMAKE_ARGS[@]}"
cmake --build "${BUILD}" -j"${JOBS}"
ctest --test-dir "${BUILD}" --output-on-failure

if [[ "$(uname -s)" == "Darwin" ]]; then
  echo "App: ${BUILD}/app/izanagi.app"
  echo "Avvio: open ${BUILD}/app/izanagi.app"
else
  echo "Binary: ${BUILD}/app/izanagi"
fi
