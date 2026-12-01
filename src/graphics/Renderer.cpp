#include "Renderer.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// stb_image es header-only; la implementación se compila una sola vez aquí.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

/**
 * @file Renderer.cpp
 * @brief Implementación de las primitivas de dibujado 2D y de la estela.
 *
 * Las figuras sólidas se dibujan a partir de dos mallas unitarias (círculo y
 * quad) transformadas con una matriz modelo. La estela, en cambio, genera una
 * cinta dinámica cada frame porque su geometría depende del recorrido del mouse.
 *
 * Blending (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`) permite que la estela se
 * desvanezca sin afectar a las figuras opacas.
 *
 * Referencia: The Nature of Code – Cap. 1 (sistemas de coordenadas).
 */

namespace {

/// Segmentos del círculo unitario: más segmentos = borde más suave.
constexpr int kCircleSegments = 64;

/// π, usado para generar la malla del círculo.
constexpr float kPi = 3.14159265358979323846f;

/// Distancia mínima para considerar válida una dirección en la estela.
constexpr float kMinDirectionLength = 1e-4f;

/// Floats por vértice en la estela: x, y, alpha.
constexpr int kTrailFloatsPerVertex = 3;

/// Código GLSL del vertex shader de figuras sólidas.
const char* kVertexSrc = R"(
#version 330 core
layout(location = 0) in vec2 aPos;

uniform mat4 uProjection;  // pantalla (0..width, 0..height) -> NDC
uniform mat4 uModel;       // escala/rotación/traslación de la figura

void main() {
    gl_Position = uProjection * uModel * vec4(aPos, 0.0, 1.0);
}
)";

/// Código GLSL del fragment shader de figuras sólidas.
const char* kFragmentSrc = R"(
#version 330 core
uniform vec4 uColor;
out vec4 FragColor;

void main() {
    FragColor = uColor;
}
)";

/// Vertex shader de texturas: quad transformado por modelo y proyección.
const char* kTextureVertexSrc = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform mat4 uProjection;
uniform mat4 uModel;

out vec2 vTexCoord;

void main() {
    vTexCoord = aTexCoord;
    gl_Position = uProjection * uModel * vec4(aPos, 0.0, 1.0);
}
)";

/// Fragment shader de texturas: conserva el color y aplica alpha uniforme.
const char* kTextureFragmentSrc = R"(
#version 330 core
in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform float uAlpha;
out vec4 FragColor;

void main() {
    vec4 texel = texture(uTexture, vTexCoord);
    FragColor = vec4(texel.rgb, texel.a * uAlpha);
}
)";

/// Vertex shader de la estela: la posición ya viene en píxeles de pantalla.
const char* kTrailVertexSrc = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in float aAlpha;

uniform mat4 uProjection;

out float vAlpha;

void main() {
    vAlpha = aAlpha;
    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
}
)";

/// Fragment shader de la estela: multiplica el alpha base por el del vértice.
const char* kTrailFragmentSrc = R"(
#version 330 core
uniform vec4 uColor;

in float vAlpha;
out vec4 FragColor;

void main() {
    FragColor = vec4(uColor.rgb, uColor.a * vAlpha);
}
)";

/// Vertex shader de mallas 3D: posición, normal y color por vértice.
const char* kMeshVertexSrc = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

out vec3 vNormal;
out vec3 vColor;

void main() {
    vNormal = uNormalMatrix * aNormal;
    vColor = aColor;
    gl_Position = uProjection * uModel * vec4(aPos, 1.0);
}
)";

/// Fragment shader de mallas 3D: luz direccional + ambiente sobre el color.
const char* kMeshFragmentSrc = R"(
#version 330 core
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uLightDirection;
uniform float uAmbient;
out vec4 FragColor;

void main() {
    vec3 normal = normalize(vNormal);
    float diffuse = max(dot(normal, uLightDirection), 0.0);
    vec3 color = vColor * (uAmbient + (1.0 - uAmbient) * diffuse);
    FragColor = vec4(color, 1.0);
}
)";

/**
 * @brief Compila un shader GLSL y verifica errores.
 * @param source Código fuente GLSL (terminado en '\0').
 * @param type   GL_VERTEX_SHADER o GL_FRAGMENT_SHADER.
 * @return ID del shader compilado, o 0 si hubo un error de compilación.
 */
unsigned int compileShader(const char* source, unsigned int type) {
    const unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) { // Verifica si la compilación del shader fue exitosa. Si no lo fue, obtiene el log de errores y lo imprime en la salida estándar de error, luego elimina el shader y devuelve 0 para indicar que hubo un fallo en la compilación.
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "[Renderer] Shader compile error: " << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

/**
 * @brief Enlaza un vertex y un fragment shader ya compilados.
 * @param vertexShader   ID del vertex shader.
 * @param fragmentShader ID del fragment shader.
 * @return ID del shader program, o 0 si el enlazado falló.
 */
unsigned int linkProgram(unsigned int vertexShader, unsigned int fragmentShader) {
    const unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success); // obtiene el estado de enlace del programa. Si el enlace falla, obtiene el log de errores y lo imprime en la salida estándar de error, luego elimina el programa y devuelve 0 para indicar que hubo un fallo en el enlace.
    if (success == GL_FALSE) {
        char log[512];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "[Renderer] Program link error: " << log << std::endl;
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

/**
 * @brief Compila y enlaza un par de shaders, liberando los shaders intermedios.
 * @param vertexSrc   Código GLSL del vertex shader.
 * @param fragmentSrc Código GLSL del fragment shader.
 * @return ID del shader program, o 0 si algo falló.
 */
unsigned int createProgram(const char* vertexSrc, const char* fragmentSrc) {
    const unsigned int vertexShader = compileShader(vertexSrc, GL_VERTEX_SHADER); // Compila el vertex shader y verifica si la compilación fue exitosa. Si falla, devuelve 0 para indicar que hubo un fallo en la compilación del vertex shader.
    if (vertexShader == 0) {
        return 0;
    }

    const unsigned int fragmentShader = compileShader(fragmentSrc, GL_FRAGMENT_SHADER); // Compila el fragment shader y verifica si la compilación fue exitosa. Si falla, elimina el vertex shader previamente compilado y devuelve 0 para indicar que hubo un fallo en la compilación del fragment shader.
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return 0;
    }

    const unsigned int program = linkProgram(vertexShader, fragmentShader); // Enlaza el vertex y fragment shader compilados en un programa de shader. Si el enlace falla, elimina ambos shaders y devuelve 0 para indicar que hubo un fallo en el enlace del programa.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

/**
 * @brief Sube una malla 2D estática (posiciones vec2) a un VAO/VBO nuevos.
 * @param vertices Vértices intercalados (x, y, x, y, ...).
 * @param vao      VAO de salida.
 * @param vbo      VBO de salida.
 */
void uploadMesh(const std::vector<float>& vertices, unsigned int& vao, unsigned int& vbo) {
    glGenVertexArrays(1, &vao); // Genera un VAO nuevo. VAO =  Vertex Array Object, que almacena el estado de los atributos de vértice y las configuraciones de los buffers asociados.
    glGenBuffers(1, &vbo);      // Genera un VBO nuevo. BVO = Vertex Buffer Object, que almacena los datos de los vértices en la memoria de la GPU para su uso en el pipeline gráfico.

    glBindVertexArray(vao); // Vincula el VAO para configurar sus atributos de vértice.
    glBindBuffer(GL_ARRAY_BUFFER, vbo); // Vincula el VBO para subir los datos de vértices a la GPU.
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW); // Carga los datos de vértices en el VBO

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

/**
 * @brief Crea el quad unitario con posición y coordenadas de textura.
 * @param vao VAO de salida.
 * @param vbo VBO de salida.
 *
 * Vértices en orden triangle strip: BL, BR, TL, TR. Las UV van de (0,0) en la
 * esquina inferior izquierda a (1,1) en la superior derecha.
 */
void uploadTextureQuad(unsigned int& vao, unsigned int& vbo) {
    const std::vector<float> vertices = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
    };

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); // Vincula el VBO para subir los datos de vértices a la GPU.
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW); // Carga los datos de vértices en el VBO

    constexpr int kFloatsPerVertex = 4;
    const auto stride = static_cast<GLsizei>(kFloatsPerVertex * sizeof(float));
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(2 * sizeof(float))); // Configura el segundo atributo de vértice para las coordenadas de textura, indicando que los datos comienzan después de los primeros dos floats (x, y) en cada vértice, y habilita este atributo para que pueda ser utilizado en el shader.
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

/**
 * @brief Genera los vértices de un círculo unitario como abanico de triángulos.
 *
 * El primer vértice es el centro (0,0) y los siguientes recorren la
 * circunferencia; se repite el primero al final para cerrar el abanico.
 * @return Vector intercalado (x, y) listo para subir a la GPU.
 */
std::vector<float> makeUnitCircleVertices() {
    std::vector<float> vertices;
    vertices.reserve(static_cast<std::size_t>(kCircleSegments + 2) * 2); // Reserva espacio para los vértices del círculo.

    vertices.push_back(0.0f);
    vertices.push_back(0.0f);

    for (int i = 0; i <= kCircleSegments; ++i) { // Genera los vértices de la circunferencia.
        const float angle = 2.0f * kPi * static_cast<float>(i)
                            / static_cast<float>(kCircleSegments);
        vertices.push_back(std::cos(angle));
        vertices.push_back(std::sin(angle));
    }
    return vertices;
}

/**
 * @brief Convierte una lista de puntos de estela en una cinta (triangle strip).
 * @param points Puntos ordenados del más antiguo al más reciente.
 * @return Vértices intercalados (x, y, alpha), dos por punto.
 *
 * Para cada punto se calcula la dirección de avance (diferencia central, salvo
 * en los extremos), su normal y los dos bordes de la cinta. Los puntos
 * degenerados (dirección casi nula) se omiten.
 */
std::vector<float> buildTrailVertices(const std::vector<Renderer::TrailPoint>& points) {
    std::vector<float> vertices;
    if (points.size() < 2) {
        return vertices;
    }

    vertices.reserve(points.size() * 2 * kTrailFloatsPerVertex);

    for (std::size_t i = 0; i < points.size(); ++i) { // Itera sobre cada punto de la estela para calcular los vértices de la cinta que representa la estela.
        glm::vec2 direction{0.0f};
        if (i == 0) {
            direction = points[1].position - points[0].position; // Calcula la dirección de avance para el primer punto como la diferencia entre el segundo y el primero.
        } else if (i + 1 == points.size()) {
            direction = points[i].position - points[i - 1].position; // Calcula la dirección de avance para el último punto como la diferencia entre el último y el penúltimo.
        } else {
            direction = points[i + 1].position - points[i - 1].position; // Calcula la dirección de avance para los puntos intermedios como la diferencia entre el siguiente y el anterior, obteniendo una aproximación de la dirección de movimiento en ese punto.
        }

        const float directionLength = glm::length(direction);
        if (directionLength < kMinDirectionLength) {
            continue;
        }

        const glm::vec2 normal = glm::vec2(-direction.y, direction.x) / directionLength;
        const float halfWidth = points[i].width * 0.5f; // Calcula la normal a la dirección de avance y la normaliza, luego calcula la mitad del ancho de la cinta en ese punto para determinar los bordes izquierdo y derecho de la cinta.
        const glm::vec2 left = points[i].position + normal * halfWidth;
        const glm::vec2 right = points[i].position - normal * halfWidth;

        vertices.push_back(left.x);
        vertices.push_back(left.y);
        vertices.push_back(points[i].alpha);

        vertices.push_back(right.x);
        vertices.push_back(right.y);
        vertices.push_back(points[i].alpha);
    }

    return vertices;
}

}  // namespace

bool Renderer::init(int screenWidth, int screenHeight) {
    if (!buildShaderProgram() || !buildTrailProgram() || !buildTextureProgram()
        || !buildMeshProgram()) {
        return false;
    }

    uploadProjection(screenWidth, screenHeight);

    // La estela necesita blending para desvanecerse; las figuras opacas no cambian.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return setupGeometry();
}

bool Renderer::buildShaderProgram() {
    m_shaderProgram = createProgram(kVertexSrc, kFragmentSrc);
    if (m_shaderProgram == 0) {
        return false;
    }

    // Obtiene las ubicaciones de los uniformes en el shader program para poder actualizar sus valores más adelante durante el renderizado.
    m_projectionLocation = glGetUniformLocation(m_shaderProgram, "uProjection");
    m_modelLocation = glGetUniformLocation(m_shaderProgram, "uModel");
    m_colorLocation = glGetUniformLocation(m_shaderProgram, "uColor");
    return true;
}

bool Renderer::buildTrailProgram() {
    m_trailProgram = createProgram(kTrailVertexSrc, kTrailFragmentSrc);
    if (m_trailProgram == 0) {
        return false;
    }

    // Obtiene las ubicaciones de los uniformes en el shader program de la estela para poder actualizar sus valores más adelante durante el renderizado.
    m_trailProjectionLocation = glGetUniformLocation(m_trailProgram, "uProjection");
    m_trailColorLocation = glGetUniformLocation(m_trailProgram, "uColor");
    return true;
}

bool Renderer::buildTextureProgram() {
    m_textureProgram = createProgram(kTextureVertexSrc, kTextureFragmentSrc);
    if (m_textureProgram == 0) {
        return false;
    }

    // Obtiene las ubicaciones de los uniformes en el shader program de texturas para poder actualizar sus valores más adelante durante el renderizado.
    m_textureProjectionLocation = glGetUniformLocation(m_textureProgram, "uProjection");
    m_textureModelLocation = glGetUniformLocation(m_textureProgram, "uModel");
    m_textureAlphaLocation = glGetUniformLocation(m_textureProgram, "uAlpha");
    m_textureSamplerLocation = glGetUniformLocation(m_textureProgram, "uTexture");
    return true;
}

bool Renderer::buildMeshProgram() {
    m_meshProgram = createProgram(kMeshVertexSrc, kMeshFragmentSrc);
    if (m_meshProgram == 0) {
        return false;
    }

    // Obtiene las ubicaciones de los uniformes en el shader program de mallas 3D para poder actualizar sus valores más adelante durante el renderizado.
    m_meshProjectionLocation = glGetUniformLocation(m_meshProgram, "uProjection");
    m_meshModelLocation = glGetUniformLocation(m_meshProgram, "uModel");
    m_meshNormalLocation = glGetUniformLocation(m_meshProgram, "uNormalMatrix");

    glUseProgram(m_meshProgram);
    glUniform3f(glGetUniformLocation(m_meshProgram, "uLightDirection"),
                -0.35f, 0.65f, 0.70f); // Dirección de la luz direccional en coordenadas del mundo; se normaliza en el shader.
    glUniform1f(glGetUniformLocation(m_meshProgram, "uAmbient"), 0.38f);
    return true;
}

void Renderer::uploadProjection(int screenWidth, int screenHeight) {
    // Mapea el espacio de pantalla (0,width) x (0,height) a NDC, con Y hacia arriba.
    // El rango de Z es amplio para que las mallas 3D tengan profundidad; los
    // elementos 2D se dibujan en z = 0 con el depth test desactivado.
    const glm::mat4 projection = glm::ortho(
        0.0f, static_cast<float>(screenWidth),
        0.0f, static_cast<float>(screenHeight),
        -1000.0f, 1000.0f); // Crea una matriz de proyección ortográfica que mapea las coordenadas de pantalla a coordenadas normalizadas de dispositivo (NDC), con el eje Y apuntando hacia arriba y un rango amplio en el eje Z para permitir la profundidad en las mallas 3D.

    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(m_projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

    glUseProgram(m_trailProgram);
    glUniformMatrix4fv(m_trailProjectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

    glUseProgram(m_textureProgram);
    glUniformMatrix4fv(m_textureProjectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

    glUseProgram(m_meshProgram);
    glUniformMatrix4fv(m_meshProjectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
}

bool Renderer::setupGeometry() {
    const std::vector<float> circleVertices = makeUnitCircleVertices();
    uploadMesh(circleVertices, m_circleVAO, m_circleVBO);
    m_circleVertexCount = static_cast<unsigned int>(circleVertices.size() / 2);

    // Quad unitario (-1..1) en orden de triangle strip: BL, BR, TL, TR.
    const std::vector<float> quadVertices = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f,
    };
    uploadMesh(quadVertices, m_rectVAO, m_rectVBO); // Sube un quad unitario a un VAO/VBO nuevos para dibujar rectángulos en pantalla.

    uploadTextureQuad(m_textureVAO, m_textureVBO); // Sube un quad unitario con coordenadas de textura a un VAO/VBO nuevos para dibujar texturas en pantalla.

    // Malla dinámica de la estela: posición (vec2) + alpha (float) por vértice.
    glGenVertexArrays(1, &m_trailVAO);
    glGenBuffers(1, &m_trailVBO);

    // Configura el VAO y VBO de la estela para que pueda recibir datos dinámicos cada frame. Se utiliza GL_DYNAMIC_DRAW porque los datos de la estela cambian con frecuencia.
    glBindVertexArray(m_trailVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_trailVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

    // Configura los atributos de vértice para la estela: el primer atributo (location 0) es la posición (vec2) y el segundo atributo (location 1) es el alpha (float). Se calcula el stride en bytes entre los atributos de cada vértice y se habilitan ambos atributos para que puedan ser utilizados en el shader.
    const auto stride = static_cast<GLsizei>(kTrailFloatsPerVertex * sizeof(float));
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Polígono dinámico 2D para las mitades con silueta por fruta. Se genera un VAO/VBO vacío y se rellena cada frame con los vértices de la silueta de la fruta correspondiente.
    glGenVertexArrays(1, &m_polygonVAO);
    glGenBuffers(1, &m_polygonVBO);
    glBindVertexArray(m_polygonVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_polygonVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // Mallas low-poly de las frutas: se generan una vez y se reutilizan, pero se suben a la GPU en este paso. Si alguna falla, se considera que las mallas no están listas.
    bool meshesReady = true;
    for (std::size_t i = 0; i < m_meshes.size(); ++i) {
        const MeshData data = makeFruitMesh(static_cast<FruitMeshId>(i));
        if (!uploadMeshData(data, m_meshes[i])) {
            meshesReady = false;
        }
    }

    return m_circleVAO != 0 && m_circleVBO != 0
        && m_rectVAO != 0 && m_rectVBO != 0
        && m_textureVAO != 0 && m_textureVBO != 0
        && m_trailVAO != 0 && m_trailVBO != 0
        && m_polygonVAO != 0 && m_polygonVBO != 0
        && meshesReady;
}

bool Renderer::uploadMeshData(const MeshData& data, Mesh& mesh) {
    if (data.vertices.empty() || data.indices.empty()) {
        return false;
    }

    // Crea un VAO, VBO y EBO para la malla 3D y sube los datos de vértices e índices a la GPU. Se configura el VAO para que los atributos de vértice (posición, normal y color) estén correctamente enlazados a los datos en el VBO.
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ebo);

    // Vincula el VAO para configurar sus atributos de vértice y enlazar los buffers correspondientes.
    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(data.vertices.size() * sizeof(MeshVertex)),
                 data.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(data.indices.size() * sizeof(std::uint32_t)),
                 data.indices.data(), GL_STATIC_DRAW);

    const auto stride = static_cast<GLsizei>(sizeof(MeshVertex));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(MeshVertex, position)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(MeshVertex, normal)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offsetof(MeshVertex, color)));
    glEnableVertexAttribArray(2);

    // Desvincula el VAO para evitar modificaciones accidentales y almacena la cantidad de índices en la malla para su uso posterior durante el renderizado.
    glBindVertexArray(0);
    mesh.indexCount = data.indices.size();
    return mesh.valid();
}

void Renderer::begin3D() {
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
}

void Renderer::end3D() {
    glDisable(GL_DEPTH_TEST);
}

void Renderer::drawMesh(FruitMeshId id, const glm::mat4& model) {
    const auto index = static_cast<std::size_t>(id);
    if (index >= m_meshes.size() || !m_meshes[index].valid()) {
        return;
    }

    // Calcula la matriz normal a partir de la matriz modelo para transformar correctamente las normales de los vértices en el shader. La matriz normal se obtiene como la transpuesta de la inversa de la matriz modelo, y se utiliza para mantener la iluminación correcta en las mallas 3D.
    const glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));
    glUseProgram(m_meshProgram);
    glUniformMatrix4fv(m_meshModelLocation, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(m_meshNormalLocation, 1, GL_FALSE, glm::value_ptr(normalMatrix));

    glBindVertexArray(m_meshes[index].vao);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_meshes[index].indexCount),
                   GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

Texture Renderer::loadTexture(const std::string& path) {
    stbi_set_flip_vertically_on_load(1);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (pixels == nullptr) { // Si la carga de la textura falla, se imprime un mensaje de error en la salida estándar de error indicando que no se pudo cargar la textura desde la ruta especificada, y se devuelve un objeto Texture vacío para indicar que no se pudo crear la textura.
        std::cerr << "[Renderer] No se pudo cargar la textura: " << path << std::endl;
        return {};
    }

    // Crea un objeto Texture y configura sus propiedades (ancho, alto e ID de textura) antes de subir los datos de la textura a la GPU. Se genera un ID de textura, se vincula la textura, se carga la imagen en la memoria de la GPU y se generan los mipmaps. Además, se configuran los parámetros de envoltura y filtrado de la textura para controlar cómo se renderiza en pantalla.
    Texture texture;
    texture.width = width;
    texture.height = height;

    glGenTextures(1, &texture.id);
    glBindTexture(GL_TEXTURE_2D, texture.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);

    return texture;
}

void Renderer::destroyTexture(Texture& texture) {
    if (texture.id != 0) {
        glDeleteTextures(1, &texture.id);
    }
    texture = Texture{}; // Reinicia el objeto Texture a un estado vacío para evitar referencias a una textura que ya ha sido eliminada de la GPU.
}

void Renderer::drawTexture(const Texture& texture, const glm::vec2& center,
                           const glm::vec2& size, float alpha) {
    if (!texture.valid() || alpha <= 0.0f) {
        return;
    }

    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
    model = glm::scale(model, glm::vec3(size.x * 0.5f, size.y * 0.5f, 1.0f));

    // Configura el shader program de texturas y establece los uniformes necesarios para renderizar la textura en pantalla. Se activa la textura, se vincula al sampler del shader y se dibuja un quad utilizando el VAO previamente configurado para representar la textura en la posición y tamaño deseados.
    glUseProgram(m_textureProgram);
    glUniformMatrix4fv(m_textureModelLocation, 1, GL_FALSE, glm::value_ptr(model));
    glUniform1f(m_textureAlphaLocation, alpha);
    glUniform1i(m_textureSamplerLocation, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.id);

    glBindVertexArray(m_textureVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::drawCircle(const glm::vec2& center, float radius, const glm::vec3& color,
                          float alpha) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
    model = glm::scale(model, glm::vec3(radius, radius, 1.0f));
    drawPrimitive(m_circleVAO, m_circleVertexCount, GL_TRIANGLE_FAN, model,
                  glm::vec4(color, alpha)); // Dibuja un círculo utilizando el VAO previamente configurado para representar un círculo unitario, escalando y trasladando el modelo para que se dibuje en la posición y tamaño deseados, y aplicando el color y alpha especificados.
}

void Renderer::drawRect(const glm::vec2& center, const glm::vec2& size,
                        float angleRadians, const glm::vec3& color, float alpha) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
    model = glm::rotate(model, angleRadians, glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(size.x * 0.5f, size.y * 0.5f, 1.0f));
    drawPrimitive(m_rectVAO, 4, GL_TRIANGLE_STRIP, model, glm::vec4(color, alpha)); // Dibuja un rectángulo utilizando el VAO previamente configurado para representar un quad unitario, escalando, rotando y trasladando el modelo para que se dibuje en la posición, tamaño y orientación deseados, y aplicando el color y alpha especificados.
}

void Renderer::drawPolygon(const std::vector<glm::vec2>& vertices, const glm::vec2& center,
                           float angleRadians, float scale, const glm::vec3& color,
                           float alpha) {
    if (vertices.size() < 3) {
        return;
    }

    // Calcula el centroide del polígono para usarlo como primer vértice del abanico de triángulos que representará el polígono. El centroide se obtiene sumando las coordenadas de todos los vértices y dividiendo por la cantidad de vértices.
    glm::vec2 centroid{0.0f};
    for (const glm::vec2& vertex : vertices) {
        centroid += vertex;
    }
    centroid /= static_cast<float>(vertices.size());

    std::vector<glm::vec2> fan;
    fan.reserve(vertices.size() + 2);
    fan.push_back(centroid);
    fan.insert(fan.end(), vertices.begin(), vertices.end());
    fan.push_back(vertices.front());  // cierra el abanico sobre el borde plano

    glBindVertexArray(m_polygonVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_polygonVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(fan.size() * sizeof(glm::vec2)),
                 fan.data(), GL_DYNAMIC_DRAW);
    glBindVertexArray(0);

    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
    model = glm::rotate(model, angleRadians, glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(scale, scale, 1.0f));
    drawPrimitive(m_polygonVAO, static_cast<unsigned int>(fan.size()), GL_TRIANGLE_FAN,
                  model, glm::vec4(color, alpha)); // Dibuja un polígono utilizando el VAO previamente configurado para representar un abanico de triángulos, escalando, rotando y trasladando el modelo para que se dibuje en la posición, tamaño y orientación deseados, y aplicando el color y alpha especificados.
}

void Renderer::drawTrail(const std::vector<TrailPoint>& points, const glm::vec4& color) {
    const std::vector<float> vertices = buildTrailVertices(points);
    const auto vertexCount = static_cast<int>(vertices.size() / kTrailFloatsPerVertex);
    if (vertexCount < 4) {  // hacen falta al menos dos puntos para una cinta
        return;
    }

    glUseProgram(m_trailProgram);
    glUniform4fv(m_trailColorLocation, 1, glm::value_ptr(color));

    glBindVertexArray(m_trailVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_trailVBO);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount);
    glBindVertexArray(0);
}

void Renderer::drawPrimitive(unsigned int vao, unsigned int vertexCount, unsigned int mode,
                             const glm::mat4& model, const glm::vec4& color) {
    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(m_modelLocation, 1, GL_FALSE, glm::value_ptr(model));
    glUniform4fv(m_colorLocation, 1, glm::value_ptr(color));

    glBindVertexArray(vao);
    glDrawArrays(mode, 0, static_cast<int>(vertexCount));
    glBindVertexArray(0);
}

void Renderer::cleanup() {
    if (m_trailVBO != 0) {
        glDeleteBuffers(1, &m_trailVBO);
        m_trailVBO = 0;
    }
    if (m_trailVAO != 0) {
        glDeleteVertexArrays(1, &m_trailVAO);
        m_trailVAO = 0;
    }
    if (m_polygonVBO != 0) {
        glDeleteBuffers(1, &m_polygonVBO);
        m_polygonVBO = 0;
    }
    if (m_polygonVAO != 0) {
        glDeleteVertexArrays(1, &m_polygonVAO);
        m_polygonVAO = 0;
    }
    if (m_textureVBO != 0) {
        glDeleteBuffers(1, &m_textureVBO);
        m_textureVBO = 0;
    }
    if (m_textureVAO != 0) {
        glDeleteVertexArrays(1, &m_textureVAO);
        m_textureVAO = 0;
    }
    if (m_circleVBO != 0) {
        glDeleteBuffers(1, &m_circleVBO);
        m_circleVBO = 0;
    }
    if (m_circleVAO != 0) {
        glDeleteVertexArrays(1, &m_circleVAO);
        m_circleVAO = 0;
    }
    if (m_rectVBO != 0) {
        glDeleteBuffers(1, &m_rectVBO);
        m_rectVBO = 0;
    }
    if (m_rectVAO != 0) {
        glDeleteVertexArrays(1, &m_rectVAO);
        m_rectVAO = 0;
    }
    for (Mesh& mesh : m_meshes) {
        if (mesh.ebo != 0) {
            glDeleteBuffers(1, &mesh.ebo);
        }
        if (mesh.vbo != 0) {
            glDeleteBuffers(1, &mesh.vbo);
        }
        if (mesh.vao != 0) {
            glDeleteVertexArrays(1, &mesh.vao);
        }
        mesh = Mesh{};
    }
    if (m_shaderProgram != 0) {
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }
    if (m_trailProgram != 0) {
        glDeleteProgram(m_trailProgram);
        m_trailProgram = 0;
    }
    if (m_textureProgram != 0) {
        glDeleteProgram(m_textureProgram);
        m_textureProgram = 0;
    }
    if (m_meshProgram != 0) {
        glDeleteProgram(m_meshProgram);
        m_meshProgram = 0;
    }
}
