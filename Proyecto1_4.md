\noindent
\begin{minipage}[c]{0.23\textwidth}
  \centering
  \includegraphics[width=\linewidth]{src/graphics/assets/cinves_logo.png}
\end{minipage}
\hfill
\begin{minipage}[c]{0.73\textwidth}
  {\Huge \textbf{Proyecto 1}}\\[0.3cm]
  {\Large Clon de \textit{Fruit Ninja} en C++17 y OpenGL 3.3}\\[0.3cm]
  \textbf{Centro de Investigación y de Estudios Avanzados del Instituto Politécnico Nacional}\\
  Unidad Zacatenco - Departamento de Computación\\[0.3cm]
  \textbf{Programación Avanzada}\\
  Dr. Cuauhtemoc Mancillas López\\[0.3cm]
  José Julián Sierra Álvarez\\
  \textit{Maestría en Ciencias en Computación}\\[0.2cm]
  10 de Diciembre de 2026
\end{minipage}
\vspace{0.5cm}
\hrule
\vspace{0.5cm}

---

## Introducción

El desarrollo de aplicaciones gráficas interactivas en tiempo real constituye uno de los problemas más completos dentro de la ingeniería de software y el cómputo de alto desempeño, ya que exige orquestar de manera simultánea simulación física determinista, geometría computacional, renderizado acelerado por hardware, síntesis de audio polifónicoy gestión estricta de memoria dentro de presupuestos temporales de pocos milisegundos por fotograma. A diferencia del empleo de motores comerciales prefabricados que ocultan la interacción con el hardware subyacente, construir una arquitectura propia desde cero en C++17 sobre la interfaz programable OpenGL 3.3 *Core Profile* permite ejercer control directo sobre el pipeline gráfico de la Unidad de Procesamiento Gráfico (GPU), el almacenamiento de los datos de forma consecutiva en la memoria (disposición contigua de los datos) en memoria principal y el aprovechamiento de extensiones vectoriales del procesador central (CPU).

El objetivo principal de este proyecto consiste en diseñar, implementar y validar un videojuego arcade interactivo en tiempo real inspirado en *Fruit Ninja*, desarrollado íntegramente en C++17 y OpenGL 3.3 *Core Profile*. Como objetivos específicos, el trabajo busca emular un motor de cinemática bidimensional basado en integración numérica simpléctica para resolver ecuaciones de movimiento, construir un pipeline gráfico híbrido capaz de combinar mallas tridimensionales facetadas generadas proceduralmente con formas geometricas basicas, acelerar la detección analítica de colisiones mediante instrucciones vectoriales SIMD AVX de 256 bits con dynamic dispatching en tiempo de ejecución, y estructurar el código bajo principios de desacoplamiento arquitectónico, polimorfismo y gestión determinista de recursos.

---

## Marco Teórico

### Álgebra Lineal, Sistemas de Coordenadas y Cinemática Discreta

El movimiento en simulaciones físicas interactivas se modela sobre un espacio euclidiano con un sistema de coordenadas cartesiano. Siguiendo los fundamentos de Daniel Shiffman en *The Nature of Code*, cada objeto dinámico se describe mediante tres vectores interdependientes: posición ($\vec{p}$), velocidad ($\vec{v}$) y aceleración ($\vec{a}$) [1]. En un espacio bidimensional $\mathbb{R}^2$, las operaciones básicas incluyen la suma y resta por componentes, el escalamiento, el producto punto ($\vec{u} \cdot \vec{v} = u_x v_x + u_y v_y$) para proyectar direcciones, la norma euclidiana ($\Vert{}\vec{v}\Vert{} = \sqrt{v_x^2 + v_y^2}$) para medir distancias o magnitudes, y los vectores ortogonales obtenidos al rotar noventa grados ($\vec{v}_\perp = (-v_y, v_x)$) [1]. En C++, encapsular estas operaciones en una plantilla `Vector2D<T>` permite independizar los cálculos físicos del tipo de dato numérico y desacoplar la lógica matemática de las bibliotecas gráficas [13].

Una vez definido el espacio, el movimiento de los cuerpos bajo fuerzas constantes —como la gravedad $\vec{g} = (0, -g)$— se calcula mediante integración numérica en pasos discretos de tiempo ($\Delta t$) [1]. El método de Euler explícito calcula la nueva posición usando únicamente la velocidad al inicio del intervalo ($\vec{p}_{t+\Delta t} = \vec{p}_t + \vec{v}_t \cdot \Delta t$, seguido de $\vec{v}_{t+\Delta t} = \vec{v}_t + \vec{a} \cdot \Delta t$) [1]. Sin embargo, al avanzar sobre la tangente inicial, este método introduce una ganancia artificial de energía en trayectorias parabólicas, alterando las alturas máximas y generando inestabilidad numérica [1]. Para evitar este problema sin el costo computacional de métodos más complejos como Runge-Kutta de cuarto orden, se utiliza el método de Euler semi-implícito (o simpléctico), que primero actualiza la velocidad y luego usa ese nuevo valor para calcular la posición [27]:

$$\vec{v}_{t+\Delta t} = \vec{v}_t + \vec{a} \cdot \Delta t$$

$$\vec{p}_{t+\Delta t} = \vec{p}_t + \vec{v}_{t+\Delta t} \cdot \Delta t$$

Al usar la velocidad del instante $t+\Delta t$, este enfoque mantiene estable la energía mecánica durante toda la simulación [27]. Además, si un proyectil lanzado verticalmente bajo gravedad $g$ debe alcanzar una altura máxima específica ($h$), la cinemática clásica permite calcular su velocidad vertical inicial ($v_y$) igualando la energía cinética inicial con la energía potencial en el punto más alto ($\frac{1}{2} m v_y^2 = m g h$), lo que da la relación exacta $v_y = \sqrt{2gh}$ y evita ajustar valores a prueba y error [1], [25].

### Pipeline Gráfico Programable, Superficies Paramétricas e Iluminación 3D

En el renderizado acelerado por hardware, OpenGL 3.3 *Core Profile* reemplaza el antiguo pipeline de funciones fijas por uno programable que se ejecuta en la GPU [3], [6]. Los datos geométricos viajan de la memoria principal a la memoria de video (VRAM) mediante Objetos de Búfer de Vértices (*VBO*) y Objetos de Arreglos de Vértices (*VAO*), que definen el formato y la zancada (*stride*, o bytes entre atributos consecutivos), junto con Búferes de Elementos (*EBO*) para reutilizar vértices compartidos [3], [6], [7]. Cada vértice pasa por etapas programadas en GLSL: el *Vertex Shader* transforma las coordenadas al espacio normalizado del dispositivo (*NDC*) mediante las matrices de Modelo, Vista y Proyección ($MVP$), mientras que el *Fragment Shader* determina el color final de cada píxel rasterizado [3], [7], [21].

Para crear volúmenes 3D sin depender de modelos externos, se generan superficies paramétricas mediante algoritmos basados en coordenadas esféricas (latitud y longitud), cilindros, conos y perfiles extruidos sobre curvas [15], [16]. Para asegurar que estas mallas sean consistentes, todos los triángulos deben seguir un mismo orden de vértices (*winding order*) con vectores normales apuntando hacia afuera [15]. Dado un triángulo con vértices $\vec{A}$, $\vec{B}$ y $\vec{C}$, su normal se calcula con el producto cruz $(\vec{B} - \vec{A}) \times (\vec{C} - \vec{A})$ y se compara con un vector exterior mediante producto punto; si apunta hacia adentro, basta con intercambiar dos vértices para corregir su orientación [15].

Para lograr un acabado estético tipo *low-poly*, se aplica sombreado plano (*flat shading*) usando una versión simplificada del modelo de iluminación de Phong [3], [7]. A diferencia del sombreado de Gouraud, que suaviza las transiciones interpolando normales entre vértices, el sombreado plano asigna una única normal $\vec{N}$ a toda la cara del triángulo [3], [7]. Si el objeto sufre escalados no uniformes, las normales se ajustan con la matriz normal ($\mathbf{N} = (\mathbf{M}_{\text{modelo}}^{-1})^T$) para mantener su perpendicularidad respecto a la superficie [6], [7]. En el *Fragment Shader*, la luz final suma una componente ambiental fija y una componente difusa basada en el producto punto entre la normal unitaria $\vec{N}$ y la dirección de la luz $\vec{L}$ [6], [7]:

$$I = I_{\text{ambiental}} + I_{\text{difusa}} \cdot \max(\vec{N} \cdot \vec{L}, 0)$$

La superposición correcta entre objetos 3D opacos se gestiona activando la prueba de profundidad (*Depth Testing* o *Z-buffer*), que descarta los fragmentos ocultos detrás de otros más cercanos a la cámara [3], [7]. No obstante, en arquitecturas híbridas donde se dibujan elementos 2D sobre una escena 3D, es necesario desactivar el *Z-buffer* en la capa 2D y activar la mezcla de transparencias (*Alpha Blending* con `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) para evitar cortes visuales [3], [7].

### Geometría Computacional: Intersección Segmento-Círculo, Slicing Híbrido y Extrusión de Trazos

La interacción directa con el cursor en escenas gráficas requiere detectar intersecciones geométricas y dibujar trazos continuos [2], [9]. Mientras que en entornos 3D completos seleccionar objetos (*picking*) implica lanzar un rayo invirtiendo la matriz $MVP$ [2], en juegos cuya acción ocurre sobre un plano 2D basta con evaluar el cruce entre el recorrido del cursor y las áreas circulares de los objetos [1], [2]. Dado un segmento definido por los puntos $\vec{A}$ y $\vec{B}$, y un círculo con centro $\vec{C}$ y radio $r$, el punto $\vec{P}$ del segmento más cercano al centro se obtiene proyectando $\vec{C} - \vec{A}$ sobre $\vec{B} - \vec{A}$ y limitando el parámetro $t$ al rango $[0, 1]$ [1], [2]:

$$t = \text{clamp}\left(\frac{(\vec{C} - \vec{A}) \cdot (\vec{B} - \vec{A})}{\Vert{}\vec{B} - \vec{A}\Vert{}^2}, 0, 1\right), \quad \vec{P} = \vec{A} + t(\vec{B} - \vec{A})$$

Para mejorar el rendimiento en tiempo real, la colisión se verifica comparando distancias al cuadrado ($\Vert{}\vec{C} - \vec{P}\Vert{}^2 \le r^2$) en lugar de calcular raíces cuadradas ($\Vert{}\vec{C} - \vec{P}\Vert{} \le r$), controlando además los segmentos de longitud cero ($\Vert{}\vec{B} - \vec{A}\Vert{}^2 = 0$) para evitar divisiones por cero [1], [2].

En cuanto al corte visual de los objetos (*slicing*), dividir mallas 3D complejas en tiempo real exige calcular intersecciones plano-triángulo, re-triangular caras y generar nuevas superficies internas (*capping*), un proceso computacionalmente costoso [4], [5]. Como solución eficiente, los sistemas híbridos sustituyen el modelo 3D cortado por dos polígonos 2D alineados al ángulo del corte ($\theta = \text{atan2}(\Delta y, \Delta x)$) que salen impulsados en direcciones opuestas [1], [4], [5]. Asimismo, como el grosor máximo de las líneas nativas en OpenGL Core Profile depende de los controladores de video, la estela del cursor se construye dinámicamente como una cinta de triángulos (`GL_TRIANGLE_STRIP`), expandiendo cada punto a lo largo de su normal $\vec{N} = (-T_y, T_x)$ con un ancho $w_i$ y opacidad $\alpha_i$ que disminuyen conforme el trazo envejece [9].

### Paralelismo a Nivel de Datos mediante Vectorización SIMD (AVX)

Cuando el rastro del cursor acumula decenas de segmentos que deben comprobarse contra varios proyectiles en cada fotograma, evaluarlos uno por uno puede reducir el rendimiento [12]. Como la prueba segmento-círculo aplica exactamente las mismas operaciones matemáticas a distintos grupos de coordenadas, es un caso ideal para instrucciones SIMD (*Single Instruction, Multiple Data*) [11], [12].

Las instrucciones AVX (*Advanced Vector Extensions*) de los procesadores x86 utilizan registros de 256 bits (`__m256`) capaces de procesar ocho números flotantes de precisión simple al mismo tiempo [11]. Usando intrínsecos vectoriales, se cargan ocho segmentos simultáneamente en registros `__m256` para calcular en paralelo restas, productos punto, filtros contra segmentos degenerados (`_mm256_blendv_ps`), límites de rango (`_mm256_max_ps` y `_mm256_min_ps`) y comparaciones de distancia (`_mm256_cmp_ps`), compactando los ocho resultados en una máscara de bits con `_mm256_movemask_ps` [11]. Para mantener la compatibilidad con procesadores antiguos o arquitecturas no x86, el programa detecta las capacidades de la CPU al ejecutarse (*runtime dispatch*) y alterna entre la versión vectorizada y un bucle convencional [11], [12].

### Arquitectura de Software, Gestión Determinista de Recursos y Audio Polifónico

Para organizar el flujo de la aplicación sin generar dependencias rígidas, se utiliza una Máquina de Estados Finitos (FSM), dividiendo el ciclo de vida del programa en estados independientes donde cada uno gestiona su propia lógica y renderizado [26]. En C++17, la gestión segura de memoria en CPU y GPU se basa en el principio RAII (*Resource Acquisition Is Initialization*), vinculando la duración de los recursos al ciclo de vida de sus objetos mediante punteros inteligentes (`std::unique_ptr`), destructores virtuales y el patrón *erase-remove* [13], [14]. Además, el patrón PIMPL (*Pointer to Implementation*) oculta bibliotecas externas pesadas detrás de un puntero opaco, acelerando la compilación y manteniendo limpias las interfaces [13].

Finalmente, los estados binarios de las entidades se almacenan de forma compacta mediante banderas de bits (`|`, `&`, `^`, `&= ~`), mientras que las texturas y sonidos se organizan en tablas hash (`std::unordered_map`) con acceso en tiempo constante promedio $O(1)$. Para el texto, los caracteres vectoriales se rasterizan previamente con FreeType [10] y se agrupan en un único atlas monocromático de $10 \times 10$ celdas, optimizando el enfoque de una textura por carácter descrito en [8]. En el sistema de audio, la reproducción simultánea de múltiples cortes se maneja mediante un banco polifónico (capaz de reproducir varios sonidos a la vez) gestionado por turnos (*round-robin*) con variación aleatoria de tono (*pitch*) [19], desactivándose de forma silenciosa si no se detecta hardware de sonido [18].

---

## Metodología

### Enfoque Incremental por Hitos y Arquitectura Desacoplada Multiplataforma

El proyecto se desarrolló de forma iterativa en cinco etapas funcionales (*sprints*), seguidas de una fase final para guardar las puntuaciones históricas. Cada etapa contó con objetivos técnicos claros y pruebas de validación antes de agregar nuevas funciones. La arquitectura aplicó una separación estricta de responsabilidades: los módulos de física (`Physics2D`), vectores (`Vector2D<T>`), colisiones (`Collision`) y reglas del juego (`GameSession`) funcionan con tipos matemáticos propios sin depender de librerías gráficas ni de sonido, delegando el dibujado a `Renderer` y el audio a `AudioEngine` [13], [14].

Para garantizar que el proyecto compile en Linux, macOS y Windows, se configuró una compilación fuera del directorio de código fuente (*out-of-source build*) mediante CMake 3.16 y el estándar C++17. Las librerías principales —GLFW, GLAD2 (generado con Python y Jinja2) y GLM— [10], [17], [18] se integraron como submódulos en el repositorio, junto con FreeType para fuentes tipográficas y las librerías de cabecera única `stb_image` y `miniaudio` [3], [20], [22], [23]. Cada avance se verificó compilando sin advertencias (`-Wall -Wextra -Wpedantic`), ejecutando 200,000 pruebas unitarias aleatorias para confirmar que la ruta vectorizada SIMD AVX diera los mismos resultados que la versión escalar [11], y realizando pruebas visuales fuera de pantalla (*offscreen*) mediante *Framebuffers* (nota: este script de pruebas de estrés no se incluye en el archivo `.zip`).

Dentro de la arquitectura, GLFW, GLAD2 y GLM cumplen funciones específicas para aislar el motor de juego del sistema operativo y la GPU: GLFW crea la ventana, el contexto OpenGL 3.3 y lee el teclado y ratón; GLAD2 carga dinámicamente las funciones del perfil Core de OpenGL; y GLM aporta las estructuras de vectores y matrices necesarias para la física y las transformaciones de Modelo, Vista y Proyección.

### Diseño del Motor Híbrido 2D/3D, Trazado de Interacción e Iluminación

Las primeras etapas usaron un diseño puramente 2D para validar el polimorfismo de las entidades, la integración de Euler semi-implícita, el rastro del cursor y el corte segmento-círculo [1]. Una vez que la jugabilidad funcionó correctamente, el motor evolucionó a un esquema híbrido 2D/3D para evitar el alto costo de cortar mallas 3D en tiempo real [4], [5]. Para unificar las coordenadas de la física 2D con los modelos 3D, se utilizó OpenGL 3.3 *Core Profile* con una proyección ortográfica compartida `glm::ortho(0.0f, 1920.0f, 0.0f, 1080.0f, -1000.0f, 1000.0f)` [3], [6]. Este amplio rango de profundidad en el eje $Z$ ($[-1000, 1000]$) permite que los objetos 3D roten libremente sin recortarse, manteniendo su centro alineado con la lógica bidimensional [3], [6].

En este sistema híbrido, el cursor no utiliza lanzamiento de rayos 3D (*raycasting*) mediante inversión de matrices [2], sino que guarda hasta 24 puntos recientes en una cola doble (`std::deque`) con una duración máxima de $0.18\text{ s}$. Esta estela se dibuja como una cinta dinámica `GL_TRIANGLE_STRIP` expandida a lo largo de la normal $\vec{N} = (-T_y, T_x)$ de cada segmento, reduciendo su grosor y opacidad conforme pasa el tiempo [9]. Para ordenar correctamente los elementos 3D y 2D, cada fotograma se dibuja en dos fases: primero, una pasada 3D con `GL_DEPTH_TEST` activo para renderizar las mallas *low-poly* con sombreado plano, luz direccional fija y luz ambiental (`uAmbient = 0.38f`) usando la matriz normal $\mathbf{N} = (\mathbf{M}_{\text{modelo}}^{-1})^T$ [3], [6], [7], [15]; segundo, una pasada 2D con la prueba de profundidad apagada y mezcla de transparencias activa (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) para superponer las mitades cortadas (`GL_TRIANGLE_FAN`), partículas, el trazo de la espada y los textos de la interfaz [7], [8], [10].

### Arquitectura de Subsistemas: FSM, RAII, Audio Round-Robin y Persistencia

El flujo general del juego se controla mediante una Máquina de Estados Finitos (`GameState`) con cinco estados independientes (`kMenu`, `kPlaying`, `kPaused`, `kNameEntry` y `kGameOver`), que centralizan las transiciones por teclado o derrota [26]. Cada estado gestiona los sistemas activos y realiza transiciones suaves de opacidad (*crossfade*) de $0.8\text{ s}$ entre cuatro escenarios del dojo [7].

| Estado (`GameState`) | Lógica Activa de Simulación | Escenario de Fondo (`BackgroundScene`) | Capa de Interfaz (`GameUi`) | Disparador de Transición / Condición de Salida |
| --- | --- | --- | --- | --- |
| `kMenu` | Totalmente congelada; sin física ni generación de proyectiles. | `kOutside` (`dojo_outside.png`) | Título principal, instrucciones y tabla lateral Top 10. | Tecla `Enter` o `Espacio` $\rightarrow$ `kPlaying` (reinicia sesión); `Esc` cierra ventana. |
| `kPlaying` | Completa (`GameSession::update`): física de Euler, spawner, colisiones y partículas. | `kRoom` (`dojo_inside.png`) | Marcador superior en tiempo real (`PUNTOS` y `VIDAS`). | Tecla `P` o `Esc` $\rightarrow$ `kPaused`; cero vidas o bomba $\rightarrow$ evalúa `qualifies()`. |
| `kPaused` | Congelada; detención temporal del avance físico de las entidades. | `kInside` (`dojo_room.png`) | Capa semitransparente con opciones de reanudación, reinicio o menú. | Tecla `P` o `Esc` $\rightarrow$ `kPlaying`; `R` reinicia partida; `M` $\rightarrow$ `kMenu`. |
| `kNameEntry` | Parcial (`updateEffects`): física congelada, partículas residuales activas. | `kNursery` (`dojo_nursery.png`) | Formulario de captura alfanumérica para nuevo récord (máx. 10 caracteres). | Califica en Top 10; `Enter` guarda en disco $\rightarrow$ `kGameOver`; `Esc` omite guardado. |
| `kGameOver` | Parcial (`updateEffects`): simulación detenida, explosión residual activa. | `kNursery` (`dojo_nursery.png`) | Resultado final, causa de derrota y Top 10 con nuevo récord resaltado. | Tecla `Enter`, `Espacio` o `R` $\rightarrow$ `kPlaying`; `Esc` o `P` $\rightarrow$ `kMenu`. |

: Estados, lógica activa, escenario, interfaz y transiciones de la máquina de estados.

Para administrar los recursos multimedia, la clase `AssetManager` emplea dos tablas hash (`std::unordered_map`) con gestión de memoria RAII, indexando por nombre las texturas con *mipmaps* y los sonidos [13], [14], [20]. En el módulo de audio, `miniaudio` se oculta detrás del patrón PIMPL (`AudioEngine` y `Sound`) [13] para evitar incluir su cabecera de más de $4\text{ MB}$ en todo el código; además, utiliza cuatro canales predecodificados por sonido en turnos (*round-robin*) con variación aleatoria de tono ($[0.90, 1.15]$) [19], desactivándose sin errores si no hay tarjeta de sonido [18]. Finalmente, la clase `HighScoreTable` guarda las diez mejores puntuaciones en un archivo de texto dentro de la carpeta de datos del usuario del sistema operativo. Por su parte, el módulo `AssetPaths` (`src/core/AssetPaths.h/.cpp`) usa su método `resolve()` para buscar los archivos en una lista ordenada de rutas (la ruta inyectada por CMake `FRUITNINJA_SOURCE_DIR`, seguida de `src/graphics/assets/`, `../src/graphics/assets/` y `../../src/graphics/assets/`), permitiendo ejecutar el juego desde la raíz, `build/` o `build/bin/` sin rutas fijas.

---

## Desarrollo

### Bases del Proyecto, Entorno Multiplataforma y Bucle Inicial

En la etapa inicial se configuró el sistema de compilación en `CMakeLists.txt` usando CMake 3.16 [23] y el estándar C++17. Se integraron como submódulos GLFW, GLAD2 y GLM, junto con la librería FreeType del sistema (`find_package(Freetype REQUIRED)`) y una regla explícita para evitar que los archivos compilados se mezclen con el código fuente. Se creó la clase `Window` (`src/core/Window.h/.cpp`) como un objeto no copiable encargado de abrir una ventana de $1920 \times 1080$ píxeles con OpenGL 3.3 *Core Profile* y un búfer de profundidad de 24 bits, separando la lectura de eventos (`Window::pollEvents()`) del cálculo de tiempo entre fotogramas (`Window::updateDeltaTime()`).

Dentro de `src/main.cpp`, la función `main()` inicializa en orden `Window`, `Renderer`, `Input`, `AudioEngine`, `AssetManager`, `Background`, `GameSession`, `GameUi` y `HighScoreTable`, y los libera en orden inverso al cerrar el programa. En el bucle principal `runGameLoop()`, el paso de tiempo $\Delta t$ se limita a un máximo de `kMaxFrameTime = 0.05f` ($50\text{ ms}$) para evitar saltos físicos si la ventana se congela o se arrastra. Al mismo tiempo, se definió la clase base abstracta `GameObject` (`src/core/GameObject.h`) con los métodos virtuales `update(float dt)` y `render(Renderer&)`, destructor virtual e indicador `uses3D()`, estableciendo la interfaz común para todas las entidades.

Se aplica el patrón RAII mediante punteros inteligentes `std::unique_ptr`. Por su parte, la estructura `Mesh` guarda únicamente los identificadores de OpenGL y libera los búferes en la GPU (`glDeleteBuffers`, `glDeleteVertexArrays`, `glDeleteTextures`) de forma controlada al apagar el contexto gráfico.

### Implementación del Motor de Físicas 2D y Cinemática de Lanzamiento

Sobre esta base se desarrolló la librería matemática en `src/math/Vector2D.h` mediante la plantilla `Vector2D<T>`, sobrecargando los operadores aritméticos (`+`, `-`, `*`, `/`, `+=`, `-=`, `*=`, `/=`, negación e igualdad) e implementando producto punto (`dot`), norma (`length`), norma al cuadrado (`lengthSquared`), normalización (`normalized`) y vector perpendicular (`perpendicular`). Con ella se construyó el módulo `Physics2D` (`src/physics/Physics2D.h/.cpp`), donde `PhysicsBody` agrupa posición, velocidad y aceleración, mientras `Physics2D::integrate()` aplica Euler semi-implícito con gravedad constante `kGravity = (0, -980)` $\text{px/s}^2$, complementado con `integrateRotation()` acotada mediante `std::fmod`.

La clase `Fruit` (`src/entities/Fruit.h/.cpp`) hereda de `GameObject`, añadiendo rotación y desactivación automática cuando cae por debajo del borde inferior de la pantalla con velocidad vertical negativa (eliminando así los elementos fuera de juego). Para lanzar objetos continuamente, se implementó `Spawner` (`src/entities/Spawner.cpp`) usando un generador de números aleatorios Mersenne Twister (`std::mt19937`) inicializado con el reloj `std::chrono::steady_clock` [24]. En cada llamada a `Spawner::trySpawn(float dt)`, al cumplirse el tiempo de espera, `spawnFruit()` coloca la fruta justo debajo de la pantalla ($y = -r$) en una posición horizontal aleatoria entre el $20\%$ y el $80\%$ del ancho (`kSpawnXMinFactor` y `kSpawnXMaxFactor`). La velocidad vertical inicial se calcula analíticamente en `launchSpeedForApex(float apex)` mediante `std::sqrt(2.0f * gravity * apex)` a partir de una altura máxima sorteada entre el $45\%$ y el $80\%$ de la pantalla (`kMinApexFactor` y `kMaxApexFactor`). Todas las entidades activas se guardan en un `std::vector<std::unique_ptr<GameObject>>` dentro de `GameSession`.

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig01_frutas_2d.jpg}
\caption{Frutas bidimensionales generadas proceduralmente en pantalla durante el primer sprint.}
\label{fig:frutas-2d}
\end{figure}

### Interacción de Entrada/Salida y Extrusión Dinámica de la Estela

Para leer las acciones del jugador, se implementó el módulo `Input` (`src/core/Input.h/.cpp`), registrando callbacks de GLFW para posición del cursor, clics, teclas y escritura de texto vinculados mediante `glfwSetWindowUserPointer`. Al mover el puntero, `Input` oculta el cursor del sistema e invierte el eje vertical ($y_{\text{juego}} = \text{alto} - y_{\text{GLFW}}$) para adaptarlo a las coordenadas de OpenGL. Sobre estos datos trabaja la clase `Blade` (`src/entities/Blade.h/.cpp`), que guarda los últimos 24 puntos del cursor en una cola doble (`std::deque<TrailPoint>`), descartando movimientos menores a $2\text{ px}$ para evitar segmentos nulos y eliminando cada punto tras $0.18\text{ s}$ para que la estela desaparezca suavemente incluso al detener el ratón.

En la parte gráfica, `Renderer::drawTrail()` y `buildTrailVertices()` (`src/graphics/Renderer.cpp`) generan en cada fotograma una cinta poligonal (`GL_TRIANGLE_STRIP`) dentro de un búfer dinámico (`GL_DYNAMIC_DRAW`). Para cada punto del recorrido se calcula su dirección tangente respecto a los nodos vecinos, se obtiene su normal perpendicular $\vec{N} = (-T_y, T_x)$ y se crean dos vértices laterales separados según el grosor actual (`2.5` a `14 px`) y la opacidad restante, dibujados con un shader propio que suaviza la transparencia por vértice.

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig02_estela.jpg}
\caption{Estela del cursor reconstruida como una cinta poligonal con opacidad decreciente.}
\label{fig:estela}
\end{figure}

### Intersección Geométrica, Vectorización SIMD (AVX) y División en Mitades

La mecánica de corte combina álgebra de bits, geometría analítica y vectorización SIMD. El estado de cada `Fruit` se guarda de forma compacta en un entero `unsigned int m_flags` mediante banderas binarias de `FruitFlag` (`kActive = 1u << 0`, `kSliced = 1u << 1`, `kBomb = 1u << 2`) operadas a nivel de bits (`|=`, `&= ~`, `^=` y `&`), permitiendo combinar estados como una bomba activa. En cada fotograma, `Blade` actualiza un arreglo `std::vector<Collision::Segment>` ordenado del trazo más reciente al más antiguo y delega la detección a `Collision::firstSegmentHit()` en `src/math/Collision.cpp`.

La función base `Collision::segmentIntersectsCircle()` proyecta el centro de la fruta sobre el segmento mediante `toCenter.dot(segment) / lengthSquared`, limita $t$ al rango $[0, 1]$ con `std::clamp` (asignando $t = 0$ si el segmento tiene longitud cero) y verifica el impacto con `(center - closest).lengthSquared() <= radius * radius` sin usar raíces cuadradas. Si el programa se compila con `FRUITNINJA_ENABLE_AVX` y `avxAvailable()` detecta soporte en la CPU mediante `__builtin_cpu_supports("avx")`, `Collision::firstSegmentHit()` evalúa bloques de ocho segmentos a la vez llamando a `hitMask8()`, compilada con `__attribute__((target("avx")))`. Esta rutina carga ocho segmentos en registros `__m256` con `_mm256_setr_ps`, calcula restas y productos punto en paralelo, evita divisiones por cero con `_mm256_blendv_ps`, acota $t$ mediante `_mm256_max_ps` y `_mm256_min_ps`, y evalúa la distancia con `_mm256_cmp_ps` (`_CMP_LE_OQ`). La máscara booleana se convierte en un entero de 8 bits con `_mm256_movemask_ps` y se recorre mediante desplazamientos de bits para hallar el primer impacto en orden cronológico; los segmentos sobrantes o las CPU sin AVX usan la versión escalar equivalente.

Al cortar una fruta normal, `Fruit::slice(cutDirection)` calcula el ángulo del tajo con `std::atan2`, apaga `kActive`, enciende `kSliced` y crea dos objetos `FruitHalf` (`src/entities/FruitHalf.h/.cpp`) separados a lo largo de `direction.perpendicular()`, impulsados en direcciones opuestas y con giros contrarios (`±kHalfSpinSpeed`).

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig03_corte_mitades.jpg}
\caption{Corte de una fruta y separación de las dos mitades con velocidades divergentes.}
\label{fig:corte}
\end{figure}

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig04_mitades_siluetas.jpg}
\caption{Mitades bidimensionales con silueta poligonal superpuestas a la escena tridimensional.}
\label{fig:mitades}
\end{figure}

Las instrucciones AVX de 256 bits funcionan mejor con memoria alineada a 32 bytes. En este proyecto, los datos se cargan en los registros `__m256` mediante intrínsecos de empaquetado como `_mm256_setr_ps`, evitando errores de memoria aunque los segmentos en RAM no estén alineados estrictamente.

### Gamificación del Entorno, Máquina de Estados, Tipografía y Sistemas de Partículas

Para estructurar el flujo completo del juego, se implementó una Máquina de Estados Finitos en `src/game/GameState.h` (`kMenu`, `kPlaying`, `kPaused`, `kNameEntry`, `kGameOver`), centralizando las transiciones en `transitionFor()` dentro de `src/main.cpp`. El módulo `Background` (`src/graphics/Background.h/.cpp`) asocia cada estado con un fondo (`kOutside` en menú, `kRoom` enlazado a `dojo_inside.png` al jugar, `kInside` enlazado a `dojo_room.png` en pausa y `kNursery` en fin de partida), aplicando una transición suave (*crossfade*) de $0.8\text{ s}$ al superponer el nuevo escenario con opacidad creciente sobre el anterior. Para los textos, `TextRenderer` (`src/graphics/TextRenderer.h/.cpp`) usa FreeType para convertir los caracteres ASCII imprimibles (códigos 32 al 126) en un atlas monocromático `GL_RED` de $10 \times 10$ celdas ($64\text{ px}$ por carácter), utilizado por `GameUi` (`src/game/GameUi.h`) para dibujar marcadores, menús y textos con sombra (`drawCenteredWithShadow`) sobre paneles semitransparentes.

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig05_menu_principal.jpg}
\caption{Menú principal con instrucciones y tabla de mejores puntuaciones.}
\label{fig:menu}
\end{figure}

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig06_pausa.jpg}
\caption{Estado de pausa con opciones de reanudación, reinicio y regreso al menú.}
\label{fig:pausa}
\end{figure}

En `src/game/GameSession.cpp` se definieron las reglas de partida: el jugador empieza con `kStartingLives = 3` vidas, pierde una por cada fruta que cae sin ser cortada (`countMissedFruits()`), suma puntos al cortar frutas con un margen de tolerancia `kCutRadiusFactor = 1.15f`, y pierde de inmediato si corta una bomba. Para mejorar el impacto visual, se creó la clase `Particle` (`src/entities/Particle.h/.cpp`) con gravedad y fricción lineal: `emitJuice()` lanza `kJuiceParticles = 14` gotas con tonos derivados de la pulpa de cada fruta, mientras que `emitExplosion()` genera `kExplosionParticles = 24` partículas entre chispas naranjas y humo oscuro que siguen animándose incluso al pasar a la pantalla de fin de partida.

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig07_particulas_jugo.jpg}
\caption{Partículas de jugo emitidas al cortar una fruta.}
\label{fig:jugo}
\end{figure}

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig08_partida.jpg}
\caption{Partida en curso con marcador de puntos y vidas.}
\label{fig:partida}
\end{figure}

\begin{figure}[htbp]
\centering
\includegraphics[width=0.82\textwidth]{docs/figuras/fig09_derrota_bomba.jpg}
\caption{Fin de partida tras cortar una bomba.}
\label{fig:bomba}
\end{figure}

### Elementos Desarrollados con Asistencia de Inteligencia Artificial

Cumpliendo con la transparencia académica, se detallan los módulos y tareas específicas del proyecto cuya elaboración o debugging contó con asistencia de herramientas de inteligencia artificial: la generación procedural de los sonidos en formato WAV mediante el guion `tools/generate_sounds.py` (`src/graphics/assets/sounds/`) para evitar dependencias de licencias de terceros; la implementación de las primitivas paramétricas y triangulación de los modelos tridimensionales en `src/graphics/FruitMesh.h/.cpp` y `src/graphics/Mesh.h`; el cálculo geométrico de las siluetas bidimensionales de corte en `src/entities/FruitHalf.h/.cpp`; la estructuración de las tablas hash y liberación determinista de activos en `src/core/AssetManager.h/.cpp`; la configuración multiplataforma de `CMakeLists.txt` y Makefiles junto con la integración de las bibliotecas externas GLFW, GLAD, GLM, `miniaudio` y `stb_image`; así como el apoyo en tareas de diagnóstico y depuración de compilación y renderizado.

De igual manera, la asistencia de IA se empleó en la definición de la máquina de estados y sus transiciones (`src/game/GameState.h` y `transitionFor()` en `src/main.cpp`), en el generador de proyectiles (`src/entities/Spawner.cpp`) y en la integración del bloque de renderizado 3D de `Renderer` (`begin3D()`, `drawMesh()`, `end3D()`), incluyendo la matriz normal y la iluminación direccional. En todos los casos, el código generado fue revisado, compilado con advertencias estrictas y validado visualmente antes de integrarse.

---

## Conclusiones

La realización de este proyecto permitió integrar en una aplicación interactiva funcional de tiempo real los fundamentos de la programación avanzada en C++17, la arquitectura de software orientada a objetos y la graficación por computadora mediante OpenGL 3.3 *Core Profile*. Construir el motor desde cero bajo una arquitectura modular y estrictamente desacoplada demostró ser clave para gestionar el crecimiento incremental del código a lo largo de cinco hitos técnicos y una extensión de persistencia, permitiendo combinar simulación física determinista, geometría computacional, renderizado tridimensional, síntesis tipográfica y audio polifónico sin recurrir a motores comerciales.

Desde la perspectiva matemática y de cómputo de alto desempeño, la adopción del esquema de integración de Euler semi-implícito junto con el cálculo analítico de la velocidad inicial a partir del ápice objetivo ($v_y = \sqrt{2gh}$) garantizó trayectorias parabólicas estables y energéticamente consistentes. Asimismo, formular la detección de cortes mediante la proyección de segmentos sobre envolventes circulares evitando raíces cuadradas, y vectorizar dicha evaluación en bloques de ocho segmentos mediante registros AVX de 256 bits (`__m256`) con despacho dinámico en tiempo de ejecución, evidenció cómo el aprovechamiento explícito de las instrucciones SIMD del procesador acelera las pruebas geométricas manteniendo total portabilidad mediante respaldos escalares.

En el ámbito gráfico y de ingeniería de software, el diseño híbrido de dos pasadas permitió equilibrar la expresividad volumétrica de mallas 3D *low-poly* iluminadas con sombreado plano y prueba de profundidad frente a la agilidad visual de siluetas 2D cortadas, partículas dinámicas y cintas poligonales extruidas. De igual forma, el uso riguroso de punteros inteligentes bajo el paradigma RAII, el aislamiento de dependencias externas con el patrón PIMPL, el acceso en tiempo constante mediante tablas hash en `AssetManager` y la polifonía *round-robin* del subsistema acústico aseguraron una ejecución robusta, libre de fugas de memoria y tolerante a fallos de hardware.

Como trabajo futuro, se plantea extender el algoritmo de corte para seccionar directamente las mallas tridimensionales en tiempo real mediante planos de corte e intersección de triángulos con generación de tapas internas (*capping*), permitiendo que las mitades conserven su volumen 3D al descender. Adicionalmente, se propone incorporar mecánicas avanzadas de jugabilidad como frutas especiales con bonificaciones temporales (*power-ups*) y detección de combos múltiples, verificar exhaustivamente la compilación y el empaquetado nativo en entornos Windows y macOS, y explorar la adaptación del renderizador hacia OpenGL ES o Vulkan para su despliegue en dispositivos móviles con pantallas táctiles.

---

## Bibliografía

[1] D. Shiffman, *The Nature of Code: Simulating Natural Systems with Processing*. The Magic Book Project, 2012.

[2] T. Akenine-Möller, E. Haines, N. Hoffman, A. Pesce, M. Iwanicki y S. Hillaire, *Real-Time Rendering*, 4th ed. CRC Press, 2018.

[3] Khronos Group, "The OpenGL Graphics System: A Specification, Version 3.3 (Core Profile)," 2010. [En línea]. Disponible: [https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

[4] Khronos Group Community, "Slicing 3D Model," *OpenGL Discussion Forums*. [En línea]. Disponible: [https://community.khronos.org/t/slicing-3d-model/53609](https://community.khronos.org/t/slicing-3d-model/53609)

[5] Khronos Group Community, "3D Object Slicing Algorithm," *OpenGL Discussion Forums*. [En línea]. Disponible: [https://community.khronos.org/t/3d-object-slicing-algorithm/63035/2](https://community.khronos.org/t/3d-object-slicing-algorithm/63035/2)

[6] I. Filot, "OpenGL C++ Course — Lesson 01 & Lesson 04," *GitHub Repository*. [En línea]. Disponible: [https://github.com/ifilot/opengl-cpp-course](https://github.com/ifilot/opengl-cpp-course)

[7] H. C. Chua, "Computer Graphics Examples in OpenGL," *Nanyang Technological University (NTU)*. [En línea]. Disponible: [https://www3.ntu.edu.sg/home/ehchua/programming/opengl/CG_Examples.html](https://www3.ntu.edu.sg/home/ehchua/programming/opengl/CG_Examples.html)

[8] J. De Vries, "LearnOpenGL — In Practice: 2D Game: Audio" y "Text Rendering." [En línea]. Disponible: [https://learnopengl.com/In-Practice/2D-Game/Audio](https://learnopengl.com/In-Practice/2D-Game/Audio) y [https://learnopengl.com/In-Practice/Text-Rendering](https://learnopengl.com/In-Practice/Text-Rendering)

[9] OpenGL Architecture Review Board, "Advanced Rendering Notes: Line and Ribbon Extrusion (`node181.html`)." [En línea]. Disponible: [https://www.opengl.org/archives/resources/code/samples/advanced/advanced97/notes/node181.html](https://www.opengl.org/archives/resources/code/samples/advanced/advanced97/notes/node181.html)

[10] D. Turner y The FreeType Development Team, "FreeType 2 Official Documentation." [En línea]. Disponible: [https://freetype.org/](https://freetype.org/)

[11] Intel Corporation, "Intel Intrinsics Guide (AVX 256-bit Vector Extensions)." [En línea]. Disponible: [https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html](https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html)

[12] A. Fog, *Optimizing Software in C++: An Optimization Guide for Windows, Linux and Mac Platforms*. Technical University of Denmark, 2023. [En línea]. Disponible: [https://www.agner.org/optimize/optimizing_cpp.pdf](https://www.agner.org/optimize/optimizing_cpp.pdf)

[13] B. Stroustrup y H. Sutter, "C++ Core Guidelines: Resource Management (RAII) and Interfaces," *Standard C++ Foundation*. [En línea]. Disponible: [https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)

[14] S. Meyers, *Effective Modern C++: 42 Specific Ways to Improve Your Use of C++11 and C++14*. O'Reilly Media, 2014.

[15] D. Q. Nykamp, "Parametrized Surface Orientation and Normal Vectors," *Math Insight*. [En línea]. Disponible: [https://mathinsight.org/parametrized_surface_orient](https://mathinsight.org/parametrized_surface_orient)

[16] Universidad de Valladolid, "Geometría Diferencial de Superficies Paramétricas." [En línea]. Disponible: [http://wmatem.eis.uva.es/~matpag/PROBLEMAS/Resumen_teoria/Geometria_dif/superficies.htm](http://wmatem.eis.uva.es/~matpag/PROBLEMAS/Resumen_teoria/Geometria_dif/superficies.htm)

[17] GLFW Development Team, "GLFW 3 Official Documentation & Quick Start Guide." [En línea]. Disponible: [https://www.glfw.org/docs/latest/quick.html](https://www.glfw.org/docs/latest/quick.html)

[18] D. Reid, "miniaudio — A Single File Audio Playback and Capture Library Documentation." [En línea]. Disponible: [https://miniaud.io/docs/manual/index.html](https://miniaud.io/docs/manual/index.html)

[19] C. Roads, *The Computer Music Tutorial*. MIT Press, 1996.

[20] S. Barrett, "`stb_image.h` — Single-file Public Domain Image Loader for C/C++." [En línea]. Disponible: [https://github.com/nothings/stb](https://github.com/nothings/stb)

[21] Khronos Group, "OpenGL 4 Reference Pages." [En línea]. Disponible: [https://registry.khronos.org/OpenGL-Refpages/gl4/](https://registry.khronos.org/OpenGL-Refpages/gl4/)

[22] G-Truc Creation, "OpenGL Mathematics (GLM) — Documentation." [En línea]. Disponible: [https://github.com/g-truc/glm](https://github.com/g-truc/glm)

[23] Kitware, "CMake Documentation." [En línea]. Disponible: [https://cmake.org/documentation/](https://cmake.org/documentation/)

[24] M. Matsumoto y T. Nishimura, "Mersenne Twister: A 623-dimensionally equidistributed uniform pseudo-random number generator," *ACM Transactions on Modeling and Computer Simulation*, vol. 8, no. 1, pp. 3–30, 1998.

[25] R. L. Burden y J. D. Faires, *Numerical Analysis*, 10th ed. Cengage Learning, 2016.

[26] E. Gamma, R. Helm, R. Johnson y J. Vlissides, *Design Patterns: Elements of Reusable Object-Oriented Software*. Addison-Wesley, 1994.

[27] E. Hairer, C. Lubich y G. Wanner, *Geometric Numerical Integration: Structure-Preserving Algorithms for Ordinary Differential Equations*, 2nd ed. Springer, 2006.