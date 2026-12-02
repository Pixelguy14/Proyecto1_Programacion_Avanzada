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

## Resumen

En este documento correspondiente al proyecto final de programación avanzada se presenta el diseño, la implementación y la evaluación de un videojuego arcade interactivo en tiempo real inspirado en *Fruit Ninja*, desarrollado íntegramente en C++17 sobre OpenGL 3.3 *Core Profile*. El sistema funciona bajo un motor bidimencional con integración de físicas de Euler semi-implícita, un pipeline gráfico híbrido de dos pasadas, primero la 3D que emplea mesh tridimensionales y despues la 2D, y un detector de colisiones segmento-círculo vectorizado con instrucciones SIMD AVX de 256 bits y dynamic dispatching. La arquitectura se trabaja en modulos como física, renderizado, entrada, audio y persistencia mediante abstraccion con interfaces polimórficas, manejo de memoria RAII y patrones de diseño, y se organiza como una máquina de estados finitos. En el documento se detalla la fundamentación teórica, la metodología incremental del proyecto, la implementación de cada subsistema, ilustrada con capturas del juego en ejecución y los resultados obtenidos, incluida la persistencia multiplataforma de las diez mejores puntuaciones.

**Palabras clave:** videojuego en tiempo real; OpenGL; C++17; SIMD/AVX; geometría computacional; arquitectura de software; persistencia.

\newpage
\renewcommand{\contentsname}{Índice}
\renewcommand{\figurename}{Figura}
\renewcommand{\tablename}{Tabla}
\setcounter{tocdepth}{2}
\tableofcontents
\newpage

## Introducción

El desarrollo de aplicaciones gráficas interactivas en tiempo real constituye uno de los problemas más completos dentro de la ingeniería de software y el cómputo de alto desempeño, ya que exige orquestar de manera simultánea simulación física determinista, geometría computacional, renderizado acelerado por hardware, síntesis de audio polifónicoy gestión estricta de memoria dentro de presupuestos temporales de pocos milisegundos por fotograma. A diferencia del empleo de motores comerciales prefabricados que ocultan la interacción con el hardware subyacente, construir una arquitectura propia desde cero en C++17 sobre la interfaz programable OpenGL 3.3 *Core Profile* permite ejercer control directo sobre el pipeline gráfico de la Unidad de Procesamiento Gráfico (GPU), el almacenamiento de los datos de forma consecutiva en la memoria (disposición contigua de los datos) en memoria principal y el aprovechamiento de extensiones vectoriales del procesador central (CPU).

El objetivo principal de este proyecto consiste en diseñar, implementar y validar un videojuego arcade interactivo en tiempo real inspirado en *Fruit Ninja*, desarrollado íntegramente en C++17 y OpenGL 3.3 *Core Profile*. Como objetivos específicos, el trabajo busca emular un motor de cinemática bidimensional basado en integración numérica simpléctica para resolver ecuaciones de movimiento, construir un pipeline gráfico híbrido capaz de combinar mallas tridimensionales facetadas generadas proceduralmente con formas geometricas basicas, acelerar la detección analítica de colisiones mediante instrucciones vectoriales SIMD AVX de 256 bits con dynamic dispatching en tiempo de ejecución, y estructurar el código bajo principios de desacoplamiento arquitectónico, polimorfismo y gestión determinista de recursos.

A lo largo de este documento se expone de manera progresiva la fundamentación teórica, el diseño metodológico y la ingeniería de implementación del sistema. En el documento se describirá el desarrollo los principios del álgebra lineal y euclidiana, los métodos de integración numérica discreta, el pipeline de OpenGL, la iluminación tridimensional, la geometría computacional de intersección y extrusión, el paralelismo a nivel de datos con AVX y los patrones de diseño en C++ moderno. Posteriormente, la descripcion de cómo estos conceptos teóricos se articulan en una arquitectura desacoplada multiplataforma y un esquema de renderizado híbrido de dos pasadas. Y como se desarrollará la construcción incremental de cada subsistema a través de los avances del proyecto.

---

## Marco Teórico

### Álgebra Lineal, Sistemas de Coordenadas y Cinemática Discreta

El modelado formal del movimiento en simulaciones físicas interactivas descansa sobre la abstracción del espacio euclidiano mediante vectores definidos sobre un sistema de coordenadas cartesiano. Siguiendo los fundamentos establecidos por Daniel Shiffman en *The Nature of Code*, toda entidad dinámica dentro de un entorno virtual se describe a través de tres magnitudes vectoriales interdependientes: el vector de posición ($\vec{p}$), el vector de velocidad ($\vec{v}$) y el vector de aceleración ($\vec{a}$) [1]. Sobre un espacio vectorial bidimensional $\mathbb{R}^2$, las operaciones fundamentales comprenden la adición y sustracción componente a componente, el escalamiento por magnitudes reales, el producto punto ($\vec{u} \cdot \vec{v} = u_x v_x + u_y v_y$) para proyectar direcciones, la norma euclidiana ($\Vert{}\vec{v}\Vert{} = \sqrt{v_x^2 + v_y^2}$) para medir distancias o magnitudes de rapidez, y la obtención de vectores ortogonales mediante rotación de noventa grados ($\vec{v}_\perp = (-v_y, v_x)$) [1]. En la ingeniería de software en C++, encapsular estas propiedades algebraicas dentro de una plantilla parametrizada como `Vector2D<T>` permite abstraer los cálculos físicos del tipo numérico subyacente y desacoplar la lógica matemática respecto a las estructuras propias de las bibliotecas gráficas [13].

Un problema fundamental en la arquitectura de aplicaciones gráficas es la conciliación entre los distintos sistemas de referencia espacial que coexisten en tiempo de ejecución. Los gestores de ventanas y controladores de periféricos apuntadores, tales como GLFW, adoptan una convención orientada a pantalla donde el origen $(0,0)$ reside en la esquina superior izquierda y el eje de las ordenadas ($Y$) crece hacia abajo [17]. Por el contrario, las proyecciones ortográficas estándar en OpenGL sitúan el origen $(0,0)$ en la esquina inferior izquierda con crecimiento vertical positivo hacia arriba [1], [6]. Para garantizar una coherencia espacial exacta entre la interacción del usuario y la simulación física, resulta indispensable aplicar una transformación afín en la capa de entrada que invierta la coordenada vertical y mapee las coordenadas físicas de la ventana hacia un espacio lógico unificado [1], [17].

Mientras que las bibliotecas de ventanas como GLFW sitúan el origen de coordenadas en la esquina superior izquierda con el eje Y creciendo hacia abajo, OpenGL utiliza por convención un origen en la esquina inferior izquierda con el eje Y creciendo hacia arriba. Para mantener la coherencia entre la entrada del usuario y la simulación física, el subsistema de entrada aplica una transformación afín que invierte el eje vertical, unificando ambos espacios.

Una vez establecido el espacio de referencia, la evolución temporal de los cuerpos sometidos a fuerzas constantes, como la aceleración gravitacional $\vec{g} = (0, -g)$, se resuelve mediante integración numérica en pasos discretos de tiempo ($\Delta t$) [1]. El método de Euler explícito evalúa la posición futura empleando estrictamente la velocidad al inicio del intervalo ($\vec{p}_{t+\Delta t} = \vec{p}_t + \vec{v}_t \cdot \Delta t$, seguido de $\vec{v}_{t+\Delta t} = \vec{v}_t + \vec{a} \cdot \Delta t$) [1]. Desde una perspectiva geométrica, este esquema avanza a lo largo de la tangente inicial de la curva, lo que en trayectorias parabólicas introduce una ganancia sistemática de energía mecánica que distorsiona las alturas máximas y provoca divergencia numérica [1]. Para erradicar esta inestabilidad sin incurrir en el coste computacional de integradores multipaso de mayor orden como Runge-Kutta de cuarto orden, se emplea el método de Euler semi-implícito (o simpléctico), el cual invierte el orden de actualización calculando primero la nueva velocidad a partir de la aceleración instantánea y utilizando inmediatamente dicha velocidad actualizada para determinar la nueva posición [27]:

$$\vec{v}_{t+\Delta t} = \vec{v}_t + \vec{a} \cdot \Delta t$$

$$\vec{p}_{t+\Delta t} = \vec{p}_t + \vec{v}_{t+\Delta t} \cdot \Delta t$$

Al incorporar la velocidad del instante $t+\Delta t$ en el desplazamiento, esta formulación preserva la estructura simpléctica del espacio de fases y conserva acotada la energía mecánica del sistema a lo largo de toda la simulación [27]. Asimismo, cuando se requiere que un proyectil lanzado verticalmente bajo gravedad $g$ alcance una altura máxima o ápice objetivo ($h$) predeterminado, la cinemática clásica permite despejar analíticamente la velocidad inicial vertical ($v_y$) igualando la energía cinética inicial con la energía potencial gravitatoria en el punto de retorno superior ($\frac{1}{2} m v_y^2 = m g h$), de donde se obtiene la relación exacta $v_y = \sqrt{2gh}$, eliminando la calibración empírica de constantes arbitrarias [1], [25].

### Pipeline Gráfico Programable, Superficies Paramétricas e Iluminación 3D

En el ámbito del renderizado acelerado por hardware, el estándar OpenGL 3.3 *Core Profile* abandona el antiguo pipeline de funciones fijas en favor de un pipeline programable ejecutado directamente en la GPU [3], [6]. La información geométrica se transfiere desde la memoria principal hacia la memoria de video (VRAM) mediante Objetos de Búfer de Vértices (*VBO*) y Objetos de Arreglos de Vértices (*VAO*) que especifican el formato y zancada (*stride*, número de bytes que hay entre el inicio de un atributo de un vértice y el inicio del mismo atributo en el vértice siguiente) de los atributos, y Búferes de Elementos (*EBO*) que permiten reutilizar vértices compartidos mediante trazado indexado [3], [6], [7]. Cada  unidad geométrica atraviesa etapas programables, escritas en el lenguaje de sombreado GLSL: en el *Vertex Shader*, cada vértice es transformado hacia el espacio de coordenadas normalizadas del dispositivo (*NDC*) mediante el producto de las matrices de Modelo, Vista y Proyección ($MVP$), mientras que en el *Fragment Shader* se evalúa el color definitivo de cada fragmento rasterizado [3], [7], [21].

Cuando se desea sintetizar volúmenes tridimensionales sin depender de archivos externos de modelado ni bibliotecas de importación, se recurre a superficies paramétricas discretizadas algorítmicamente mediante coordenadas esféricas de latitud y longitud, cilindros, conos y perfiles poligonales extruidos a lo largo de curvas espaciales [15], [16]. Para garantizar la consistencia topológica de estas mallas procedurales, todos los triángulos deben compartir un orden de devanado (*winding order*) uniforme con vectores normales apuntando hacia el exterior del volumen [15]. Dado un triángulo definido por los vértices $\vec{A}$, $\vec{B}$ y $\vec{C}$, su normal geométrica se calcula mediante el producto cruz $(\vec{B} - \vec{A}) \times (\vec{C} - \vec{A})$ y se valida contra un vector guía exterior mediante producto punto; si la normal resultante apunta hacia el interior, permutar dos vértices invierte su orientación asegurando caras exteriores consistentes [15].

Para generar un estilo visual donde a cada triángulo de la malla se le asigna una única normal modo *low-poly*, se aplica sombreado plano (*flat shading*) bajo el modelo de reflexión de Phong simplificado [3], [7]. A diferencia del sombreado de Gouraud, que interpola normales suavemente entre vértices adyacentes, el sombreado plano asigna un único vector normal $\vec{N}$ perpendicular a toda la superficie de cada triángulo [3], [7]. Cuando la malla experimenta transformaciones de escala no uniformes, los vectores normales deben transformarse mediante la matriz normal definida como la transpuesta de la inversa de la submatriz superior izquierda de la matriz de modelo ($\mathbf{N} = (\mathbf{M}_{\text{modelo}}^{-1})^T$) para preservar su ortogonalidad respecto a la superficie [6], [7]. En el *Fragment Shader*, la intensidad lumínica resultante combina una componente ambiental constante con una componente difusa proporcional al producto punto entre la normal unitaria $\vec{N}$ y el vector de dirección de la luz $\vec{L}$ [6], [7]:

$$I = I_{\text{ambiental}} + I_{\text{difusa}} \cdot \max(\vec{N} \cdot \vec{L}, 0)$$

La visibilidad correcta entre superficies tridimensionales opacas se resuelve habilitando la prueba de profundidad (*Depth Testing* mediante el *Z-buffer*), descartando los fragmentos ocluidos por geometría más cercana a la cámara [3], [7]. Sin embargo, en arquitecturas gráficas híbridas que superponen elementos bidimensionales sobre modelos tridimensionales, resulta necesario desactivar el *Z-buffer* en la pasada bidimensional y habilitar la mezcla de colores (*Alpha Blending* mediante `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) para evitar artefactos de recorte [3], [7].

### Geometría Computacional: Intersección Segmento-Círculo, Slicing Híbrido y Extrusión de Trazos

La interacción directa mediante dispositivos apuntadores sobre escenas gráficas exige resolver problemas de intersección geométrica y síntesis de trazos continuos [2], [9]. Mientras que en entornos puramente tridimensionales la selección de objetos (*picking*) requiere proyectar un rayo desde la cámara hacia el espacio profundo invirtiendo la matriz $MVP$ [2], en sistemas cuya jugabilidad se desarrolla sobre un plano de acción bidimensional el problema se reduce a evaluar la intersección entre la trayectoria discreta del cursor y las envolventes circulares de las entidades [1], [2]. Dado un segmento de recta finito delimitado por los extremos $\vec{A}$ y $\vec{B}$, y un círculo de centro $\vec{C}$ y radio $r$, el punto $\vec{P}$ más cercano al centro sobre el segmento se obtiene proyectando el vector $\vec{C} - \vec{A}$ sobre el vector director $\vec{B} - \vec{A}$ y acotando el parámetro escalar $t$ al intervalo cerrado $[0, 1]$ [1], [2]:

$$t = \text{clamp}\left(\frac{(\vec{C} - \vec{A}) \cdot (\vec{B} - \vec{A})}{\Vert{}\vec{B} - \vec{A}\Vert{}^2}, 0, 1\right), \quad \vec{P} = \vec{A} + t(\vec{B} - \vec{A})$$

Para optimizar el rendimiento computacional en tiempo de ejecución, la verificación de colisión evita la extracción de la raíz cuadrada implícita en la distancia euclidiana $\Vert{}\vec{C} - \vec{P}\Vert{} \le r$, evaluando en su lugar la desigualdad cuadrática equivalente $\Vert{}\vec{C} - \vec{P}\Vert{}^2 \le r^2$, mientras contempla explícitamente el caso de segmentos degenerados donde $\Vert{}\vec{B} - \vec{A}\Vert{}^2 = 0$ para prevenir divisiones por cero [1], [2].

Respecto a la fragmentación visual de los cuerpos tras un corte (*slicing*), la literatura especializada en gráficos tridimensionales señala que seccionar mallas poligonales arbitrarias en tiempo real implica calcular intersecciones plano-triángulo, re-triangular las caras divididas y generar geometría nueva para sellar las caras internas (*capping*), lo cual conlleva un elevado coste computacional [4], [5]. Como alternativa eficiente, los sistemas híbridos reemplazan el modelo 3D intacto por dos polígonos bidimensionales orientados según el ángulo del tajo ($\theta = \text{atan2}(\Delta y, \Delta x)$) e impulsados en sentidos opuestos a lo largo de la normal al corte [1], [4], [5]. De forma complementaria, dado que el grosor máximo de las primitivas de línea nativas en OpenGL Core Profile depende del controlador gráfico, la estela del cursor se sintetiza dinámicamente como una cinta poligonal (`GL_TRIANGLE_STRIP`) extruyendo cada nodo del historial a lo largo de su normal unitaria $\vec{N} = (-T_y, T_x)$ con anchura $w_i$ y opacidad $\alpha_i$ decrecientes según la antigüedad temporal del punto [9].

### Paralelismo a Nivel de Datos mediante Vectorización SIMD (AVX)

Cuando la trayectoria reciente del cursor contiene decenas de segmentos consecutivos que deben verificarse contra múltiples proyectiles activos en cada fotograma, la evaluación secuencial puede convertirse en un cuello de botella computacional [12]. Dado que la prueba de intersección segmento-círculo ejecuta exactamente las mismas operaciones aritméticas sobre conjuntos independientes de coordenadas, el problema exhibe paralelismo a nivel de datos idóneo para instrucciones SIMD (*Single Instruction, Multiple Data*) [11], [12].

Las extensiones vectoriales AVX (*Advanced Vector Extensions*) de la arquitectura x86 incorporan registros de 256 bits (`__m256`) capaces de almacenar ocho números en punto flotante de precisión simple simultáneamente [11]. Mediante intrínsecos vectoriales, es posible cargar las coordenadas de ocho segmentos consecutivos en registros `__m256`, calcular en paralelo las diferencias vectoriales, productos punto, enmascaramientos condicionales contra segmentos degenerados (`_mm256_blendv_ps`), acotamientos de parámetros (`_mm256_max_ps` y `_mm256_min_ps`) y comparaciones de distancias cuadradas (`_mm256_cmp_ps`), comprimiendo finalmente los ocho resultados booleanos en una máscara entera de 8 bits mediante `_mm256_movemask_ps` [11]. Para preservar la portabilidad hacia procesadores antiguos o arquitecturas distintas a x86, este enfoque se combina con despacho dinámico en tiempo de ejecución (*runtime dispatch*) consultando las capacidades de la CPU para alternar entre la rutina vectorizada y un bucle escalar equivalente [11], [12].

### Arquitectura de Software, Gestión Determinista de Recursos y Audio Polifónico

Para estructurar el flujo de control de una aplicación interactiva sin acoplamientos rígidos, la ingeniería de software emplea el patrón de Máquina de Estados Finitos (FSM), formalizando el ciclo de vida del sistema como un conjunto finito de estados discretos mutuamente excluyentes donde cada estado encapsula su propia lógica de actualización y renderizado [26]. En C++17, la gestión determinista de memoria en CPU y GPU se sustenta en el paradigma RAII (*Resource Acquisition Is Initialization*), vinculando el ciclo de vida de los recursos dinámicos al alcance léxico de objetos propietarios mediante punteros inteligentes de propiedad exclusiva (`std::unique_ptr`), destructores virtuales y el patrón idiomático *erase-remove* [13], [14]. De manera complementaria, el patrón PIMPL (*Pointer to Implementation*) aísla bibliotecas externas voluminosas detrás de un puntero opaco a una estructura privada, reduciendo los tiempos de compilación y manteniendo limpias las interfaces públicas [13].

Finalmente, la representación compacta de estados binarios de entidades se logra mediante registros de banderas manipulados con álgebra booleana a nivel de bits (`|`, `&`, `^`, `&= ~`), mientras que el almacenamiento centralizado de texturas y sonidos emplea tablas hash (`std::unordered_map`) con acceso en tiempo constante promedio $O(1)$. Para la renderización tipográfica, los glifos vectoriales se rasterizan previamente mediante FreeType [10] y se empaquetan en un único atlas monocromático de $10 \times 10$ celdas, una optimización sobre el esquema de una textura por glifo descrito en [8]. En el subsistema acústico, la reproducción simultánea de cortes consecutivos se resuelve mediante un banco polifónico, que es tener multiples sonidos que se pueden reproducir simultaneamente, administrado bajo una política *round-robin* con modulación aleatoria de frecuencia (*pitch*) [19] y degradación silenciosa ante ausencia de hardware de audio [18].

---

## Metodología

### Enfoque Incremental por Hitos y Arquitectura Desacoplada Multiplataforma

El desarrollo del sistema se estructuró bajo una metodología iterativa e incremental organizada en cinco etapas funcionales o *sprints*, complementadas con una extensión final dedicada a la persistencia de clasificaciones históricas. Cada etapa fue planificada con objetivos técnicos delimitados y criterios de aceptación verificables antes de integrar nueva funcionalidad. El diseño arquitectónico se rigió desde su concepción por el principio de separación estricta de responsabilidades: los módulos responsables de la cinemática (`Physics2D`), la representación vectorial (`Vector2D<T>`), la detección de colisiones (`Collision`) y las reglas de partida (`GameSession`) operan sobre tipos matemáticos propios sin incluir cabeceras de OpenGL ni de audio, delegando la visualización a `Renderer` y la reproducción sonora a `AudioEngine` [13], [14].

Para asegurar la reproducibilidad multiplataforma en entornos Linux, macOS y Windows, se configuró un esquema de compilación fuera del árbol de fuentes (*out-of-source build*) gobernado por CMake 3.16 bajo el estándar C++17. Las bibliotecas fundamentales de gestión de ventanas, carga de contexto gráfico y álgebra matricial por GLFW, GLAD2 (generado dinámicamente mediante Python y Jinja2) y GLM.[10], [17], [18] se integraron como submódulos versionados dentro del repositorio, complementadas con FreeType para la rasterización tipográfica y las bibliotecas autónomas de cabecera única `stb_image` y `miniaudio` [3], [20], [22], [23]. Cada incremento funcional fue sometido a verificación mediante compilación estricta sin advertencias (`-Wall -Wextra -Wpedantic`), pruebas unitarias automatizadas de equivalencia numérica sobre 200,000 casos aleatorios para validar la coincidencia exacta entre la ruta SIMD AVX y su respaldo escalar [11], y validación visual mediante renderizado fuera de pantalla (*offscreen*) utilizando *Framebuffers* dedicados. Este script de stress testing no se incluye en el .zip.

Dentro de la arquitectura del proyecto, se seleccionaron GLFW, GLAD2 y GLM como bibliotecas auxiliares fundamentales para desacoplar el motor de juego respecto a las llamadas del sistema operativo y de la GPU. GLFW gestiona la creación de la ventana, el contexto gráfico OpenGL 3.3 y la captura de eventos de teclado y ratón; GLAD2 realiza la carga dinámica de punteros de funciones del API de OpenGL según el perfil Core utilizado; y GLM proporciona las estructuras algebraicas optimizadas (vectores, matrices y transformaciones afines) requeridas para la simulación cinemática y la construcción de matrices de Modelo, Vista y Proyección.

### Diseño del Motor Híbrido 2D/3D, Trazado de Interacción e Iluminación

Durante las primeras iteraciones se construyó una arquitectura puramente bidimensional orientada a validar el polimorfismo de entidades, la integración de Euler semi-implícita, el trazado continuo del cursor y el corte analítico segmento-círculo [1]. Una vez estabilizada la jugabilidad base, la metodología evolucionó hacia un esquema híbrido 2D/3D que evita el alto costo computacional del seccionamiento geométrico tridimensional en tiempo real [4], [5]. Para unificar el espacio de coordenadas entre la simulación física y los modelos volumétricos, se adoptó OpenGL 3.3 *Core Profile* con una matriz de proyección ortográfica compartida `glm::ortho(0.0f, 1920.0f, 0.0f, 1080.0f, -1000.0f, 1000.0f)` [3], [6]. La amplitud del rango de profundidad en el eje $Z$ ($[-1000, 1000]$) permite que las mallas tridimensionales roten libremente en el espacio sin sufrir recortes en los planos cercano o lejano, manteniendo sus centros proyectados en correspondencia directa con las coordenadas lógicas bidimensionales [3], [6].

En este diseño híbrido, el seguimiento del cursor prescinde del lanzamiento de rayos tridimensionales (*raycasting*) mediante inversión de matrices [2] y modela el barrido del ratón como una polilínea de hasta 24 nodos recientes almacenados en una cola doble (`std::deque`) con caducidad temporal de $0.18\text{ s}$. La visualización de esta estela se resuelve mediante una cinta dinámica `GL_TRIANGLE_STRIP` extruida a lo largo de la normal unitaria $\vec{N} = (-T_y, T_x)$ de cada segmento, modulando su grosor y canal alfa en función de su antigüedad [9]. Asimismo, para resolver la oclusión entre cuerpos volumétricos y capas planas, el renderizado de cada fotograma se dividió en dos pasadas diferenciadas: una primera pasada tridimensional con `GL_DEPTH_TEST` habilitado para dibujar las mallas procedurales *low-poly* iluminadas con sombreado plano, luz direccional fija y componente ambiental (`uAmbient = 0.38f`) mediante la matriz normal $\mathbf{N} = (\mathbf{M}_{\text{modelo}}^{-1})^T$ [3], [6], [7], [15]; y una segunda pasada bidimensional con la prueba de profundidad desactivada y mezcla alfa activa (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) para superponer las siluetas poligonales de las mitades cortadas (`GL_TRIANGLE_FAN`), las partículas de jugo y explosión, la cinta de la espada y los elementos tipográficos de interfaz [7], [8], [10].

### Arquitectura de Subsistemas: FSM, RAII, Audio Round-Robin y Persistencia

El flujo operativo global de la aplicación se articuló alrededor de una Máquina de Estados Finitos (`GameState`) compuesta por cinco estados mutuamente excluyentes (`kMenu`, `kPlaying`, `kPaused`, `kNameEntry` y `kGameOver`), centralizando las reglas de transición ante eventos de teclado y condiciones de derrota [26]. Cada estado maneja tanto los subsistemas activos como el escenario visual desplegado mediante una interpolación lineal de opacidad (*crossfade*) de $0.8\text{ s}$ entre cuatro fondos del dojo [7].

| Estado (`GameState`) | Lógica Activa de Simulación | Escenario de Fondo (`BackgroundScene`) | Capa de Interfaz (`GameUi`) | Disparador de Transición / Condición de Salida |
| --- | --- | --- | --- | --- |
| `kMenu` | Totalmente congelada; sin física ni generación de proyectiles. | `kOutside` (`dojo_outside.png`) | Título principal, instrucciones y tabla lateral Top 10. | Tecla `Enter` o `Espacio` $\rightarrow$ `kPlaying` (reinicia sesión); `Esc` cierra ventana. |
| `kPlaying` | Completa (`GameSession::update`): física de Euler, spawner, colisiones y partículas. | `kRoom` (`dojo_inside.png`) | Marcador superior en tiempo real (`PUNTOS` y `VIDAS`). | Tecla `P` o `Esc` $\rightarrow$ `kPaused`; cero vidas o bomba $\rightarrow$ evalúa `qualifies()`. |
| `kPaused` | Congelada; detención temporal del avance físico de las entidades. | `kInside` (`dojo_room.png`) | Capa semitransparente con opciones de reanudación, reinicio o menú. | Tecla `P` o `Esc` $\rightarrow$ `kPlaying`; `R` reinicia partida; `M` $\rightarrow$ `kMenu`. |
| `kNameEntry` | Parcial (`updateEffects`): física congelada, partículas residuales activas. | `kNursery` (`dojo_nursery.png`) | Formulario de captura alfanumérica para nuevo récord (máx. 10 caracteres). | Califica en Top 10; `Enter` guarda en disco $\rightarrow$ `kGameOver`; `Esc` omite guardado. |
| `kGameOver` | Parcial (`updateEffects`): simulación detenida, explosión residual activa. | `kNursery` (`dojo_nursery.png`) | Resultado final, causa de derrota y Top 10 con nuevo récord resaltado. | Tecla `Enter`, `Espacio` o `R` $\rightarrow$ `kPlaying`; `Esc` o `P` $\rightarrow$ `kMenu`. |

: Estados, lógica activa, escenario, interfaz y transiciones de la máquina de estados.

Para la administración centralizada de activos multimedia, se diseñó la clase `AssetManager` combinando dos tablas hash (`std::unordered_map`) con propiedad exclusiva RAII, indexando por claves textuales tanto las texturas cargadas con *mipmaps* como los efectos sonoros [13], [14], [20]. En el subsistema de audio, la biblioteca `miniaudio` se encapsuló detrás del patrón PIMPL (`AudioEngine` y `Sound`) [13] para evitar propagar su cabecera de más de $4\text{ MB}$ en las unidades de compilación, implementando un banco de cuatro voces predecodificadas por efecto ejecutadas en política *round-robin* con modulación aleatoria de tono ($[0.90, 1.15]$) [19] y degradación silenciosa si no existe dispositivo de sonido disponible [18]. Finalmente, se diseñó un módulo de persistencia (`HighScoreTable`) que serializa en texto plano las diez mejores puntuaciones dentro del directorio estándar de datos del usuario del sistema operativo. La localización física de estos recursos se delega al módulo `AssetPaths` (`src/core/AssetPaths.h/.cpp`), cuyo método `resolve()` construye una lista ordenada de raíces candidatas —la ruta absoluta inyectada por CMake mediante `FRUITNINJA_SOURCE_DIR`, seguida de `src/graphics/assets/`, `../src/graphics/assets/` y `../../src/graphics/assets/`— y devuelve la primera en la que el archivo existe, permitiendo ejecutar el binario desde la raíz del proyecto, desde `build/` o desde `build/bin/` sin rutas absolutas.

---

## Desarrollo

### Bases del Proyecto, Entorno Multiplataforma y Bucle Inicial

En la etapa fundacional se estructuró el sistema de compilación en `CMakeLists.txt` exigiendo CMake 3.16 [23] y el estándar C++17, integrando como submódulos versionados GLFW, GLAD2 y GLM, junto con la búsqueda del paquete FreeType del sistema (`find_package(Freetype REQUIRED)`) y una guarda explícita que impide que se generen archivos objeto y ejecutables mezclados con el código fuente. Se implementó la clase `Window` (`src/core/Window.h/.cpp`) como un objeto no copiable encargado de inicializar una ventana de $1920 \times 1080$ píxeles con contexto OpenGL 3.3 *Core Profile* y un búfer de profundidad de 24 bits, desacoplando el procesamiento de eventos (`Window::pollEvents()`) del cálculo del intervalo temporal entre fotogramas (`Window::updateDeltaTime()`).

Dentro de `src/main.cpp`, la función `main()` inicializa en secuencia ordenada `Window`, `Renderer`, `Input`, `AudioEngine`, `AssetManager`, `Background`, `GameSession`, `GameUi` y `HighScoreTable`, liberando todos los recursos en orden estricto inverso antes de finalizar el proceso. En el bucle principal `runGameLoop()`, el paso de tiempo $\Delta t$ se recorta superiormente mediante la constante `kMaxFrameTime = 0.05f` ($50\text{ ms}$) para prevenir saltos físicos o tunelización tras bloqueos momentáneos del sistema operativo o arrastres de ventana. Paralelamente, se definió la clase base abstracta `GameObject` (`src/core/GameObject.h`) con métodos virtuales puros `update(float dt)` y `render(Renderer&)`, destructor virtual e indicador polimórfico `uses3D()`, sentando la interfaz común de todas las entidades del juego.

Se aplica el patrón RAII mediante punteros inteligentes `std::unique_ptr`. La estructura `Mesh` conserva únicamente los identificadores de OpenGL y delega la eliminación explícita de buffers en la GPU (`glDeleteBuffers`, `glDeleteVertexArrays`, `glDeleteTextures`) a métodos controlados durante el apagado del contexto.

### Implementación del Motor de Físicas 2D y Cinemática de Lanzamiento

Sobre la base gráfica inicial se construyó la biblioteca matemática propia en `src/math/Vector2D.h` mediante la plantilla genérica `Vector2D<T>`, sobrecargando los operadores aritméticos (`+`, `-`, `*`, `/`, `+=`, `-=`, `*=`, `/=`, negación unaria e igualdad) e implementando producto punto (`dot`), norma euclidiana (`length`), norma al cuadrado (`lengthSquared`), normalización (`normalized`) y vector perpendicular (`perpendicular`). Con esta estructura se desarrolló el módulo `Physics2D` (`src/physics/Physics2D.h/.cpp`), donde la estructura `PhysicsBody` agrupa posición, velocidad y aceleración, y `Physics2D::integrate()` aplica la integración de Euler semi-implícita bajo la aceleración gravitacional constante `kGravity = (0, -980)` $\text{px/s}^2$, complementada con `integrateRotation()` acotada mediante `std::fmod`.

La entidad `Fruit` (`src/entities/Fruit.h/.cpp`) heredó de `GameObject` incorporando rotación angular y desactivación automática al descender por debajo del borde inferior de la pantalla con velocidad vertical negativa (desaparece los elementos que dejaron de ser parte del juego). Para generar proyectiles de forma continua, se implementó `Spawner` (`src/entities/Spawner.cpp`), equipado con un generador Mersenne Twister (`std::mt19937`) (Algoritmo para generar números pseudoaleatorios de alta calidad) inicializado con el reloj monotónico `std::chrono::steady_clock` [24]. En cada llamada a `Spawner::trySpawn(float dt)`, al agotarse el temporizador interno, `spawnFruit()` posiciona la entidad justo por debajo del borde inferior ($y = -r$) en una franja horizontal entre el $20\%$ y el $80\%$ del ancho de pantalla (`kSpawnXMinFactor` y `kSpawnXMaxFactor`). La velocidad vertical inicial se obtiene de forma analítica en `launchSpeedForApex(float apex)` mediante `std::sqrt(2.0f * gravity * apex)` a partir de una altura máxima sorteada entre el $45\%$ y el $80\%$ de la altura de visualización (`kMinApexFactor` y `kMaxApexFactor`). Todas las entidades activas se almacenaron bajo propiedad exclusiva en un contenedor polimórfico `std::vector<std::unique_ptr<GameObject>>` dentro de `GameSession`.

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig01_frutas_2d.jpg}
  \caption{Frutas bidimensionales generadas proceduralmente en pantalla durante el primer sprint.}
  \label{fig:frutas-2d}
\end{figure}

### Interacción de Entrada/Salida y Extrusión Dinámica de la Estela

Para capturar el movimiento del jugador, se desarrolló el subsistema `Input` (`src/core/Input.h/.cpp`), registrando callbacks estáticos de GLFW para posición de cursor, botones de ratón, flancos de teclado y entrada de caracteres vinculados a la instancia mediante `glfwSetWindowUserPointer`. Al recibir coordenadas del puntero, `Input` oculta el cursor del sistema e invierte el eje vertical ($y_{\text{juego}} = \text{alto} - y_{\text{GLFW}}$) para alinear los eventos con el espacio cartesiano de OpenGL. Sobre esta entrada opera la clase `Blade` (`src/entities/Blade.h/.cpp`), que almacena el historial reciente del cursor en una cola doble (`std::deque<TrailPoint>`) limitada a 24 nodos, filtrando movimientos menores a $2\text{ px}$ para evitar segmentos degenerados y haciendo expirar cada punto a los $0.18\text{ s}$ para que la estela se desvanezca suavemente incluso cuando el jugador detiene el puntero.

En la capa gráfica, `Renderer::drawTrail()` y su función auxiliar `buildTrailVertices()` (`src/graphics/Renderer.cpp`) reconstruyen cada fotograma una cinta poligonal continua (`GL_TRIANGLE_STRIP`) alojada en un búfer dinámico (`GL_DYNAMIC_DRAW`). Para cada nodo de la trayectoria se estima la dirección tangente mediante diferencias finitas centrales respecto a sus vecinos, se obtiene su normal unitaria perpendicular $\vec{N} = (-T_y, T_x)$ y se generan dos vértices laterales desplazados proporcionalmente al grosor instantáneo (`2.5` a `14 px`) y al canal alfa residual, renderizados mediante un programa de sombreado propio que interpola la opacidad por vértice.

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig02_estela.jpg}
  \caption{Estela del cursor reconstruida como una cinta poligonal con opacidad decreciente.}
  \label{fig:estela}
\end{figure}

### Intersección Geométrica, Vectorización SIMD (AVX) y División en Mitades

La mecánica central de corte se implementó combinando álgebra de bits, geometría analítica y paralelismo vectorial, los cuales fueron descritos anteriormente. El estado lógico de cada `Fruit` se compactó en un registro entero `unsigned int m_flags` manipulado mediante banderas binarias en el espacio `FruitFlag` (`kActive = 1u << 0`, `kSliced = 1u << 1`, `kBomb = 1u << 2`) a través de operaciones bitwise (`|=`, `&= ~`, `^=` y `&`), permitiendo representar simultáneamente estados combinados como una bomba activa. En cada fotograma, `Blade` actualiza un arreglo contiguo `std::vector<Collision::Segment>` ordenado del segmento más reciente al más antiguo y delega la búsqueda de impacto a `Collision::firstSegmentHit()` en `src/math/Collision.cpp`.

La función base `Collision::segmentIntersectsCircle()` proyecta el centro de la fruta sobre la recta del segmento mediante `toCenter.dot(segment) / lengthSquared`, acota el parámetro $t$ al intervalo $[0, 1]$ con `std::clamp` —asignando $t = 0$ en segmentos degenerados de longitud nula— y comprueba la intersección mediante `(center - closest).lengthSquared() <= radius * radius` sin recurrir a raíces cuadradas. Cuando la compilación habilita `FRUITNINJA_ENABLE_AVX` y `avxAvailable()` confirma el soporte del procesador en tiempo de ejecución mediante `__builtin_cpu_supports("avx")`, `Collision::firstSegmentHit()` procesa bloques de ocho segmentos en paralelo invocando a `hitMask8()`, compilada de forma aislada con `__attribute__((target("avx")))`. Dentro de esta rutina, las coordenadas de ocho segmentos se cargan en registros vectoriales `__m256` mediante `_mm256_setr_ps`, se calculan en paralelo diferencias y productos punto, se protegen divisiones por cero mediante `_mm256_blendv_ps`, se acota $t$ con `_mm256_max_ps` y `_mm256_min_ps`, y se evalúa la desigualdad cuadrática mediante `_mm256_cmp_ps` con el predicado `_CMP_LE_OQ`. La máscara booleana resultante se comprime en un entero de 8 bits con `_mm256_movemask_ps` y se recorre mediante un bucle portable de desplazamiento de bits para localizar el bit menos significativo activo, preservando el orden cronológico exacto del tajo mientras los segmentos remanentes o procesadores sin AVX se resuelven con la ruta escalar equivalente.

Al detectarse un impacto sobre una fruta regular, `Fruit::slice(cutDirection)` alinea el diámetro de corte con `std::atan2`, desactiva `kActive`, activa `kSliced` e instancia dos objetos `FruitHalf` (`src/entities/FruitHalf.h/.cpp`) separados inicialmente a lo largo de `direction.perpendicular()`, dotándolos de velocidades lineales divergentes y velocidades angulares opuestas (`±kHalfSpinSpeed`).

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

Las instrucciones AVX de 256 bits requieren o se benefician del alineamiento a 32 bytes. En el código, la carga de datos en los registros `__m256` se realiza mediante intrínsecos de empaquetado como `_mm256_setr_ps`, lo que evita fallos de segmentación aunque la estructura de segmentos en la RAM no esté estrictamente alineada.

### Gamificación del Entorno, Máquina de Estados, Tipografía y Sistemas de Partículas

Para articular la experiencia jugable completa, se formalizó la Máquina de Estados Finitos en `src/game/GameState.h` (`kMenu`, `kPlaying`, `kPaused`, `kNameEntry`, `kGameOver`), centralizando la lógica de transición en `transitionFor()` dentro de `src/main.cpp`. El módulo `Background` (`src/graphics/Background.h/.cpp`) vincula cada estado con un escenario visual (`kOutside` en menú, `kRoom` mapeado deliberadamente a `dojo_inside.png` durante la partida, `kInside` mapeado a `dojo_room.png` en pausa y `kNursery` en fin de partida), ejecutando un *crossfade* lineal de $0.8\text{ s}$ al dibujar el escenario anterior opaco y el nuevo encima con opacidad creciente. La renderización de texto se resolvió en `TextRenderer` (`src/graphics/TextRenderer.h/.cpp`) utilizando FreeType para rasterizar los caracteres ASCII imprimibles (códigos 32 al 126) en un atlas monocromático `GL_RED` de $10 \times 10$ celdas ($64\text{ px}$ por glifo), consumido por `GameUi` (`src/game/GameUi.h`) para dibujar marcadores, menús y sombras desplazadas (`drawCenteredWithShadow`) sobre paneles semitransparentes.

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

En `src/game/GameSession.cpp` se implementaron las reglas de partida: el jugador inicia con `kStartingLives = 3` vidas, pierde una vida por cada fruta no bomba que cae sin ser cortada (`countMissedFruits()`), incrementa su puntaje al cortar frutas aplicando un margen de indulgencia `kCutRadiusFactor = 1.15f`, y pierde instantáneamente si corta una bomba. Para enriquecer la respuesta visual se desarrolló la clase `Particle` (`src/entities/Particle.h/.cpp`) con gravedad escalada y arrastre lineal, permitiendo que `emitJuice()` disperse `kJuiceParticles = 14` gotas con variación cromática del color de la pulpa y `emitExplosion()` genere `kExplosionParticles = 24` partículas alternando chispas naranjas y humo oscuro que continúan animándose incluso tras transitar al estado de fin de partida.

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

### Pulido Final: Renderizado Híbrido 3D, Gestión de Recursos, Dificultad y Audio

En la fase de pulido final se centralizó la administración de recursos en `src/core/AssetManager.cpp` mediante dos tablas hash `std::unordered_map`: una para texturas decodificadas en formato RGBA con `stb_image` y generación de *mipmaps* en `Renderer::loadTexture()`, y otra para efectos sonoros encapsulados en `std::unique_ptr<Sound>`. Los módulos `AudioEngine` y `Sound` (`src/audio/`) aíslan la biblioteca `miniaudio` detrás del patrón PIMPL, administrando cuatro voces predecodificadas por efecto (`sfx_slice`, `sfx_bomb`, `sfx_miss`, `sfx_gameover`) en política *round-robin* con modulación aleatoria de tono en el intervalo $[0.90, 1.15]$ al cortar frutas y degradación silenciosa, si no hay hardware de sonido disponible, registra una advertencia y continúa ejecutándose en silencio. Asimismo, `Spawner::difficulty()` introdujo una progresión lineal a lo largo de `kDifficultyRampSpawns = 30` lanzamientos que reduce el intervalo de aparición de $[0.55, 1.15]\text{ s}$ a $[0.32, 0.80]\text{ s}$, eleva la velocidad horizontal máxima del $10\%$ al $14\%$ del ancho de pantalla y aumenta la probabilidad de bombas del $16\%$ al $28\%$ tras `kBombGraceSpawns = 4` lanzamientos iniciales, dotando a las bombas de un radio $8\%$ mayor (`kBombRadiusBonus = 1.08f`). Durante las pruebas de pulido se evaluó un efecto de vibración de cámara (*screen shake*), pero tras verificar empíricamente que producía una percepción de parpadeo (*jitter*) entre fotogramas mientras el motor sonoro operaba en $\sim 0.1\,\mu\text{s}$ por disparo, se eliminó por completo en favor de las partículas y el audio.

Finalmente, se implementó la síntesis procedural de mallas tridimensionales en `src/graphics/FruitMesh.cpp`. La rutina `addTriangle()` calcula el producto cruz de cada triángulo y verifica su orientación contra un vector guía exterior (`outwardHint`), asegurando normales consistentes para el sombreado plano. Mediante `makeSphere()`, `addCylinder()`, `addCone()` y `makeBanana()`, el sistema genera en memoria al arrancar las geometrías del melón con bandas longitudinales, la manzana con hundimiento polar (`dimple = 0.28f`), la naranja, el limón con puntas cónicas, el plátano extruido con perfil octagonal sobre una curva parabólica modulada sinusoidalmente, y la bomba con banda roja, mecha cilíndrica y chispa esférica. En `GameSession::render()`, `Renderer::begin3D()` activa `GL_DEPTH_TEST` para dibujar las entidades 3D mediante `Renderer::drawMesh()` aplicando la matriz normal $\mathbf{N} = (\mathbf{M}_{\text{modelo}}^{-1})^T$ e iluminación difusa direccional con luz ambiental `uAmbient = 0.38f`, mientras que `Renderer::end3D()` desactiva la prueba de profundidad para dibujar las siluetas 2D de `FruitHalf` mediante `Renderer::drawPolygon()`, las partículas, la estela de la espada y la interfaz. Las mallas resultantes se encapsulan en la estructura `Mesh` (`src/graphics/Mesh.h`), que únicamente conserva los identificadores de GPU (`vao`, `vbo`, `ebo`), el número de índices (`indexCount`) y el predicado `valid()`, delegando en `Renderer` la creación, el dibujo y la liberación de los objetos OpenGL conforme al principio de responsabilidad única.

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig10_frutas_3d.jpg}
  \caption{Mallas tridimensionales facetadas de las frutas generadas en el quinto sprint.}
  \label{fig:frutas-3d}
\end{figure}

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig11_escena_3d.jpg}
  \caption{Escena híbrida 2D/3D con iluminación plana y prueba de profundidad.}
  \label{fig:escena-3d}
\end{figure}

### Persistencia de Clasificaciones Históricas (Top 10)

Finalmente y como parte de la gamificación del proyecto, se desarrolló la clase `HighScoreTable` (`src/game/HighScoreTable.h`) para conservar de forma persistente las diez mejores puntuaciones obtenidas. Al concluir una partida, `runGameLoop()` consulta `highScores.qualifies(session.score())`; si el puntaje supera al décimo clasificado o existen lugares vacantes, la máquina de estados transita hacia `kNameEntry`. En este estado, el sistema captura eventos de texto mediante `glfwSetCharCallback`, filtrando caracteres alfanuméricos y espacios en mayúsculas hasta un límite de `kMaxNameLength = 10` caracteres y permitiendo borrar con `Backspace`.

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig12_registro_nombre.jpg}
  \caption{Formulario de registro de nombre para una nueva puntuación récord.}
  \label{fig:registro}
\end{figure}

Al confirmar con `Enter`, `HighScoreTable::sanitizeName()` normaliza la cadena —asignando `"JUGADOR"` si queda vacía—, inserta la entrada manteniendo el orden descendente de los diez mejores registros y ejecuta `HighScoreTable::save()`. La tabla se serializa en texto plano con formato `puntuacion<TAB>nombre` dentro del directorio estándar de datos del usuario, según el sistema operativo:

- Linux: `$XDG_DATA_HOME/fruitninja/highscores.txt`
- macOS: `~/Library/Application Support/FruitNinja/highscores.txt`
- Windows: `%APPDATA%\FruitNinja\highscores.txt`

También se admite la variable de entorno `FRUITNINJA_HIGHSCORE_PATH`. Al iniciar una nueva ejecución, `highScores.load()` reconstruye la clasificación desde disco ignorando líneas mal formadas y desplegándola tanto en la esquina superior derecha del menú principal como en la pantalla de fin de partida resaltando el nuevo récord obtenido.

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig13_top10_menu.jpg}
  \caption{Tabla Top 10 desplegada en el menú principal.}
  \label{fig:top10-menu}
\end{figure}

\begin{figure}[htbp]
  \centering
  \includegraphics[width=0.82\textwidth]{docs/figuras/fig14_top10_gameover.jpg}
  \caption{Tabla Top 10 en la pantalla de fin de partida con el nuevo récord resaltado.}
  \label{fig:top10-gameover}
\end{figure}

### Elementos Desarrollados con Asistencia de Inteligencia Artificial

Cumpliendo con la transparencia académica, se detallan los módulos y tareas específicas del proyecto cuya elaboración o debugging contó con asistencia de herramientas de inteligencia artificial: la generación procedural de los sonidos en formato WAV mediante el guion `tools/generate_sounds.py` (`src/graphics/assets/sounds/`) para evitar dependencias de licencias de terceros; la implementación de las primitivas paramétricas y triangulación de los modelos tridimensionales en `src/graphics/FruitMesh.h/.cpp` y `src/graphics/Mesh.h`; el cálculo geométrico de las siluetas bidimensionales de corte en `src/entities/FruitHalf.h/.cpp`; la estructuración de las tablas hash y liberación determinista de activos en `src/core/AssetManager.h/.cpp`; la configuración multiplataforma de `CMakeLists.txt` y Makefiles junto con la integración de las bibliotecas externas GLFW, GLAD, GLM, `miniaudio` y `stb_image`; así como el apoyo en tareas de diagnóstico y depuración de compilación y renderizado.

De igual manera, la asistencia de IA se empleó en la definición de la máquina de estados y sus transiciones (`src/game/GameState.h` y `transitionFor()` en `src/main.cpp`), en el generador de proyectiles (`src/entities/Spawner.cpp`) y en la integración del bloque de renderizado 3D de `Renderer` (`begin3D()`, `drawMesh()`, `end3D()`), incluyendo la matriz normal y la iluminación direccional. En todos los casos, el código generado fue revisado, compilado con advertencias estrictas y validado visualmente antes de integrarse.

---

## Conclusiones

La realización de este proyecto permitió integrar en una aplicación interactiva funcional de tiempo real los fundamentos de la programación avanzada en C++17, la arquitectura de software orientada a objetos y la graficación por computadora mediante OpenGL 3.3 *Core Profile*. Construir el motor desde cero bajo una arquitectura modular y estrictamente desacoplada demostró ser clave para gestionar el crecimiento incremental del código a lo largo de cinco hitos técnicos y una extensión de persistencia, permitiendo combinar simulación física determinista, geometría computacional, renderizado tridimensional, síntesis tipográfica y audio polifónico sin recurrir a motores comerciales.

Desde la perspectiva matemática y de cómputo de alto desempeño, la adopción del esquema de integración de Euler semi-implícito junto con el cálculo analítico de la velocidad inicial a partir del ápice objetivo ($v_y = \sqrt{2gh}$) garantizó trayectorias parabólicas estables y energéticamente consistentes. Asimismo, formular la detección de cortes mediante la proyección de segmentos sobre envolventes circulares evitando raíces cuadradas, y vectorizar dicha evaluación en bloques de ocho segmentos mediante registros AVX de 256 bits (`__m256`) con despacho dinámico en tiempo de ejecución, evidenció cómo el aprovechamiento explícito de las instrucciones SIMD del procesador acelera las pruebas geométricas manteniendo total portabilidad mediante respaldos escalares.

En el ámbito gráfico y de ingeniería de software, el diseño híbrido de dos pasadas permitió equilibrar la expresividad volumétrica de mallas 3D *low-poly* iluminadas con sombreado plano y prueba de profundidad frente a la agilidad visual de siluetas 2D cortadas, partículas dinámicas y cintas poligonales extruidas. De igual forma, el uso riguroso de punteros inteligentes bajo el paradigma RAII, el aislamiento de dependencias externas con el patrón PIMPL, el acceso en tiempo constante mediante tablas hash en `AssetManager` y la polifonía *round-robin* del subsistema acústico aseguraron una ejecución robusta, libre de fugas de memoria y tolerante a fallos de hardware.

La incorporación de la tabla de clasificaciones históricas cerró el ciclo de juego al dotar a cada partida de una consecuencia persistente, convierte una sesión efímera en un registro consultable desde el menú y desde la pantalla de fin de partida. Esta extensión evidenció que la separación entre la lógica de sesión, la interfaz y la persistencia permite añadir funcionalidad sin alterar la física ni el renderizador.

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