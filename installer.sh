#!/usr/bin/env bash
# Instalador / desinstalador del TP Final - Grupo 7 (Ubuntu / Debian).
# Instala TODAS las dependencias.
#
# Uso:
#   sudo ./installer.sh                 -> instala (si falta sudo, se pide solo)
#   sudo ./installer.sh --uninstall     -> desinstala
#   sudo ./installer.sh --uninstall --purge-deps
#                                           -> ademas borra los paquetes apt que
#                                              instalo este script
#
# Si junto al script hay un CMakeLists.txt se usa esa copia; si no, se clona
# la rama develop de GitHub.

set -Eeuo pipefail

# ---------- Locale determinista (UTF-8, mensajes POSIX/ingles) ----------
if locale -a 2>/dev/null | grep -qiE '^C\.(utf8|utf-8)$'; then
    export LC_ALL=C.UTF-8
else
    export LC_ALL=C
fi
export LANG="$LC_ALL"
export LANGUAGE=C

# ---------- Colores ----------
GREEN='\033[0;32m'
BLUE='\033[94m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# ---------- Configuracion ----------
NAME="JoJa's unemployed people"
APP_NAME="$NAME"
PREFIX="/opt/taller"                 # directorio de build/instalacion
TOOLS="/opt/taller-tools"            # cmake / Qt descargados por el script
REPO_URL="https://github.com/CandelaRiveroA/tp-grupal-grupo-7"
BRANCH="develop"
QT_VERSION="6.5.3"
CMAKE_VERSION="3.28.3"
SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SELF="${BASH_SOURCE[0]}"
SWAP_FILE="/swapfile-taller"

# ---------- Helpers ----------
info()  { echo -e "${BLUE}$*${NC}"; }
ok()    { echo -e "${GREEN}$*${NC}"; }
warn()  { echo -e "${YELLOW}$*${NC}"; }
fail()  { echo -e "${RED}ERROR: $*${NC}" >&2; exit 1; }

# Reintenta un comando (red inestable en la VDI).
retry() {
    local n=1
    until "$@"; do
        if (( n >= 3 )); then return 1; fi
        warn "Fallo '$1'. Reintentando ($n/3)..."
        n=$((n + 1)); sleep 3
    done
}

# ---------- Usuario real (dueno de los accesos directos) ----------
if [[ -n "${SUDO_USER:-}" && "${SUDO_USER}" != "root" ]]; then
    TARGET_USER="$SUDO_USER"
else
    TARGET_USER="$(logname 2>/dev/null || echo "${USER:-root}")"
fi
TARGET_HOME="$(getent passwd "$TARGET_USER" | cut -d: -f6 || true)"
if [[ -z "$TARGET_HOME" || ! -d "$TARGET_HOME" ]]; then
    TARGET_HOME="/root"
    TARGET_USER="root"
fi
TARGET_GROUP="$(id -gn "$TARGET_USER")"

BIN_DIR="${TARGET_HOME}/.local/bin"
DATA_DIR="${TARGET_HOME}/.local/share/${NAME}"
CONFIG_DIR="${TARGET_HOME}/.config/${NAME}"
APPS_DIR="${TARGET_HOME}/.local/share/applications"

as_user() { runuser -u "$TARGET_USER" -- "$@"; }

# ---------- Obtener root ----------
# Igual que installer.sh: si no somos root, se re-ejecuta con sudo.
if [[ $EUID -ne 0 ]]; then
    exec sudo "$0" "$@"
fi

# ---------- Flags ----------
UNINSTALL=0
PURGE_DEPS=0
for arg in "$@"; do
    case "$arg" in
        --uninstall|uninstall) UNINSTALL=1 ;;
        --purge-deps) PURGE_DEPS=1 ;;
        --local|--keep-deps|--no-remove-deps) ;;   # compatibilidad: sin efecto
        *) fail "Opcion desconocida: $arg" ;;
    esac
done

# ---------- Log ----------
LOG_FILE="${TARGET_HOME}/taller-install.log"
exec > >(tee -a "$LOG_FILE") 2>&1
chown "${TARGET_USER}:${TARGET_GROUP}" "$LOG_FILE" 2>/dev/null || true

STEP="inicio"
on_error() {
    local code=$?
    echo -e "${RED}La instalacion fallo en el paso: ${STEP} (linea ${BASH_LINENO[0]}, codigo ${code}).${NC}" >&2
    echo -e "${RED}Revisa el log: ${LOG_FILE}${NC}" >&2
}
trap on_error ERR

cleanup() {
    [[ -n "${TMP_SRC:-}" ]] && rm -rf "$TMP_SRC"
    if [[ -n "${SWAP_CREATED:-}" ]]; then
        swapoff "$SWAP_FILE" 2>/dev/null || true
        rm -f "$SWAP_FILE"
    fi
}
trap cleanup EXIT

# ---------- Escritorio ----------
DESKTOP_DIR=""
if command -v xdg-user-dir >/dev/null 2>&1; then
    DESKTOP_DIR="$(as_user env HOME="$TARGET_HOME" XDG_CONFIG_HOME="${TARGET_HOME}/.config" \
        xdg-user-dir DESKTOP 2>/dev/null || true)"
fi
if [[ -z "$DESKTOP_DIR" || "$DESKTOP_DIR" == "$TARGET_HOME" || ! -d "$DESKTOP_DIR" ]]; then
    if [[ -r "${TARGET_HOME}/.config/user-dirs.dirs" ]]; then
        raw_dir="$(awk -F= '/^XDG_DESKTOP_DIR=/{gsub(/^"|"$/, "", $2); print $2; exit}' \
            "${TARGET_HOME}/.config/user-dirs.dirs" 2>/dev/null || true)"
        raw_dir="${raw_dir/\$HOME/$TARGET_HOME}"
        if [[ -n "$raw_dir" && "$raw_dir" != "$TARGET_HOME" && -d "$raw_dir" ]]; then
            DESKTOP_DIR="$raw_dir"
        fi
    fi
fi
if [[ -z "$DESKTOP_DIR" || "$DESKTOP_DIR" == "$TARGET_HOME" || ! -d "$DESKTOP_DIR" ]]; then
    DESKTOP_DIR="${TARGET_HOME}/Desktop"
    for cand in "${TARGET_HOME}/Desktop" "${TARGET_HOME}/Escritorio"; do
        if [[ -d "$cand" ]]; then DESKTOP_DIR="$cand"; break; fi
    done
fi

# ---------- Desinstalacion ----------
uninstall() {
    info "Desinstalando ${APP_NAME}..."
    rm -f "${BIN_DIR}/taller_client" "${BIN_DIR}/taller_server" \
          "${BIN_DIR}/taller_server-bin" "${BIN_DIR}/taller_editor" \
          "${BIN_DIR}/taller_uninstall"
    for n in taller_client taller_server taller_editor; do
        rm -f "${DESKTOP_DIR}/${n}.desktop" "${DESKTOP_DIR}/${n}.sh" \
              "${APPS_DIR}/${n}.desktop"
    done

    if [[ $PURGE_DEPS -eq 1 && -f "${PREFIX}/installed-packages.txt" ]]; then
        info "Desinstalando paquetes instalados por este script..."
        # shellcheck disable=SC2046
        apt-get remove --purge -y $(cat "${PREFIX}/installed-packages.txt") || true
        apt-get autoremove -y || true
    else
        warn "Se conservan los paquetes del sistema (usa --uninstall --purge-deps para quitarlos)."
    fi

    rm -rf "$PREFIX" "$TOOLS" "$DATA_DIR" "$CONFIG_DIR"
    ok "Desinstalacion completada."
    exit 0
}
[[ $UNINSTALL -eq 1 ]] && uninstall

# =====================================================================
#                            INSTALACION
# =====================================================================
export DEBIAN_FRONTEND=noninteractive
umask 022

# ---------- Paso 1: verificar sistema ----------
STEP="1 - verificando sistema"
info "[1/8] Verificando el sistema..."
[[ -r /etc/os-release ]] || fail "No se pudo leer /etc/os-release."
# shellcheck disable=SC1091
. /etc/os-release
DISTRO_ID="${ID:-}"
DISTRO_LIKE="${ID_LIKE:-}"
if [[ "$DISTRO_ID" != "ubuntu" && "$DISTRO_ID" != "debian" \
      && "$DISTRO_LIKE" != *ubuntu* && "$DISTRO_LIKE" != *debian* ]]; then
    fail "Solo se soporta Ubuntu y Debian (detectado: ${PRETTY_NAME:-desconocido})."
fi
version_ge() { [[ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -n1)" == "$2" ]]; }
if [[ "$DISTRO_ID" == "ubuntu" ]] && ! version_ge "${VERSION_ID:-0}" "18.04"; then
    fail "Ubuntu ${VERSION_ID} es demasiado viejo (minimo 18.04)."
fi
if [[ "$DISTRO_ID" == "debian" ]] && ! version_ge "${VERSION_ID:-0}" "11"; then
    fail "Debian ${VERSION_ID} es demasiado viejo (minimo 11)."
fi
ARCH="$(uname -m)"
case "$ARCH" in
    x86_64|aarch64) ;;
    *) fail "Arquitectura no soportada: $ARCH (se necesita x86_64 o aarch64)." ;;
esac
ok "Sistema: ${PRETTY_NAME:-$DISTRO_ID} (${ARCH})"

# ---------- Paso 2: herramientas basicas ----------
STEP="2 - herramientas basicas"
info "[2/8] Instalando herramientas basicas (apt update)..."
retry apt-get update -y
INSTALLED_NOW=""   # paquetes que instala este script (para desinstalar)

pkg_installed() { LC_ALL=C LANGUAGE=C dpkg-query -W -f='${Status}' "$1" 2>/dev/null | grep -q "install ok installed"; }
pkg_available() {
    local c
    # LC_ALL=C / LANGUAGE=C: con el sistema en espanol apt imprime "Candidato:" y no "Candidate:".
    c="$(LC_ALL=C LANGUAGE=C apt-cache policy "$1" 2>/dev/null | awk '/Candidate:/ {print $2}' || true)"
    [[ -n "$c" && "$c" != "(none)" ]]
}
# Primer paquete disponible de una lista de alternativas.
pick_pkg() { for p in "$@"; do if pkg_available "$p"; then echo "$p"; return 0; fi; done; return 1; }

# Instala los paquetes que falten y registra los realmente nuevos.
apt_install() {
    local missing=()
    for p in "$@"; do pkg_installed "$p" || missing+=("$p"); done
    [[ ${#missing[@]} -eq 0 ]] && return 0
    retry apt-get install -y --no-install-recommends "${missing[@]}"
    INSTALLED_NOW+=" ${missing[*]}"
}
# Igual que apt_install pero no falla si el paquete no existe en esta version.
apt_install_optional() {
    for p in "$@"; do
        if pkg_available "$p"; then apt_install "$p" || warn "No se pudo instalar $p (se ignora)."; fi
    done
}

apt_install ca-certificates curl wget git tar xz-utils gzip unzip gnupg util-linux
# libxmp-dev, fluidsynth, qt6-base-dev, etc. estan en "universe" (puede venir
# deshabilitado en instalaciones minimas de Ubuntu).
if [[ "$DISTRO_ID" == "ubuntu" ]] && ! pkg_available libxmp-dev; then
    info "Habilitando repositorio universe..."
    apt_install software-properties-common
    (add-apt-repository -y -n universe 2>/dev/null || add-apt-repository -y universe) \
        && retry apt-get update -y || warn "No se pudo habilitar universe."
fi
ok "Herramientas basicas listas"

# ---------- Paso 3: chequeos de recursos y red ----------
STEP="3 - recursos y red"
info "[3/8] Verificando recursos y conexion..."
for host in https://github.com; do
    curl -fsS --max-time 15 -o /dev/null -I "$host" || \
        fail "No hay acceso a $host. Se necesita internet para descargar dependencias."
done

mem_avail_kb=$(awk '/MemAvailable/ {print $2}' /proc/meminfo)
swap_free_kb=$(awk '/SwapFree/ {print $2}' /proc/meminfo)
cores=$(nproc)
JOBS=4                                      # la catedra pide compilar con 4 nucleos
(( JOBS > cores )) && JOBS=$cores

need_swap=0
if (( mem_avail_kb + swap_free_kb < 4 * 1024 * 1024 )); then need_swap=1; fi

need_gb=5
(( need_swap )) && need_gb=$((need_gb + 2))
mkdir -p "$(dirname "$PREFIX")"
free_gb=$(( $(df -k --output=avail "$(dirname "$PREFIX")" | awk 'NR==2 {print $1}') / 1024 / 1024 ))
(( free_gb >= need_gb )) || fail "Poco espacio en disco: hay ${free_gb} GB libres y se necesitan ${need_gb} GB."
ok "Nucleos: ${cores} | RAM libre: $((mem_avail_kb / 1024)) MB | Disco libre: ${free_gb} GB | Jobs de compilacion: ${JOBS}"

if (( need_swap )); then
    warn "Poca memoria: se crea un swap temporal de 2 GB para poder compilar."
    if [[ ! -e "$SWAP_FILE" ]] && { fallocate -l 2G "$SWAP_FILE" 2>/dev/null || dd if=/dev/zero of="$SWAP_FILE" bs=1M count=2048 status=none; }; then
        chmod 600 "$SWAP_FILE"
        if mkswap "$SWAP_FILE" >/dev/null && swapon "$SWAP_FILE" 2>/dev/null; then
            SWAP_CREATED=1
        else
            rm -f "$SWAP_FILE"; warn "No se pudo activar el swap; se continua sin el."
        fi
    fi
fi
warn "La compilacion puede tardar entre 15 y 40 minutos segun la maquina. No cierres esta terminal."

# ---------- Paso 4: compilador y CMake ----------
STEP="4 - compilador y cmake"
info "[4/8] Preparando compilador C++20 y CMake..."
apt_install build-essential pkg-config

gcc_major() { "$1" -dumpversion 2>/dev/null | cut -d. -f1; }
CC_BIN="gcc"; CXX_BIN="g++"

# Agrega el PPA de toolchains SIN add-apt-repository (falla si el keyserver
# tarda): baja la clave por HTTPS y escribe el sources.list a mano.
add_toolchain_ppa() {
    local codename="${UBUNTU_CODENAME:-${VERSION_CODENAME:-}}"
    [[ -n "$codename" ]] || return 1
    local keyring="/usr/share/keyrings/ubuntu-toolchain-r.gpg"
    local fpr="60C317803A41BA51845E371A1E9377A2BA9EF27F"
    retry bash -c "curl -fsSL 'https://keyserver.ubuntu.com/pks/lookup?op=get&search=0x${fpr}' | gpg --dearmor --yes -o '${keyring}'" || return 1
    echo "deb [signed-by=${keyring}] https://ppa.launchpadcontent.net/ubuntu-toolchain-r/test/ubuntu ${codename} main" \
        > /etc/apt/sources.list.d/ubuntu-toolchain-r-test.list
    retry apt-get update -y
}

if [[ "$(gcc_major g++)" -lt 11 ]]; then
    if ! pkg_available g++-11 && [[ "$DISTRO_ID" == "ubuntu" || "$DISTRO_LIKE" == *ubuntu* ]]; then
        info "Agregando PPA ubuntu-toolchain-r/test para g++-11..."
        add_toolchain_ppa || warn "No se pudo agregar el PPA de toolchains."
    fi
    if pkg_available g++-11 && pkg_available gcc-11; then
        apt_install gcc-11 g++-11
    elif pkg_available g++-10 && pkg_available gcc-10; then
        warn "g++-11 no disponible: se usa g++-10 (soporta C++20 en su mayoria)."
        apt_install gcc-10 g++-10
    fi
    for v in 11 10; do
        if command -v "g++-$v" >/dev/null 2>&1; then
            CC_BIN="gcc-$v"; CXX_BIN="g++-$v"; break
        fi
    done
fi
[[ "$(gcc_major "$CXX_BIN")" -ge 10 ]] || fail "No se pudo obtener un compilador C++20 (g++ >= 10)."
ok "Compilador: $($CXX_BIN --version | head -n1)"

CMAKE_BIN="cmake"
cmake_ok() { command -v cmake >/dev/null 2>&1 && version_ge "$(cmake --version | awk 'NR==1 {print $3}')" "3.24"; }
if ! cmake_ok; then
    if [[ -x "${TOOLS}/cmake/bin/cmake" ]]; then
        CMAKE_BIN="${TOOLS}/cmake/bin/cmake"
    else
        info "Descargando CMake ${CMAKE_VERSION} (el del sistema es menor a 3.24)..."
        mkdir -p "$TOOLS"
        cm_file="cmake-${CMAKE_VERSION}-linux-${ARCH}.tar.gz"
        retry curl -fL --retry 3 -o "/tmp/${cm_file}" \
            "https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/${cm_file}"
        mkdir -p "${TOOLS}/cmake"
        tar -xzf "/tmp/${cm_file}" -C "${TOOLS}/cmake" --strip-components=1
        rm -f "/tmp/${cm_file}"
        CMAKE_BIN="${TOOLS}/cmake/bin/cmake"
    fi
fi
ok "CMake: $($CMAKE_BIN --version | head -n1)"

# ---------- Paso 5: dependencias (SDL, audio, video, Qt) ----------
STEP="5 - dependencias del sistema"
info "[5/8] Instalando dependencias..."
FREETYPE_PKG="$(pick_pkg libfreetype-dev libfreetype6-dev)" || fail "No se encontro libfreetype-dev."
GL_PKG="$(pick_pkg libgl-dev libgl1-mesa-dev)" || fail "No se encontro libgl-dev."
EGL_PKG="$(pick_pkg libegl-dev libegl1-mesa-dev)" || fail "No se encontro libegl-dev."
GLIB_PKG="$(pick_pkg libglib2.0-0t64 libglib2.0-0)" || fail "No se encontro libglib2.0-0."
# SDL compilado desde fuente solo habilita video/audio si encuentra estos -dev.
apt_install \
    libsdl2-dev \
    libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth \
    libwavpack1 libwavpack-dev wavpack "$FREETYPE_PKG" \
    "$GL_PKG" "$EGL_PKG" libglu1-mesa-dev \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxinerama-dev \
    libxss-dev libxxf86vm-dev libxfixes-dev libxrender-dev libxkbcommon-dev \
    libasound2-dev libpulse-dev libudev-dev libdbus-1-dev libdrm-dev libgbm-dev \
    libwayland-dev wayland-protocols libxkbcommon-x11-0 \
    libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 \
    libxcb-xinerama0 libxcb-xkb1 libxcb-shape0 libxcb-randr0 libxcb-xfixes0 \
    libfontconfig1 libfontconfig1-dev "$GLIB_PKG" libdbus-1-3
apt_install_optional libxcb-cursor0 libxcb-cursor-dev libglx-dev libopengl-dev

QT_PREFIX_ARG=""
if pkg_available qt6-base-dev; then
    info "Qt6 disponible en apt: se instala desde ahi."
    apt_install qt6-base-dev qt6-base-dev-tools
    apt_install_optional qt6-qpa-plugins
else
    QT_ROOT="${TOOLS}/Qt/${QT_VERSION}/gcc_64"
    if [[ ! -d "$QT_ROOT" ]]; then
        info "Qt6 no esta en apt: se descarga Qt ${QT_VERSION} con aqtinstall (~1 GB)..."
        curl -fsS --max-time 15 -o /dev/null -I https://download.qt.io || \
            fail "No hay acceso a download.qt.io (necesario para descargar Qt)."
        apt_install python3 python3-venv python3-pip
        PYBIN="python3"
        if ! "$PYBIN" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)'; then
            apt_install python3.8 python3.8-venv
            PYBIN="python3.8"
        fi
        # Python.h: algunas dependencias de aqtinstall (pyzstd) se compilan si
        # no hay wheel para esta version de Python.
        apt_install "${PYBIN}-dev" build-essential
        mkdir -p "$TOOLS"
        "$PYBIN" -m venv "${TOOLS}/venv"
        retry "${TOOLS}/venv/bin/pip" install --upgrade pip
        retry "${TOOLS}/venv/bin/pip" install --prefer-binary aqtinstall
        retry "${TOOLS}/venv/bin/aqt" install-qt linux desktop "$QT_VERSION" gcc_64 -O "${TOOLS}/Qt"
    fi
    [[ -d "$QT_ROOT" ]] || fail "No se encontro Qt en ${QT_ROOT} despues de instalarlo."
    QT_PREFIX_ARG="-DCMAKE_PREFIX_PATH=${QT_ROOT}"
fi
ok "Dependencias listas"

# ---------- Paso 6: obtener codigo fuente ----------
STEP="6 - codigo fuente"
info "[6/8] Obteniendo el codigo fuente..."
if [[ -f "${SRC_DIR}/CMakeLists.txt" ]]; then
    info "Usando la copia local del proyecto: ${SRC_DIR}"
else
    TMP_SRC="$(mktemp -d /tmp/taller-clone-XXXXXX)"
    info "Clonando ${REPO_URL} (rama ${BRANCH})..."
    retry git clone --depth 1 --branch "$BRANCH" "$REPO_URL" "$TMP_SRC"
    SRC_DIR="$TMP_SRC"
fi
[[ -f "${SRC_DIR}/CMakeLists.txt" ]] || fail "No se encontro CMakeLists.txt en ${SRC_DIR}."

info "Eliminando instalacion previa (si existe)..."
rm -f "${BIN_DIR}/taller_client" "${BIN_DIR}/taller_server" \
      "${BIN_DIR}/taller_server-bin" "${BIN_DIR}/taller_editor" \
      "${BIN_DIR}/taller_uninstall"
rm -rf "$PREFIX"
mkdir -p "$PREFIX"
# Paquetes que instalo este script (solo los nuevos) para poder desinstalarlos.
# shellcheck disable=SC2086
printf '%s\n' $INSTALLED_NOW > "${PREFIX}/installed-packages.txt"

# ---------- Paso 7: compilar ----------
STEP="7 - compilacion"
info "[7/8] Compilando el juego con ${JOBS} job(s)..."
# shellcheck disable=SC2086
# retry: el configure descarga dependencias (SDL, gtest) por FetchContent.
retry "$CMAKE_BIN" -S "$SRC_DIR" -B "$PREFIX" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$CC_BIN" \
    -DCMAKE_CXX_COMPILER="$CXX_BIN" \
    -DTALLER_MAKE_WARNINGS_AS_ERRORS=OFF \
    -DSDL_PIPEWIRE=OFF \
    -DCMAKE_EXE_LINKER_FLAGS=-pthread \
    "-DCMAKE_CXX_FLAGS=-I${PREFIX}/sdl-shim" \
    -DTALLER_TESTS=ON \
    -DTALLER_TILE_INSPECTOR=OFF \
    -DTALLER_QT_HARNESS=OFF \
    $QT_PREFIX_ARG \
    "-DTALLER_INSTALL_ASSETS_DIR=${DATA_DIR}/assets" \
    "-DTALLER_INSTALL_SOUNDS_DIR=${DATA_DIR}/sounds" \
    "-DTALLER_INSTALL_WORLDS_DIR=${DATA_DIR}/worlds" \
    "-DTALLER_INSTALL_SCENARIOS_DIR=${CONFIG_DIR}/editor/scenarios" \
    "-DTALLER_INSTALL_PREFABS_TOML=${CONFIG_DIR}/editor/prefabs.toml"

# (-pthread: con glibc < 2.34, Ubuntu 20.04, el server no linkea pthread_create sin el.)
# SDL se compila desde fuente: si no encontro los -dev de video/audio compila
# igual pero el juego quedaria sin ventana o sin sonido. Se verifica aca.
sdl_cfg="$(find "$PREFIX/_deps" -name SDL_build_config.h 2>/dev/null | head -n1 || true)"
if [[ -n "$sdl_cfg" ]]; then
    grep -q "define SDL_VIDEO_DRIVER_X11 1" "$sdl_cfg" || \
        fail "SDL se configuro sin soporte de video X11 (faltan librerias -dev)."
    grep -Eq "define SDL_AUDIO_DRIVER_(ALSA|PULSEAUDIO) 1" "$sdl_cfg" || \
        warn "SDL se configuro sin ALSA/PulseAudio: el juego podria no tener sonido."
fi

# El cliente hace #include <SDL2/SDL_mixer.h>, pero el SDL_mixer descargado deja
# el header en include/SDL_mixer.h. En vez de usar libsdl2-mixer-dev del sistema
# (version vieja que se mezcla con el SDL descargado y rompe la compilacion), se
# publica el header descargado bajo SDL2/.
mixer_hdr="$(find "$PREFIX/_deps/sdl2_mixer-src" -name SDL_mixer.h 2>/dev/null | head -n1 || true)"
[[ -n "$mixer_hdr" ]] || fail "No se encontro SDL_mixer.h en las dependencias descargadas."
mkdir -p "${PREFIX}/sdl-shim/SDL2"
cp "$mixer_hdr" "${PREFIX}/sdl-shim/SDL2/SDL_mixer.h"

"$CMAKE_BIN" --build "$PREFIX" --parallel "$JOBS"
ok "Compilacion completada"

info "Ejecutando tests unitarios..."
"${PREFIX}/taller_tests"
ok "Tests unitarios OK"

# ---------- Paso 8: instalar archivos y accesos directos ----------
STEP="8 - instalando archivos"
info "[8/8] Instalando archivos y accesos directos..."
as_user mkdir -p "$BIN_DIR" "${DATA_DIR}/assets" "${DATA_DIR}/sounds" \
    "${DATA_DIR}/worlds" "${CONFIG_DIR}/client" "${CONFIG_DIR}/editor" "$APPS_DIR"
rm -rf "${DATA_DIR}/assets" "${DATA_DIR}/sounds"
mv "${PREFIX}/assets" "${DATA_DIR}/assets"
mv "${PREFIX}/sounds" "${DATA_DIR}/sounds"
# Los TOML se guardan en configuracion; los enlaces permiten que assetPath()
# siga encontrandolos sin cambiar el codigo del cliente.
while IFS= read -r -d '' config_file; do
    relative="${config_file#"${DATA_DIR}/assets/"}"
    destination="${CONFIG_DIR}/client/${relative}"
    mkdir -p "$(dirname "$destination")"
    mv -f "$config_file" "$destination"
    ln -s "$destination" "$config_file"
done < <(find "${DATA_DIR}/assets" -type f -name '*.toml' -print0)
if [[ -d "${SRC_DIR}/editor/scenarios" ]]; then
    rm -rf "${CONFIG_DIR}/editor/scenarios"
    cp -r "${SRC_DIR}/editor/scenarios" "${CONFIG_DIR}/editor/"
fi
if [[ -f "${SRC_DIR}/editor/prefabs.toml" ]]; then
    cp "${SRC_DIR}/editor/prefabs.toml" "${CONFIG_DIR}/editor/"
fi
if [[ -d "${SRC_DIR}/worlds" ]]; then
    cp -r "${SRC_DIR}/worlds/." "${DATA_DIR}/worlds/" 2>/dev/null || true
fi
for icon_src in "${SRC_DIR}/assets"/taller_*_icon.png; do
    if [[ -f "$icon_src" ]]; then
        cp "$icon_src" "$DATA_DIR/"
    fi
done
chown -R "${TARGET_USER}:${TARGET_GROUP}" "$DATA_DIR" "$CONFIG_DIR"

# Copia el script como desinstalador (antes de crear los enlaces).
cp "$(readlink -f "$SELF")" "${PREFIX}/uninstall.sh"
chmod +x "${PREFIX}/uninstall.sh"

# Ejecutables copiados a ~/.local/bin. El wrapper del server lo deja corriendo
# desde DATA_DIR para que las partidas queden en ~/.local/share.
install -m755 "${PREFIX}/taller_client" "${BIN_DIR}/taller_client"
install -m755 "${PREFIX}/taller_editor" "${BIN_DIR}/taller_editor"
install -m755 "${PREFIX}/taller_server" "${BIN_DIR}/taller_server-bin"
cat > "${BIN_DIR}/taller_server" <<EOF
#!/usr/bin/env bash
# El servidor guarda partidas en ./saves; DATA_DIR pertenece al usuario.
mkdir -p "${DATA_DIR}"
cd "${DATA_DIR}" || exit 1
exec "${BIN_DIR}/taller_server-bin" 8080 "\$@"
EOF
chmod +x "${BIN_DIR}/taller_server"
ln -sf "${PREFIX}/uninstall.sh"  "${BIN_DIR}/taller_uninstall"
chown -h "${TARGET_USER}:${TARGET_GROUP}" "${BIN_DIR}/taller_client" \
    "${BIN_DIR}/taller_server" "${BIN_DIR}/taller_server-bin" \
    "${BIN_DIR}/taller_editor" "${BIN_DIR}/taller_uninstall"

# ~/.local/bin en el PATH.
if ! grep -qs '\.local/bin' "${TARGET_HOME}/.bashrc"; then
    echo 'export PATH="$HOME/.local/bin:$PATH"' >> "${TARGET_HOME}/.bashrc"
    chown "${TARGET_USER}:${TARGET_GROUP}" "${TARGET_HOME}/.bashrc"
fi

# Accesos directos (escritorio y menu de aplicaciones).
as_user mkdir -p "$DESKTOP_DIR"
make_desktop() {
    local name="$1" bin="$2" label="$3" args="${4:-}" terminal="${5:-false}"
    local icon="applications-games"
    [[ -f "${DATA_DIR}/${name}_icon.png" ]] && icon="${DATA_DIR}/${name}_icon.png"
    local exec_line="${BIN_DIR}/${bin}"
    [[ -n "$args" ]] && exec_line+=" ${args}"
    local content
    content="[Desktop Entry]
Type=Application
Name=${label}
Exec=${exec_line}
Path=${DATA_DIR}
Terminal=${terminal}
Icon=${icon}
Categories=Game;"
    local dest
    for dest in "${DESKTOP_DIR}/${name}.desktop" "${APPS_DIR}/${name}.desktop"; do
        printf '%s\n' "$content" > "$dest"
        chown "${TARGET_USER}:${TARGET_GROUP}" "$dest"
        chmod 755 "$dest"
    done
    # Marcar como confiable (GNOME / DING)
    local target_uid
    target_uid="$(id -u "$TARGET_USER")"
    if [[ -S "/run/user/${target_uid}/bus" ]]; then
        as_user env HOME="$TARGET_HOME" \
            XDG_RUNTIME_DIR="/run/user/${target_uid}" \
            DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/${target_uid}/bus" \
            gio set "${DESKTOP_DIR}/${name}.desktop" metadata::trusted true 2>/dev/null || true
    fi
}
make_desktop "taller_client" "taller_client" "JUP - Client"
make_desktop "taller_server" "taller_server" "JUP - Server" "" "true"
make_desktop "taller_editor" "taller_editor" "JUP - Editor"
ok "Accesos directos creados en ${DESKTOP_DIR}"

echo ""
ok "El juego fue instalado correctamente."
echo -e "${GREEN}Usa los iconos del escritorio (JUP - Server, JUP - Client, JUP - Editor).${NC}"
echo -e "${GREEN}Tambien desde terminal (abre una nueva): taller_server, taller_client, taller_editor${NC}"
echo -e "${GREEN}Desinstalar: ${PREFIX}/uninstall.sh --uninstall${NC}"
echo -e "${GREEN}Log de instalacion: ${LOG_FILE}${NC}"
