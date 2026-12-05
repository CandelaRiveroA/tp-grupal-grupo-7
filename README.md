<p align="center">
  <img src="assets/logo.webp" alt="Logo" width="950">
</p>

<p align="center">
  <em>Pandamitos — Taller de Programación I (2C2026) — FIUBA</em>
</p>

Juego de simulación de granja 2D multijugador inspirado en **Stardew Valley**, con arquitectura **cliente-servidor**. El **servidor** es autoritativo: administra las partidas, los mundos, los jugadores, los cultivos, el inventario, los NPC y la persistencia en archivos **TOML**. El **cliente** combina un lobby en **Qt6** con el juego en **SDL2**, y el **editor** permite crear y validar mundos desde una interfaz **Qt6**. [Pandamitos Trailer](https://youtu.be/ZyUKnxgsyG8)

---

## 👥 Integrantes

| Nombre y Apellido | Padrón |
| :--- | :---: |
| Candela Rivero Ardissone | 110339
| Jesús Fernández | `111726` |
| Alisson Anampa | `111966` |
| Diego Jose Fernandez Giraldo | `112571` |

---

## 🛠️ Dependencias

* Linux (Ubuntu 18.04+ o Debian 11+)
* CMake (`>= 3.24`)
* Compilador compatible con C++20 (`g++ >= 10`)
* Qt6 Widgets
* SDL2, SDL2_image, SDL2_mixer, SDL2_ttf y SDL2pp
* `toml++` (parseo de escenas, catálogos y partidas)
* GoogleTest (tests)
* Git e internet (CMake descarga SDL2, SDL2pp, toml++ y GoogleTest con `FetchContent`)
* Librerías de desarrollo de X11/Wayland y audio (las usa SDL2 al compilarse)

### Instalación (Debian / Ubuntu)

La instalación se realiza con el script [`installer.sh`](installer.sh). El script resuelve las dependencias, compila el proyecto, ejecuta los tests e instala los binarios y accesos directos:

```bash
sudo ./installer.sh
```

| Comando | Descripción |
| :--- | :--- |
| `sudo ./installer.sh` | Instala el juego y sus dependencias |
| `sudo ./installer.sh --uninstall` | Desinstala el juego |
| `sudo ./installer.sh --uninstall --purge-deps` | Desinstala el juego y los paquetes apt que instaló el script |

Los binarios quedan disponibles en `~/.local/bin` y también se crean accesos directos en el escritorio y en el menú de aplicaciones.

---

## 🚀 Ejecución y Configuración

El servidor debe iniciarse antes que los clientes. El cliente se conecta por defecto a `127.0.0.1:8080` (valores definidos en `client/core/Constants.h`).

### 1. Iniciar el servidor

```bash
taller_server
```

El servidor escucha por defecto en el puerto `8080` y guarda las partidas en el directorio de datos de la instalación. Para detenerlo, escribir `q` y presionar Enter.

### 2. Iniciar el cliente

En otra terminal:

```bash
taller_client
```

Desde el lobby se elige un mundo, se crea o se une una partida mediante un código, y luego se juega con el motor SDL2.

### 3. Abrir el editor de mundos

```bash
taller_editor
```

Los tres programas también se pueden abrir desde los accesos directos del escritorio.

### Tests

El instalador ejecuta los tests unitarios durante la instalación. Si fallan, la instalación se detiene.

### Compilación para desarrollo (opcional)

La instalación no requiere este paso. Para compilar y correr los tests sin instalar:

```bash
make compile-debug
make run-tests
```

---

## 📂 Estructura del Proyecto

```text
.
├── client/                      # Cliente: lobby Qt6 + juego SDL2
│   ├── core/                    # Aplicación, HUD, modales, audio y flujos de juego
│   ├── game/                    # Estado de partida, red, interacción y comandos
│   ├── qt/                      # Pantallas del lobby y servicios Qt
│   ├── sdl/                     # Contexto, loop, render, input, audio, logs y assets
│   └── world/                   # Carga de escenas, catálogos y layouts TOML
├── server/                      # Servidor autoritativo
│   ├── commands/                # Comandos de chat e intenciones del cliente (move, gift, pick, sleep, take, etc.)
│   ├── domain/                  # Entidades, cultivos, inventario, NPC, mapas y animales
│   ├── match*.cpp               # Partidas, persistencia y monitoreo
│   ├── acceptor.*               # Aceptación de conexiones
│   └── server.*                 # Ciclo de vida del servidor
├── editor/                      # Editor de mundos en Qt6
├── common/                      # Modelo de mundos, TOML, tema Qt y utilidades compartidas
├── tests/                       # Tests de protocolo con GoogleTest
├── worlds/                      # Mundos jugables (`.toml` + minimapas)
├── saves/                       # Partidas guardadas por el servidor
├── assets/                      # Iconos de cliente, servidor y editor
├── docs/cheats.md               # Comandos de chat disponibles
├── installer.sh                 # Instalador / desinstalador
├── Makefile                     # Atajos de compilación y tests
└── CMakeLists.txt               # Configuración general del build
```

---

## 📄 Créditos

Parte de la implementación de sockets utilizada en este proyecto está basada en:

- [hands-on-sockets-in-cpp](https://github.com/eldipa/hands-on-sockets-in-cpp), desarrollado por [eldipa](https://github.com/eldipa).
- [hands-on-threads](https://github.com/eldipa/hands-on-threads), desarrollado por [eldipa](https://github.com/eldipa).
- Arquitectura Cliente - Servidor, Taller de Programación I - Cátedra Veiga - FIUBA

El código fue adaptado para integrarlo con las necesidades de este proyecto.

## Licencia

GPL v2
