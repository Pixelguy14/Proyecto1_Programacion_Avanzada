\noindent
\begin{minipage}[c]{0.23\textwidth}
  \centering
  \includegraphics[width=\linewidth]{/home/pixel/Documents/2026/Cinvestav_CS_2026_1/Unidad_1/Programacion_Avanzada/Proyecto1_Programacion_Avanzada/src/graphics/assets/cinves_logo.png}
\end{minipage}
\hfill
\begin{minipage}[c]{0.73\textwidth}
  {\Huge \textbf{Proyecto 2}}\\[0.3cm]
  \textbf{Centro de Investigación y de Estudios Avanzados del Instituto Politécnico Nacional}\\
  Unidad Zacatenco - Departamento de Computación\\[0.3cm]
  \textbf{Tópicos selectos: Cómputo de alto desempeño I}\\
  Dr. Cuauhtemoc Mancillas López\\[0.3cm]
  José Julián Sierra Álvarez\\
  \textit{Maestría en Ciencias en Computación}
\end{minipage}
\vspace{0.5cm}
\hrule
\vspace{0.5cm}

---

## Introduccion

(la introduccion se realizará una vez se tengan las demás partes del reporte del proyecto, este elemento debe describir todo lo que el usuario debe esperar se desarrollara mas adelante y cuales son nuestros objetivos: crear un juego con Opengl en C++.)

---

## Marco Teórico

(Parte del marco teorico es explicar el algebra lineal y vectorial utilizada en el proyecto, las magnitudes vectoriales y euclidianas, los vectores de posicion velocidad y aceleracion, y la herramienta Vector2D<T>)

(asimismo, desarrollar ecuaciones como la gravedad, metodo de euler semi exlpicito, y el calculo del apice de altura de la fruta, en metodología es donde se describe como se usan todos estos elementos, no donde apenas se describe que son...)

(Explicar en el marco teorico segun las fuentes, que es la vectorizacion SIMD y por que es reelevante en este proyecto.)

(aqui es donde se describen los conceptos que se introduciran más adelante como en metodologia o desarrollo, como la reflexion de phong, normales, etc.)

### Fundamentos Matemáticos y Cinemáticos en Sistemas Interactivos

El desarrollo de videojuegos y simulaciones físicas en tiempo real parte de la representación formal del espacio y el movimiento mediante el álgebra lineal. Siguiendo los principios establecidos por Daniel Shiffman en *The Nature of Code*, toda entidad dinámica dentro de un entorno virtual se modela a través de magnitudes vectoriales euclidianas —posición ($\vec{p}$), velocidad ($\vec{v}$) y aceleración ($\vec{a}$)— definidas sobre un sistema de coordenadas cartesiano. En la computación gráfica moderna, coexisten distintos espacios de referencia: mientras que los gestores de ventanas y periféricos de entrada suelen ubicar el origen $(0,0)$ en la esquina superior izquierda con el eje de las ordenadas apuntando hacia abajo, las proyecciones ortográficas estándar en APIs gráficas sitúan el origen en la esquina inferior izquierda con crecimiento vertical positivo. La transformación afín entre el espacio de pantalla y el espacio lógico del mundo constituye el primer paso indispensable para garantizar la coherencia espacial entre la interacción del usuario y la simulación física.

Una vez establecido el espacio de coordenadas, el desplazamiento de cuerpos sometidos a fuerzas constantes, como la gravedad terrestre, se resuelve mediante integración numérica discreta. Debido a que las computadoras ejecutan la simulación en intervalos finitos de tiempo ($\Delta t$), el método de Euler explícito tiende a introducir errores de acumulación energética que inestabilizan las trayectorias parabólicas. Para mitigar este fenómeno, se emplea el método de integración de Euler semi-implícito (o simpléctico), el cual actualiza primero el vector de velocidad a partir de la aceleración acumulada y posteriormente utiliza dicha velocidad recién calculada para actualizar la posición:

$$\vec{v}_{t+\Delta t} = \vec{v}_t + \vec{a} \cdot \Delta t$$

$$\vec{p}_{t+\Delta t} = \vec{p}_t + \vec{v}_{t+\Delta t} \cdot \Delta t$$

Este esquema preserva de manera superior la energía mecánica del sistema en simulaciones interactivas. Asimismo, para controlar con precisión la altura máxima o ápice ($h$) que alcanza un proyectil lanzado verticalmente bajo una aceleración gravitacional $g$, la cinemática clásica permite despejar analíticamente la velocidad inicial requerida mediante la relación $v_y = \sqrt{2gh}$, evitando el ajuste empírico de constantes arbitrarias.

### Pipeline Gráfico Programable e Iluminación Tridimensional

En el ámbito del renderizado en tiempo real, el estándar OpenGL 3.3 *Core Profile* abandona el antiguo cauce de funciones fijas en favor de una arquitectura programable ejecutada directamente en la Unidad de Procesamiento Gráfico (GPU). La geometría se transfiere desde la memoria principal hacia la memoria de video mediante Objetos de Búfer de Vértices (*VBO*), Objetos de Arreglos de Vértices (*VAO*) y Búferes de Elementos (*EBO*), los cuales alimentan etapas programables escritas en el lenguaje de sombreado GLSL. En el *Vertex Shader*, cada vértice sufre una cadena de transformaciones lineales representadas por las matrices de Modelo, Vista y Proyección ($MVP$), permitiendo posicionar, rotar y escalar mallas tridimensionales o proyectar primitivas bidimensionales sobre el plano de visualización.

Cuando se busca representar objetos tridimensionales con estética facetada (*low-poly*), se recurre al sombreado plano (*flat shading*) combinado con el modelo de reflexión de Phong simplificado. A diferencia del sombreado de Gouraud, donde las normales se interpolan suavemente entre vértices adyacentes, el sombreado plano asigna un único vector normal $\vec{N}$ perpendicular a toda la superficie de cada triángulo. Durante la etapa del *Fragment Shader*, la intensidad lumínica resultante se calcula combinando una componente ambiental constante con una componente difusa proporcional al producto punto entre la normal transformada por la matriz normal y el vector de dirección de la luz $\vec{L}$:

$$I = I_{\text{ambiental}} + I_{\text{difusa}} \cdot \max(\vec{N} \cdot \vec{L}, 0)$$

Para gestionar la visibilidad correcta entre múltiples cuerpos tridimensionales superpuestos en el espacio, el cauce gráfico habilita la prueba de profundidad (*Depth Testing* mediante el *Z-buffer*), descartando aquellos fragmentos que queden ocluidos por superficies más cercanas a la cámara. No obstante, en arquitecturas gráficas híbridas que combinan mallas 3D con elementos de interfaz o efectos 2D, es necesario alternar el estado del búfer de profundidad entre pasadas de renderizado para evitar conflictos de oclusión.

### Geometría Computacional, Trazos Continuos y Optimización SIMD

La interacción directa mediante dispositivos apuntadores sobre escenas gráficas exige resolver problemas de intersección geométrica y síntesis de trazos. Mientras que en entornos puramente tridimensionales la selección de objetos (*picking*) requiere proyectar un rayo desde la cámara hacia el espacio del mundo invirtiendo la matriz $MVP$, en juegos cuya jugabilidad ocurre sobre un plano de acción bidimensional el problema se reduce a evaluar la intersección entre la trayectoria discreta del cursor y las envolventes circulares de las entidades. Dado un segmento de recta definido por los puntos $\vec{A}$ y $\vec{B}$, y un círculo de centro $\vec{C}$ y radio $r$, el punto $\vec{P}$ más cercano al centro sobre el segmento se obtiene proyectando el vector $\vec{C} - \vec{A}$ sobre el vector director $\vec{B} - \vec{A}$ y acotando el parámetro escalar $t$ al intervalo cerrado $[0, 1]$:

$$t = \text{clamp}\left(\frac{(\vec{C} - \vec{A}) \cdot (\vec{B} - \vec{A})}{\Vert{}\vec{B} - \vec{A}\Vert{}^2}, 0, 1\right), \quad \vec{P} = \vec{A} + t(\vec{B} - \vec{A})$$

La colisión se verifica si la distancia euclidiana al cuadrado satisface $\Vert{}\vec{C} - \vec{P}\Vert{}^2 \le r^2$, formulación que elude el cálculo computacionalmente costoso de la raíz cuadrada. Además, dado que esta prueba se repite de manera independiente sobre decenas de segmentos por cada entidad activa, su estructura matemática es idónea para la vectorización mediante instrucciones SIMD (*Single Instruction, Multiple Data*), tales como las extensiones AVX de 256 bits, capaces de evaluar ocho intersecciones simultáneamente en un único ciclo de instrucciones vectoriales.

Por otro lado, respecto a la fragmentación visual de los objetos tras un corte (*slicing*), la literatura especializada en gráficos 3D advierte que seccionar mallas poligonales arbitrarias en tiempo real implica calcular planos de corte sobre cada triángulo, re-triangular las caras divididas y generar geometría nueva para sellar las caras internas (*capping*). Como alternativa eficiente, los sistemas híbridos sustituyen la malla 3D intacta por dos polígonos bidimensionales orientados según el ángulo del corte ($\theta = \text{atan2}(\Delta y, \Delta x)$) e impulsados en direcciones opuestas a lo largo del vector normal al tajo. De manera complementaria, para visualizar la estela del corte con grosor variable, se descartan las primitivas de línea nativas de OpenGL —cuyo ancho máximo depende del controlador— y se construye dinámicamente una cinta poligonal (*triangle strip*) extruyendo cada punto del historial a lo largo de su vector normal unitario $\vec{N} = (-T_y, T_x)$, modulando su ancho y transparencia alfa en función de su antigüedad temporal.

### Arquitectura de Software, Máquinas de Estados y Gestión de Audio

Para estructurar la lógica de control de una aplicación interactiva sin caer en acoplamientos rígidos, la ingeniería de software emplea el patrón de Máquina de Estados Finitos (FSM). Este modelo formaliza el ciclo de vida del sistema como un conjunto finito de estados discretos mutuamente excluyentes, donde cada estado encapsula su propio comportamiento de actualización y renderizado, y las transiciones ocurren de manera determinista ante eventos de entrada o condiciones internas del dominio. Asimismo, la gestión de activos multimedia como texturas y muestras sonoras se centraliza mediante tablas hash de acceso en tiempo constante promedio $O(1)$ combinadas con el idioma RAII (*Resource Acquisition Is Initialization*) de C++, garantizando la liberación determinista de la memoria tanto en CPU como en GPU. Finalmente, en el subsistema de audio, la reproducción de efectos sonoros superpuestos y de alta frecuencia requiere la asignación previa de un banco o *pool* de voces polifónicas ejecutadas bajo políticas *round-robin*, aplicando variaciones ligeras en la frecuencia de muestreo (*pitch*) para evitar la saturación acústica y enriquecer la retroalimentación sensorial.

---

## Metodología

(para la metodologia, despues de describir que son los calculos matematicos y fundamentos, se tiene que describir como se están aplicando en nuestro caso de uso particular, describir como se implemento el motor 2D y el motor 3D eventualmente, como funciona el trazado de rayos para seguir el mouse, por que opengl 3.3 core profile, shaders, gestion de memoria, y transformaciones de matrices)

(tambien se debe de describir en metodologia como se implemento el shader de iluminacion, el sombreado y el z-buffer para la profundidad, asi como describir la creacion de los mesh 3d, manejo de las orientaciones, y el por que ocupamos la cinta poligonal triangle strip, esto tambien se tiene que describir en el marco teorico para saber de que se esta hablando)

(aqui es donde tambien se debe describir la arquitectura y los subsistemas empleados, la maquina de estados finitos, la gestion de recursos por RAII (y explicar que es raii en marco teorico...) el asset manager y las llamadas de audio, metodo round robin, y las variaciones de tono)

(Aqui aun no se detalla tan profundamente cosas como "como se hizo" en C++ y OpenGL, seguimos partiendo de lo general, si se pueden describir elementos intrinsecos del lenguaje para describir por que se implemento como se hizo, pero eso tambien seria parte del desarrollo.)

El desarrollo del sistema se estructuró bajo una metodología iterativa e incremental organizada en seis etapas funcionales o *sprints*, partiendo de un núcleo gráfico mínimo hasta consolidar una aplicación multimedia interactiva en C++17 y OpenGL 3.3 *Core Profile*. El diseño arquitectónico se rigió desde su concepción por el principio de separación de responsabilidades y desacoplamiento estricto: los módulos encargados de la cinemática, la detección de colisiones y las reglas de negocio operan sobre tipos matemáticos propios sin depender de cabeceras gráficas ni de controladores de audio, delegando la presentación y la reproducción sonora a subsistemas especializados. Para garantizar la reproducibilidad multiplataforma en entornos Linux, macOS y Windows, se configuró un esquema de compilación fuera del árbol de fuentes (*out-of-source build*) gobernado por CMake 3.16, integrando como submódulos versionados las bibliotecas GLFW para la gestión de ventanas y eventos, GLAD2 para la resolución dinámica de funciones de OpenGL y GLM para las transformaciones matriciales del renderizador, complementadas con FreeType para la rasterización tipográfica y las cabeceras autónomas `stb_image` y `miniaudio`.

Durante las primeras fases metodológicas se estableció una arquitectura puramente bidimensional orientada a validar el ciclo de vida de las entidades mediante polimorfismo y gestión automática de memoria bajo el paradigma RAII (*Resource Acquisition Is Initialization*), empleando contenedores de punteros inteligentes únicos (`std::unique_ptr`) para erradicar fugas de recursos. Una vez estabilizada la integración numérica de Euler semi-implícita, la extrusión dinámica del trazo del ratón y el corte analítico segmento-círculo, la metodología evolucionó hacia un enfoque híbrido 2D/3D. En esta etapa de refinamiento se sustituyó la representación plana de los proyectiles por mallas tridimensionales generadas proceduralmente con sombreado plano (*flat shading*), mientras se conservaron en el plano bidimensional la física de trayectorias, el cálculo de intersecciones, las siluetas de las mitades cortadas y la interfaz de usuario. Asimismo, para maximizar la eficiencia computacional en el procesamiento de colisiones y la gestión de activos, se incorporó vectorización explícita mediante instrucciones SIMD AVX con despacho dinámico en tiempo de ejecución, junto con tablas hash de acceso constante para texturas y bancos polifónicos de audio. Cada incremento del proyecto fue sometido a verificación mediante compilación estricta sin advertencias (`-Wall -Wextra -Wpedantic`), pruebas unitarias de equivalencia numérica entre rutas escalares y vectoriales, y validación visual mediante renderizado fuera de pantalla (*offscreen*) con *Framebuffers* dedicados.

---

## Desarrollo

(en el desarrollo es donde se describen como se fueron desarrollando los avances de los sprints, refiriendonos a nuestra metodologia de desarrollo incremental, acompañado de imagenes que representen el estado del proyecto, dado que ya describimos todos los elementos en marco teorico y metodologia, aqui solo se dice como se implemento, asi como la carga de texturas, punteros inteligentes, y cosas más detalladas del lenguaje C y opengl, ya menos generales sobre tecnicas y más refiriendonos a la implementación que realizamos.
no nombrar los capitulos por el numero de sprint, si no, por los logros u objetivos, ejemplo:
sprint 0: entorno, cmake, y ventana inicial = Bases del proyecto y compilador inicial
sprint 1: fisica de proyectiles y rotacion = Implementacion de el motor de fisicas 2D
sprint 2: captura del raton y estela de la espada = Interaccion i/o 
sprint 3: interseccion y division en mitades = Desarrollo del "visual flare"
sprint 4: UI, FreeType, particulas y bombas = Gamificar el entorno
sprint 5: Asset manager, audio y frutas 3D = Pulido final del entorno)

## Añadir la manera en la que se planificaron los sprints?

(las imagenes en build/ representan distintos estados del proceso de creacion del juego, desde el sprint 1 hasta la geometria 3d y las pantallas de final de partida...)
sprint1.png (circulos en 2d de diferentes colores que representan las frutas, con tallo para visualizar la rotacion)
sprint2_game.png (captura similar al sprint 1)
sprint2.png (trazado de la estela del mouse en una pantalla en negro)
sprint3.png (trazado de la estela del mouse al partir a una figura 2d, generando dos mitades simetricas, coloreadas correctamente)
sprint4_bomb_gameover.png (pantalla al tocar una bomba)
sprint4_fade.png (transision de 2 fondos, no usar para el reporte)
sprint4_gameover.png (similar a la pantalla al tocar una bomba, pero generada al perder 3 frutas)
sprint4_juice.png (diseño de el jugo que sale al partir una fruta y de las bombas en 2d)
sprint4_menu.png (imagen del menu principal cuando se agregaron los assets de fondo)
sprint4_paused.png (igual, pero para el menu de pausa)
sprint4_playing.png (igual, pero a mitad de partida)
sprint5_fruits_3d.png (captura de todas las frutas en 3d colocadas simetricamente en pantalla)
sprint5_halves_2d.png (captura de como se renderizan en 2d las mitades de las frutas, igual colocadas simetricamente)
sprint5_scene_3d.png (la misma captura de las frutas en 3d pero con el fondo para medir visibilidad)
final_gameover_scores.png (pantalla de gameover con los high scores)
final_menu_scores.png (pantalla de menu principal con los high scores)
final_name_entry.png (pantalla donde el usuario ingresa su nombre para el registro de high score)

(algunas imagenes podrian ir tambien en metodologia, como las capturas de todas las frutas, por ejemplo...)

(como se guardan en el txt de highscores las puntuaciones más altas, como se recuperan en otra sesion, etc.)
(descripciones de la eleccion de aumento de dificultad, control y manejo de estados dentro de la dificultad...)

### Arquitectura de Control, Ciclo Principal y Máquina de Estados

La ejecución global de la aplicación se orquesta desde `src/main.cpp`, donde la función `main()` inicializa de manera secuencial el contexto de ventana en `Window` con resolución lógica de $1920 \times 1080$ píxeles, el motor gráfico `Renderer`, el gestor de periféricos `Input`, el subsistema sonoro `AudioEngine`, el contenedor centralizado `AssetManager` y la tabla persistente `HighScoreTable`, respetando un orden inverso de destrucción que asegura la liberación limpia de los recursos antes del cierre del proceso. Dentro de `runGameLoop()`, el paso de tiempo discreto ($\Delta t$) obtenido de `Window::updateDeltaTime()` se acota mediante la constante `kMaxFrameTime = 0.05f` ($50\text{ ms}$) para preservar la estabilidad de la integración física frente a bloqueos momentáneos del sistema operativo o arrastres de ventana. El flujo operativo del juego se gobierna mediante una Máquina de Estados Finitos (FSM) formalizada en la enumeración `GameState` (`kMenu`, `kPlaying`, `kPaused`, `kNameEntry`, `kGameOver`), cuyas transiciones deterministas se resuelven en la función pura `transitionFor()` evaluando los flancos de subida del teclado registrados en cada fotograma.

Esta separación de estados permite aislar el comportamiento de cada pantalla: únicamente durante `kPlaying` se invoca `GameSession::update(dt)` para avanzar la simulación, mientras que en `kPaused` la escena queda congelada bajo una capa semitransparente y en `kNameEntry` y `kGameOver` se mantiene activa exclusivamente la actualización visual de partículas residuales mediante `GameSession::updateEffects(dt)`. Cada cambio de estado notifica al módulo `Background` a través de `backgroundFor()`, ejecutando una interpolación lineal de opacidad (*crossfade*) de $0.8\text{ s}$ entre los cuatro escenarios del dojo sin alterar los parámetros de jugabilidad. Cuando el jugador agota sus vidas y su puntuación cumple el criterio de entrada evaluado por `HighScoreTable::qualifies()`, la máquina transita hacia `kNameEntry`, donde `runGameLoop()` captura y filtra caracteres alfanuméricos en mayúsculas hasta el límite `kMaxNameLength` antes de normalizar el registro con `HighScoreTable::sanitizeName()` y persistirlo en texto plano dentro del directorio de datos del usuario mediante `HighScoreTable::save()`.

### Cinemática de Lanzamiento, Física 2D y Curva de Dificultad

La simulación espacial de los objetos se sustenta en la plantilla genérica `Vector2D<T>` y el integrador numérico `Physics2D`, que aplica el esquema de Euler semi-implícito con una aceleración gravitacional constante de $(0, -980)\text{ px/s}^2$. La generación dinámica de proyectiles se implementa en `src/entities/Spawner.cpp`, donde el método `Spawner::trySpawn(float dt)` gestiona un temporizador alimentado por un generador Mersenne Twister (`std::mt19937`) sembrado con el reloj monotónico `std::chrono::steady_clock`. Al cumplirse el intervalo de espera, `Spawner::spawnFruit()` instancia una entidad `Fruit` justo por debajo del borde inferior de la pantalla ($y = -r$) y dentro de una franja horizontal acotada entre el $20\%$ y el $80\%$ del ancho de visualización. Para que cada fruta alcance una altura máxima controlada sin recurrir a velocidades empíricas, el sistema sortea un ápice objetivo entre el $45\%$ y el $80\%$ de la altura de pantalla y calcula la velocidad inicial vertical mediante conservación de la energía mecánica en la función auxiliar `launchSpeedForApex(float apex)`, aplicando la relación $v_y = \sqrt{2gh}$ con `std::sqrt(2.0f * gravity * apex)`.

Con el propósito de mantener el reto jugable a medida que avanza la partida, `Spawner::difficulty()` calcula un factor de progresión normalizado en el intervalo $[0, 1]$ a lo largo de `kDifficultyRampSpawns = 30` lanzamientos. Conforme este índice aumenta, el intervalo entre lanzamientos se estrecha linealmente desde $[0.55, 1.15]\text{ s}$ hasta $[0.32, 0.80]\text{ s}$, la velocidad horizontal máxima se incrementa del $10\%$ al $14\%$ del ancho de pantalla y, una vez superados los `kBombGraceSpawns = 4` lanzamientos iniciales de gracia, la probabilidad de generar una bomba evaluada en `Spawner::shouldSpawnBomb()` escala del $16\%$ al $28\%$, dotando a las bombas de un radio ligeramente mayor mediante `kBombRadiusBonus = 1.08f` para facilitar su identificación visual.

### Detección Vectorizada de Colisiones y Dinámica de Corte

El rastreo del cursor se encapsula en `Blade`, que mantiene una cola doble (`std::deque`) de hasta 24 puntos con caducidad temporal de $0.18\text{ s}$ y reconstruye en cada fotograma un arreglo contiguo de segmentos ordenados cronológicamente del más reciente al más antiguo. La evaluación geométrica del impacto entre esta polilínea y las frutas activas se resuelve en `src/math/Collision.cpp`. La función base `Collision::segmentIntersectsCircle()` proyecta el centro del círculo sobre la recta definida por los extremos del segmento mediante el producto punto `toCenter.dot(segment) / lengthSquared`, acota el parámetro escalar $t$ al intervalo $[0, 1]$ con `std::clamp` —protegiendo el cálculo frente a segmentos degenerados de longitud nula— y verifica la intersección comparando las distancias al cuadrado `(center - closest).lengthSquared() <= radius * radius` para evitar el cómputo de raíces cuadradas.

Para acelerar esta prueba cuando la estela contiene múltiples segmentos, `Collision::firstSegmentHit()` implementa procesamiento paralelo a nivel de datos mediante instrucciones SIMD AVX de 256 bits. Cuando la compilación habilita `FRUITNINJA_ENABLE_AVX` y la función `avxAvailable()` confirma el soporte del procesador en tiempo de ejecución mediante `__builtin_cpu_supports("avx")`, el algoritmo despacha bloques de ocho segmentos hacia `hitMask8()`, compilada con el atributo `__attribute__((target("avx")))`. En dicha rutina, las coordenadas de ocho segmentos se empaquetan en registros vectoriales `__m256` mediante `_mm256_setr_ps` para ejecutar simultáneamente las diferencias vectoriales, productos punto, enmascaramiento de divisiones por cero con `_mm256_blendv_ps`, acotamiento de $t$ con `_mm256_max_ps` y `_mm256_min_ps`, y comparación de radios cuadrados con `_mm256_cmp_ps`. La máscara resultante de 8 bits se extrae con `_mm256_movemask_ps` para localizar el bit menos significativo activo, garantizando que se seleccione exactamente el primer segmento que impactó la fruta, mientras que los segmentos residuales o los procesadores sin AVX se resuelven de forma transparente mediante el bucle escalar.

La integración de estas mecánicas en el flujo de partida ocurre dentro de `src/game/GameSession.cpp`. En cada iteración de `GameSession::update(float dt)`, tras actualizar el desplazamiento de todas las entidades almacenadas en `m_objects` y avanzar la simulación de partículas, `GameSession::sliceFruits()` consulta `m_blade.cutAt()` aplicando un factor de indulgencia `kCutRadiusFactor = 1.15f` sobre el radio físico de cada entidad activa. El estado lógico de cada `Fruit` se gestiona mediante banderas a nivel de bits (`FruitFlag::kActive`, `kSliced`, `kBomb`). Si el tajo intercepta una entidad con la bandera `kBomb`, el sistema la marca como cortada, reduce las vidas `m_lives` a cero para desencadenar la derrota inmediata y llama a `emitExplosion()`, instanciando `kExplosionParticles = 24` partículas con arrastre elevado (`kExplosionDrag = 1.6f`) que alternan chispas naranjas y humo oscuro. Si el impacto ocurre sobre una fruta regular, `fruit->slice(cut.direction)` genera dos objetos `FruitHalf` con velocidades iniciales divergentes a lo largo de la normal al corte y velocidades angulares opuestas, mientras `emitJuice()` dispersa `kJuiceParticles = 14` gotas en ángulos aleatorios sobre $[0, 2\pi)$ con variaciones cromáticas derivadas del color de la pulpa. Finalmente, `countMissedFruits()` penaliza con una vida cada fruta no bomba que cae por debajo de la pantalla sin haber sido cortada y `removeDeadObjects()` depura los punteros inactivos mediante el patrón *erase-remove*.

### Renderizado Híbrido 2D/3D, Síntesis Procedural y Gestión Multimedia

La canalización gráfica se centraliza en `src/graphics/Renderer.cpp`, donde `Renderer::init()` compila cuatro programas de sombreado GLSL en perfil 3.3 Core: un shader de primitivas sólidas, un shader de texturas con opacidad modulable, un shader para la estela con interpolación de transparencia por vértice y un shader de mallas tridimensionales iluminadas. Para unificar el espacio geométrico, `Renderer::uploadProjection()` carga una matriz de proyección ortográfica `glm::ortho` sobre el plano de $1920 \times 1080$ píxeles con un rango de profundidad de $[-1000, 1000]$ en el eje $Z$. Durante la visualización de cada fotograma en `GameSession::render()`, el motor ejecuta primero una pasada tridimensional activando `GL_DEPTH_TEST` en `Renderer::begin3D()` para renderizar las entidades que retornan verdadero en `uses3D()`, calculando la matriz normal mediante `glm::transpose(glm::inverse(model))` en `Renderer::drawMesh()` y aplicando iluminación ambiental más difusa direccional en el fragment shader. Acto seguido, `Renderer::end3D()` desactiva el búfer de profundidad y habilita el mezclado alfa (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) para dibujar en una segunda pasada bidimensional las mitades cortadas, las partículas, la cinta del cursor y la interfaz.

La geometría tridimensional de las cinco frutas y la bomba se sintetiza proceduralmente al inicio en `src/graphics/FruitMesh.cpp` y se aloja en memoria de video estática (`GL_STATIC_DRAW`) mediante `Renderer::uploadMeshData()`. La función `addTriangle()` asegura la coherencia de orientación de cada cara calculando el producto cruz de sus aristas y verificando su alineación respecto a un vector guía exterior (`outwardHint`), permutando vértices cuando es necesario para que las normales planas apunten siempre hacia fuera. Sobre esta base, `makeSphere()` discretiza esferas y elipsoides aplicando hundimiento polar (`dimple`) para moldear la manzana y bandas longitudinales para el melón; `addCylinder()` y `addCone()` construyen tallos, puntas cónicas del limón y la mecha de la bomba mediante bases ortonormales locales; y `makeBanana()` extruye una sección poligonal octagonal a lo largo de una curva parabólica modulada sinusoidalmente. Por el contrario, los elementos dinámicos se actualizan por fotograma sobre búferes `GL_DYNAMIC_DRAW`: `Renderer::drawPolygon()` triangula las siluetas 2D de las mitades alrededor de su centroide mediante `GL_TRIANGLE_FAN`, mientras `buildTrailVertices()` convierte el historial del cursor en una cinta continua (`GL_TRIANGLE_STRIP`) extruyendo cada nodo a lo largo de su normal unitaria $\vec{N} = (-T_y, T_x)$ con grosor y transparencia decrecientes.

Por último, la administración de activos y la retroalimentación audiovisual se articulan mediante `AssetManager` (`src/core/AssetManager.cpp`) y `GameUi` (`src/game/GameUi.h`). `AssetManager` emplea dos tablas hash (`std::unordered_map`) para indexar en tiempo constante las texturas cargadas con `stb_image` y *mipmaps* desde `Renderer::loadTexture()`, así como los efectos sonoros encapsulados bajo el patrón PIMPL en `Sound` sobre la biblioteca `miniaudio` con bancos de cuatro voces polifónicas en *round-robin* y variación aleatoria de tono entre $0.90$ y $1.15$ al cortar frutas. En la capa superior de presentación, `GameUi` dibuja paneles semitransparentes con `Renderer::drawRect()` y superpone cadenas tipográficas rasterizadas con FreeType mediante `TextRenderer` y sombras desplazadas (`drawCenteredWithShadow`), presentando el marcador en tiempo real, los menús de control y la tabla de clasificación histórica sin acoplar la lógica de presentación con las reglas de simulación.

## Geometría y Optimización con AVX

La mecánica fundamental del juego exige verificar si la estela trazada por el jugador intercepta alguna de las frutas activas. Si representamos la trayectoria del cursor como una cadena de segmentos de recta y cada fruta como un círculo de centro $\vec{C}$ y radio $r$, debemos resolver el problema del punto más cercano sobre un segmento.Dado un segmento definido por los puntos $\vec{A}$ y $\vec{B}$, proyectamos el vector $\vec{C} - \vec{A}$ sobre el vector director del segmento $\vec{B} - \vec{A}$. Acotamos el parámetro escalar $t$ al intervalo cerrado $[0, 1]$ para no evaluar puntos fuera de los extremos del segmento:$$t = \text{clamp}\left(\frac{(\vec{C} - \vec{A}) \cdot (\vec{B} - \vec{A})}{\|\vec{B} - \vec{A}\|^2}, 0, 1\right), \quad \vec{P} = \vec{A} + t(\vec{B} - \vec{A})$$La colisión ocurre si la distancia entre el centro $\vec{C}$ y el punto más cercano $\vec{P}$ es menor o igual al radio. Para evitar la costosa operación de la raíz cuadrada en CPU, evaluamos la condición en su forma cuadrática:$$\|\vec{C} - \vec{P}\|^2 \le r^2$$Ahora bien, cuando la estela contiene decenas de puntos y hay múltiples frutas en pantalla, realizar este cálculo de forma secuencial en la CPU puede convertirse en un cuello de botella. Aquí es donde entra la vectorización mediante SIMD (Single Instruction, Multiple Data) utilizando las extensiones AVX de 256 bits.Un registro AVX (__m256) puede almacenar ocho números de flotante de precisión simple simultáneamente. Mediante la función vectorizada hitMask8(), empaquetamos las coordenadas de ocho segmentos consecutivos en registros vectoriales. En un solo ciclo de instrucción de la CPU, ejecutamos en paralelo las restas de vectores, los productos punto, el enmascaramiento de divisiones por cero (_mm256_blendv_ps), las restricciones de límite de $t$ (_mm256_max_ps/_mm256_min_ps) y la comparación de distancias cuadradas (_mm256_cmp_ps).Finalmente, la función _mm256_movemask_ps convierte la máscara vectorial de resultados en un entero de 8 bits. Inspeccionando el bit activo menos significativo, identificamos de inmediato el primer segmento cronológico que impactó la fruta. Para garantizar la portabilidad en procesadores antiguos o arquitecturas no x86, el motor evalúa en tiempo de ejecución la disponibilidad de AVX mediante __builtin_cpu_supports("avx"), alternando automáticamente entre la ruta vectorizada y un bucle escalar tradicional de respaldo.
(mejor descripcion/mas detallada sobre que modulos usan AVX y en como se beneficia el programa?)

## Persistencia? (mejorar titulo?)

La gestión de recursos (texturas, tipografías y efectos de audio) se rige bajo el principio RAII (Resource Acquisition Is Initialization) de C++, centralizada en la clase AssetManager. Mediante tablas hash (std::unordered_map), los activos se indexan por identificadores de texto logrando tiempos de búsqueda constantes promedios $O(1)$ y evitando cargas duplicadas en VRAM o RAM.En el subsistema de sonido (desarrollado sobre la biblioteca header-only miniaudio), la rápida ejecución de cortes consecutivos generaría saturación acústica o corte abrupto si se usara una sola voz. Para solucionar esto, implementamos un banco polifónico (pool) de voces en política round-robin. Cada vez que se corta una fruta, el motor toma la siguiente voz disponible del pool y le aplica una leve variación aleatoria de tono (pitch entre $0.90$ y $1.15$). Esto crea retroalimentación auditiva natural y rica sin repetir el mismo patrón sonoro.

Finalmente, cuando la partida concluye, el sistema consulta `HighScoreTable::qualifies()`. Si la puntuación ingresa al Top 10, la FSM transita a `kNameEntry`, donde se capturan eventos de teclado, se filtran caracteres mediante `sanitizeName()` y se persiste el récord de forma indeterminada en un archivo de texto plano en el directorio de datos del usuario (`$XDG_DATA_HOME` o `%APPDATA%`).
(Reintegrar en otros elementos que ya existen en el documento? agregar seccion tipo "embelishments"?)


### Elementos hechos con inteligencia artificial para la culminación de este proyecto
graphics/sounds/
tools/generate_sounds.py para la generación de sonidos sin tener que recurrir a licencias
graphics/FruitMesh.h para los modelos 3D de las frutas
graphics/Mesh.cpp igual para modelos 3d
graphics/FruitMesh.cpp
entities/FruitHalf.h para el calculo de la forma de partir la fruta
entities/FruitHalf.cpp
core/AssetManager.h para poder agilizar el uso de texturas y colores
core/AssetManager.cpp
CMakeLists.txt
Makefiles para la compilación con Make
implementacion de bibliotecas externas GLFW, GLAD, GLM, MiniAudio, y STB.
El debugging

---

## Conclusiones

(Aqui detallar lo que se logro, justificar por que empleamos lo que hicimos para tener los resultados, como se integro todo para lograr replicar el juego, etc.)

En este trabajo, se logró generar un juego hecho con OpenGL en C++, con instrucciones AVX y un control de memoria para manejar el consumo de recursos del dispositivo eficientemente... además se pusieron a prueva tecnicas y aprendizajes que se obtuvieron a lo largo de la materia de Programación Avanzada... 

Integración Euler Semi-implícita: Actualizar la velocidad antes que la posición conserva la energía mecánica del sistema y estabiliza las trayectorias parabólicas en intervalos discretos $\Delta t$.Cinemática del Ápice: La velocidad inicial vertical exacta para alcanzar una altura objetivo $h$ se calcula analíticamente mediante $v_y = \sqrt{2gh}$.Renderizado Híbrido 2D/3D: La GPU combina mallas 3D low-poly iluminadas con Flat Shading (con GL_DEPTH_TEST) y elementos 2D/UI transparentes mediante GL_TRIANGLE_STRIP y mezclado alfa.Detección Geométrica Evitando Raíces: Proyectar el centro del círculo sobre el segmento acotando $t \in [0,1]$ y comparar distancias al cuadrado ($\|\vec{C}-\vec{P}\|^2 \le r^2$) ahorra cómputo pesado.Optimización SIMD AVX: Procesar 8 segmentos en paralelo con registros __m256 y despacho dinámico en tiempo de ejecución acelera drásticamente las colisiones masivas.Arquitectura Decoplada y Audio: El patrón FSM aísla las pantallas del juego, AssetManager aplica RAII con std::unordered_map $O(1)$, y el audio polifónico round-robin con modulación de pitch evita la fatiga auditiva. (mejorar redaccion)

Trabajo futuro: implementar correctamente al cortar los elementos 3D se creen dos mitades 3D correspondientes al corte realizado por el trazado de rayos del mouse, con reconocimiento para el interior y exterior y poder mantener las frutas congruentes, añadir "power-ups" u otros elementos para gamificar aún más la experiencia, verificar correctamente la compatibilidad con los sistemas operativos Windows y Mac, y si es posible, realizar un porteo a telefonos moviles.

---

## Bibliografía:

https://medium.com/@msayef/opengl-mouse-click-detection-on-3d-objects-715d489c784c
https://simplifycpp.org/articles/a0562/opengl-in-cpp-the-guide-for-3d-graphics-programming/
https://community.khronos.org/t/slicing-3d-model/53609
https://github.com/ifilot/opengl-cpp-course/tree/master/lesson01
https://community.khronos.org/t/3d-object-slicing-algorithm/63035/2
https://github.com/ifilot/opengl-cpp-course/blob/master/lesson04/README.md
https://www3.ntu.edu.sg/home/ehchua/programming/opengl/CG_Examples.html
https://learnopengl.com/In-Practice/2D-Game/Audio
https://www.opengl.org/archives/resources/code/samples/advanced/advanced97/notes/node181.html
https://freetype.org/
Libro *The Nature of Code* – Daniel Shiffman
Cap. 1 y Cap. 2.6 principalmente

https://es.wikipedia.org/wiki/Vectorizaci%C3%B3n_autom%C3%A1tica
https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html

https://www.luisllamas.es/cpp-que-es-raii/
https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines

https://mathinsight.org/parametrized_surface_orient
http://wmatem.eis.uva.es/~matpag/PROBLEMAS/Resumen_teoria/Geometria_dif/superficies.htm

https://www.glfw.org/docs/latest/quick.html
https://www.futuremusic-es.com/round-robin-enriquece-tu-sampling/

https://miniaud.io/docs/manual/index.html
https://github.com/SonarSystems/Modern-OpenGL-Tutorials/blob/master/[GETTING%20STARTED]/[3]%20Textures/SOIL2/stb_image.h

---
