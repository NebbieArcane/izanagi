#!/usr/bin/env bash
# Dipendenze di build Linux/macOS per l'editor su restyle.
set -euo pipefail

WITH_QT=1

usage() {
  cat <<'EOF'
Usage: ./scripts/install-deps.sh [--no-qt]

Linux (Debian/Ubuntu): build-essential, cmake, qt6-base-dev
macOS Apple Silicon (Homebrew): cmake, qt@6
macOS Intel: cmake; Qt 6 dai binari ufficiali (Homebrew non pubblica piu' i bottle Intel)
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-qt) WITH_QT=0; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
  esac
done

uname_s="$(uname -s)"

install_linux() {
  if ! command -v apt-get >/dev/null 2>&1; then
    echo "apt-get non trovato. Installa: cmake, g++, qt6-base-dev" >&2
    exit 1
  fi
  sudo apt-get update
  local packages=(build-essential cmake)
  if [[ "$WITH_QT" -eq 1 ]]; then
    packages+=(qt6-base-dev libgl1-mesa-dev)
  fi
  sudo apt-get install -y "${packages[@]}"
}

macos_qt_prefix_ok() {
  local prefix="$1"
  [[ -n "${prefix}" && ( -d "${prefix}/lib/cmake/Qt6" || -d "${prefix}/lib/cmake/Qt6Core" ) ]]
}

find_macos_qt_prefix() {
  if [[ -n "${CMAKE_PREFIX_PATH:-}" ]] && macos_qt_prefix_ok "${CMAKE_PREFIX_PATH}"; then
    printf '%s\n' "${CMAKE_PREFIX_PATH}"
    return 0
  fi
  if [[ -n "${QT_ROOT_DIR:-}" ]] && macos_qt_prefix_ok "${QT_ROOT_DIR}"; then
    printf '%s\n' "${QT_ROOT_DIR}"
    return 0
  fi
  if command -v brew >/dev/null 2>&1; then
    local formula candidate
    for formula in qt qt@6 qt6; do
      if brew --prefix "${formula}" >/dev/null 2>&1; then
        candidate="$(brew --prefix "${formula}")"
        if macos_qt_prefix_ok "${candidate}"; then
          printf '%s\n' "${candidate}"
          return 0
        fi
      fi
    done
  fi
  return 1
}

install_macos() {
  if [[ "${GITHUB_ACTIONS:-}" == "true" ]]; then
    export HOMEBREW_NO_REQUIRE_TAP_TRUST=1
  fi

  if ! command -v cmake >/dev/null 2>&1; then
    if ! command -v brew >/dev/null 2>&1; then
      echo "cmake non trovato. Su macOS: brew install cmake" >&2
      exit 1
    fi
    brew install cmake
  fi

  if [[ "$WITH_QT" -eq 0 ]]; then
    return 0
  fi

  if find_macos_qt_prefix >/dev/null; then
    echo "Qt 6 prefix: $(find_macos_qt_prefix)"
    return 0
  fi

  local arch
  arch="$(uname -m)"
  if [[ "${arch}" == "x86_64" || "${arch}" == "amd64" ]]; then
    cat >&2 <<'EOF'
Qt 6 non trovato su macOS Intel.
Homebrew non pubblica piu' i bottle Intel: installa i binari ufficiali Qt 6.12
(https://www.qt.io/download-open-source) e imposta CMAKE_PREFIX_PATH al kit clang_64.
Esempio:
  export CMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos"
EOF
    exit 1
  fi

  if ! command -v brew >/dev/null 2>&1; then
    echo "Homebrew richiesto: https://brew.sh — brew install cmake qt@6" >&2
    exit 1
  fi
  brew install qt@6
  echo "Qt 6 prefix: $(brew --prefix qt@6)"
}

case "$uname_s" in
  Linux) install_linux ;;
  Darwin) install_macos ;;
  *)
    echo "OS non supportato da install-deps.sh: ${uname_s}" >&2
    exit 1
    ;;
esac
