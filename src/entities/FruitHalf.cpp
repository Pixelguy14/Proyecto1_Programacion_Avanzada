#include "FruitHalf.h"

#include "graphics/Renderer.h"

#include <algorithm>
#include <cmath>
#include <vector>

/**
 * @file FruitHalf.cpp
 * @brief Física y dibujado 2D de las mitades de fruta.
 *
 * La forma de la mitad ya no es un semicírculo genérico: cada fruta tiene una
 * silueta propia (el plátano es alargado y curvado, el limón estirado, etc.).
 * La silueta se dibuja con `Renderer::drawPolygon`, con una capa de cáscara y
 * otra de pulpa más pequeña.
 */

namespace {

/// Margen bajo la pantalla antes de eliminar una mitad que ya cayó.
constexpr float kKillMargin = 80.0f;

/// Fracción del radio que ocupa la pulpa respecto a la cáscara.
constexpr float kFleshScale = 0.82f;

/// Segmentos del arco de la silueta.
constexpr int kShapeSegments = 16;

/// Parámetros de la silueta de una fruta.
struct HalfShapeParams {
    float aspectX;  ///< Longitud a lo largo del corte.
    float aspectY;  ///< Altura del cuerpo de la mitad.
    float exponent; ///< >1 hace las puntas más afiladas.
    float skew;     ///< Asimetría suave (plátano).
};

/**
 * @brief Devuelve los parámetros de silueta de cada tipo de fruta.
 * @param id Tipo de fruta.
 * @return Aspectos y exponente de la mitad.
 */
HalfShapeParams halfShapeParams(FruitMeshId id) {
    switch (id) { // Devuelve los parámetros de silueta de cada tipo de fruta según su ID de malla, incluyendo la relación de aspecto en X e Y, el exponente para afilar las puntas y el sesgo para asimetría.
        case FruitMeshId::kMelon:
            return {1.00f, 1.10f, 1.00f, 0.00f};
        case FruitMeshId::kApple:
            return {0.95f, 0.95f, 1.00f, 0.00f};
        case FruitMeshId::kOrange:
            return {1.00f, 0.95f, 1.00f, 0.00f};
        case FruitMeshId::kLemon:
            return {1.30f, 0.85f, 1.15f, 0.00f};
        case FruitMeshId::kBanana:
            return {1.45f, 0.62f, 1.65f, 0.12f};
        case FruitMeshId::kBomb:
            return {1.00f, 1.00f, 1.00f, 0.00f};
    }
    return {1.00f, 1.00f, 1.00f, 0.00f};
}

/**
 * @brief Genera la silueta de una mitad en coordenadas locales.
 * @param id    Tipo de fruta.
 * @param scale Escala de la silueta (1 = cáscara, 0.82 = pulpa).
 * @return Contorno del arco; el borde plano es la recta que cierra el polígono.
 */
std::vector<glm::vec2> makeHalfShape(FruitMeshId id, float scale) {
    const HalfShapeParams params = halfShapeParams(id); // Obtiene los parámetros de silueta de la fruta según su ID de malla, incluyendo la relación de aspecto en X e Y, el exponente para afilar las puntas y el sesgo para asimetría.
    std::vector<glm::vec2> points; // Vector que almacenará los puntos de la silueta de la mitad de fruta en coordenadas locales, calculados a partir de los parámetros específicos de la fruta y la escala proporcionada.
    points.reserve(kShapeSegments + 1);

    for (int i = 0; i <= kShapeSegments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kShapeSegments);
        const float angle = 3.14159265358979323846f * t;
        // Cerca de π el seno puede quedar ligeramente negativo por el redondeo
        // de float; se recorta para que pow() no genere NaN en las puntas.
        const float sinAngle = std::max(0.0f, std::sin(angle)); // Calcula el seno del ángulo actual del arco, asegurándose de que no sea negativo para evitar problemas al aplicar la función de potencia más adelante, ya que un valor negativo podría generar NaN en las puntas de la silueta.
        const float x = std::cos(angle) * params.aspectX; // Calcula la coordenada X de la silueta de la mitad de fruta aplicando la relación de aspecto en X, multiplicando el coseno del ángulo actual del arco por el factor de aspecto en X para determinar la posición horizontal del punto en la silueta.
        const float y = std::pow(sinAngle, params.exponent) * params.aspectY
                      * (1.0f + params.skew * std::cos(angle)); // Calcula la coordenada Y de la silueta de la mitad de fruta aplicando el exponente para afilar las puntas y el sesgo para asimetría, multiplicando por la relación de aspecto en Y y ajustando según el ángulo actual del arco.
        points.push_back(glm::vec2{x * scale, y * scale}); // Agrega el punto calculado a la lista de puntos de la silueta, escalando las coordenadas X e Y según el factor de escala proporcionado (1 para cáscara, 0.82 para pulpa) y almacenando el resultado como un vector 2D de GLM.
    }

    return points;
}

}  // namespace

FruitHalf::FruitHalf(const Vector2D<float>& position, const Vector2D<float>& velocity,
                     float radius, float angle, float angularVelocity,
                     const glm::vec3& shellColor, const glm::vec3& fleshColor,
                     FruitMeshId meshId)
    : m_radius(radius),
      m_angle(angle),
      m_angularVelocity(angularVelocity),
      m_shellColor(shellColor),
      m_fleshColor(fleshColor),
      m_meshId(meshId) { // Inicializa los atributos de la mitad de fruta, incluyendo el radio, ángulo, velocidad angular, colores de cáscara y pulpa, y el ID de la malla correspondiente.
    m_body.position = position;
    m_body.velocity = velocity;
}

void FruitHalf::update(float dt) {
    Physics2D::integrate(m_body, Physics2D::kGravity, dt); // Actualiza la posición y la velocidad de la mitad de fruta usando integración de euler semi-implícita, aplicando la gravedad y el tiempo delta `dt` para calcular la nueva posición y velocidad de la mitad de fruta.
    Physics2D::integrateRotation(m_angle, m_angularVelocity, dt); // Actualiza la rotación de la mitad de fruta usando integración de euler semi-implícita, aplicando la velocidad angular y el tiempo delta `dt` para calcular el nuevo ángulo de rotación.

    if (hasFallenOffScreen()) {
        m_alive = false;
    }
}

void FruitHalf::render(Renderer& renderer) {
    const glm::vec2 center{m_body.position.x, m_body.position.y}; // Convierte la posición de la mitad de fruta a un vector 2D de GLM para usarlo en las transformaciones de renderizado.
    const std::vector<glm::vec2> shell = makeHalfShape(m_meshId, 1.0f); // Genera la silueta de la cáscara de la mitad de fruta en coordenadas locales, utilizando la función `makeHalfShape` con el ID de malla correspondiente y una escala de 1.0 para representar la cáscara completa.
    const std::vector<glm::vec2> flesh = makeHalfShape(m_meshId, kFleshScale); // Genera la silueta de la pulpa de la mitad de fruta en coordenadas locales, utilizando la función `makeHalfShape` con el ID de malla correspondiente y una escala definida por `kFleshScale` (0.82) para representar la pulpa más pequeña dentro de la cáscara.

    renderer.drawPolygon(shell, center, m_angle, m_radius, m_shellColor); // Dibuja la cáscara de la mitad de fruta en la pantalla utilizando el `Renderer`, pasando la silueta de la cáscara, el centro de la mitad, el ángulo de rotación, el radio y el color de la cáscara para renderizar correctamente la geometría de la cáscara en su posición y orientación actuales.
    renderer.drawPolygon(flesh, center, m_angle, m_radius, m_fleshColor);
}

bool FruitHalf::hasFallenOffScreen() const {
    return m_body.velocity.y < 0.0f
        && m_body.position.y + m_radius < -kKillMargin;
}
