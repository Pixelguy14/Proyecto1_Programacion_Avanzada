# Fruit Ninja — Proyecto 1 (Programación Avanzada)

Clon de **Fruit Ninja** desarrollado en **C++17** y **OpenGL 3.3 Core**, inspirado en *The Nature of Code* (cap. 2.6). Combina un motor de físicas y colisiones 2D acelerado por SIMD (AVX) con modelos procedurales 3D *low-poly* y audio polifónico.

---

## Características principales

* **Motor híbrido 2D/3D:** Mallas 3D *low-poly* generadas por código (melón, manzana, naranja, limón, plátano y bomba) con *flat shading*, combinadas con físicas 2D (Euler semi-implícito) y corte analítico en mitades.
* **Colisiones aceleradas por hardware:** Detección segmento-círculo vectorizada con instrucciones **AVX (256 bits)** y respaldo escalar automático según la CPU.
* **Estela dinámica y partículas:** Rastro de espada extruido en tiempo real (`GL_TRIANGLE_STRIP`) con desvanecimiento por tiempo, ráfagas de jugo por fruta y explosiones.
* **Audio polifónico:** Sistema de sonido *round-robin* con variación aleatoria de tono (*pitch*) mediante `miniaudio` (con degradación silenciosa si no hay hardware de audio).
* **Progresión y persistencia:** Dificultad incremental, 4 escenarios con transiciones suaves (*crossfade*) y tabla histórica **Top 10** guardada localmente.

---

## 1. Requisitos e Instalación de Dependencias

### Requisitos generales
* **Compilador C++17:** GCC 9+, Clang 10+ o MSVC 2019+
* **CMake 3.16+** y **Git**
* **Python 3.8+** con **Jinja2** (`2.7 – 3.x`) *(necesario para que GLAD2 genere el loader de OpenGL al compilar)*
* **FreeType 2.8+** *(para renderizar la tipografía del HUD)*
* **GPU** compatible con **OpenGL 3.3 Core**

> **Nota:** `GLFW`, `GLAD2` y `GLM` están incluidos como submódulos en `external/`, mientras que `stb_image` y `miniaudio` vienen integrados directamente en el repositorio. No instales versiones del sistema para evitar conflictos.

**Debian / Ubuntu / Mint:**
```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config python3 python3-venv python3-jinja2 \
                 libgl1-mesa-dev libwayland-dev libxkbcommon-dev xorg-dev libfreetype-dev
```

**Fedora / RHEL:**

```bash
sudo dnf install gcc-c++ make cmake git pkgconf-pkg-config python3 python3-jinja2 \
                 mesa-libGL-devel wayland-devel libxkbcommon-devel \
                 libXcursor-devel libXi-devel libXinerama-devel libXrandr-devel freetype-devel
```

**Arch / Manjaro:**

```bash
sudo pacman -S --needed base-devel cmake git pkgconf python python-jinja2 \
                       mesa wayland libxkbcommon libxcursor libxi libxinerama libxrandr freetype2

```

---

## 2. Descarga y Compilación

### 1. Clonar el repositorio con submódulos

```bash
git clone --recurse-submodules <URL-del-repositorio>
cd Proyecto1_Programacion_Avanzada

```

*(Si ya clonaste sin submódulos, ejecuta: `git submodule update --init --recursive`)*

### 2. Configurar entorno de Python (si no instalaste Jinja2 desde el sistema)

```bash
python3 -m venv .venv
source .venv/bin/activate        # Windows PowerShell: .venv\Scripts\Activate.ps1
pip install "jinja2>=2.7,<4"

```

### 3. Compilar (Out-of-source build)

```bash
cmake -S . -B build
cmake --build build --parallel

```

---

## 3. Ejecución y Controles

Ejecuta el binario generado según tu sistema operativo:

* **Linux / macOS:** `./build/bin/FruitNinja`
* **Windows (MSVC):** `.\build\bin\Release\FruitNinja.exe`
* **Windows (MinGW):** `.\build\bin\FruitNinja.exe`

### Reglas de juego

* Desliza el **mouse** para cortar frutas. Cada fruta partida suma **1 punto**; dejar caer una fruta entera resta **1 vida** (tienes **3 vidas**).
* Evita las **bombas** (cuerpo oscuro con mecha encendida): cortar una termina la partida al instante.
* Al iniciar, la consola indicará si el motor está utilizando la ruta vectorial `AVX` o la `escalar`, además de la ruta exacta del archivo de récords.

### Controles del teclado

| Tecla | Menú Principal | En Partida | Pausa | Game Over |
| --- | --- | --- | --- | --- |
| `Enter` / `Espacio` | Iniciar juego | — | — | Jugar de nuevo |
| `Esc` | Salir | Pausar | Continuar | Volver al menú |
| `P` | — | Pausar | Continuar | Volver al menú |
| `R` | — | — | Reiniciar | Jugar de nuevo |
| `M` | — | — | Volver al menú | — |

*(Al lograr un puntaje dentro del **Top 10**, podrás escribir un nombre de hasta 10 caracteres alfanuméricos usando `A-Z`, `0-9`, `Espacio`, `Backspace` para borrar, `Enter` para guardar y `Esc` para omitir).*

---

## Documentación y Licencia

* **Reporte técnico completo:** [`Proyecto_1_Programacion_Avanzada_entregable.pdf`](https://www.google.com/search?q=Proyecto_1_Programacion_Avanzada_entregable.pdf)
* **Licencia:** Distribuido bajo la licencia [MIT](https://www.google.com/search?q=LICENSE).

---

## Comandos para compilar en pandoc el proyecto:

La versión más detallada del reporte:
```bash
pandoc Proyecto1_3.md \
  -o Proyecto_1_Programacion_Avanzada.pdf \
  --pdf-engine=xelatex \
  --resource-path=.:Proyecto_1_Programacion_Avanzada \
  -V geometry:margin=2cm \
  -V header-includes="\usepackage{graphicx}"
```

Una versión más resumida:
```bash
pandoc Proyecto1_4.md \
  -o Proyecto_1_Programacion_Avanzada_entregable.pdf \
  --pdf-engine=xelatex \
  --resource-path=.:Proyecto_1_Programacion_Avanzada \
  -V geometry:margin=2cm \
  -V header-includes="\usepackage{graphicx}"
```