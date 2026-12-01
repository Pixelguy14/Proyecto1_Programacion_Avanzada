#include "Blade.h"

#include "core/Input.h"
#include "graphics/Renderer.h"
#include "math/Collision.h"

#include <algorithm>
#include <vector>

/**
 * @file Blade.cpp
 * @brief Implementación del historial y la estela de la espada.
 */

namespace {

/// Máximo de puntos guardados: suficiente para una estela fluida y barata.
constexpr std::size_t kMaxPoints = 24;

/// Tiempo de vida de un punto, en segundos.
constexpr float kPointLifetime = 0.18f;

/// Distancia mínima entre puntos para no acumular posiciones repetidas.
constexpr float kMinDistance = 2.0f;

/// Grosor de la estela en los extremos (antiguo → reciente), en píxeles.
constexpr float kMinWidth = 2.5f;
constexpr float kMaxWidth = 14.0f;

/// Color de la estela (azul hielo semitransparente).
const glm::vec4 kTrailColor{0.80f, 0.92f, 1.0f, 0.95f};

/// Punta de la espada, visible incluso cuando el mouse está quieto.
constexpr float kTipRadius = 5.0f;
const glm::vec3 kTipColor{0.95f, 0.98f, 1.0f};

}  // namespace

Blade::Blade(const Input& input) : m_input(input) {}

/**
 * @brief Envejece la estela y añade la posición actual si hubo movimiento.
 * @param dt Delta time en segundos.
 */
void Blade::update(float dt) {
    for (auto& point : m_trail) {
        point.age += dt;
    }

    while (!m_trail.empty() && m_trail.front().age > kPointLifetime) {
        m_trail.pop_front(); // Elimina los puntos más antiguos que han superado su tiempo de vida.
    }

    const Vector2D<float> current = m_input.mousePosition();
    const bool hasMoved = m_trail.empty()
        || current.distanceTo(m_trail.back().position) >= kMinDistance; // Verifica si el mouse se ha movido lo suficiente desde el último punto registrado para agregar uno nuevo.

    if (hasMoved) {
        m_trail.push_back(TrailPoint{current, 0.0f});
        while (m_trail.size() > kMaxPoints) {
            m_trail.pop_front(); // Elimina los puntos más antiguos si se supera el límite máximo de puntos en la estela.
        }
    }

    rebuildSegments();
}

void Blade::rebuildSegments() {
    m_segments.clear();
    if (m_trail.size() < 2) {
        return;
    }

    m_segments.reserve(m_trail.size() - 1);

    // Del más reciente al más antiguo: el segmento (n-2, n-1) va primero.
    for (std::size_t i = m_trail.size(); i-- > 1;) {
        m_segments.push_back(Collision::Segment{ // Agrega un segmento a la lista de segmentos, representando el recorrido de la espada entre dos puntos consecutivos del historial.
            m_trail[i - 1].position,
            m_trail[i].position,
        });
    }
}

Blade::CutResult Blade::cutAt(const Vector2D<float>& center, float radius) const {
    const Collision::SegmentHit hit = Collision::firstSegmentHit(
        m_segments.data(), m_segments.size(), center, radius); // Llama a la función `firstSegmentHit` para determinar si alguno de los segmentos de la estela corta el círculo definido por el centro y el radio proporcionados. Devuelve un objeto `SegmentHit` que indica si hubo un corte y el índice del segmento que lo produjo.

    if (!hit.hit) {
        return {};
    }

    const Collision::Segment& segment = m_segments[hit.index];
    return CutResult{true, (segment.end - segment.start).normalized()};
}

void Blade::render(Renderer& renderer) {
    std::vector<Renderer::TrailPoint> trailPoints;
    trailPoints.reserve(m_trail.size());

    for (const auto& point : m_trail) {
        // 1 = recién creado, 0 = a punto de desaparecer.
        const float freshness = std::clamp(1.0f - point.age / kPointLifetime, 0.0f, 1.0f); // Calcula la frescura del punto en función de su edad, normalizando el valor entre 0 y 1 para determinar qué tan reciente es el punto en la estela.
        const float width = kMinWidth + (kMaxWidth - kMinWidth) * freshness; // Calcula el grosor de la estela en función de la frescura del punto, interpolando entre el grosor mínimo y máximo definido.

        trailPoints.push_back(Renderer::TrailPoint{ // Agrega un punto a la lista de puntos de la estela que se va a renderizar, incluyendo su posición, grosor y frescura.
            glm::vec2{point.position.x, point.position.y},
            width,
            freshness,
        });
    }

    renderer.drawTrail(trailPoints, kTrailColor);

    const Vector2D<float> mouse = m_input.mousePosition(); // Obtiene la posición actual del mouse para dibujar la punta de la espada en esa ubicación.
    renderer.drawCircle(glm::vec2{mouse.x, mouse.y}, kTipRadius, kTipColor);
}
