#include "GameSession.h"

#include "core/AssetManager.h"
#include "entities/Fruit.h"
#include "entities/FruitHalf.h"
#include "graphics/Renderer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>

/**
 * @file GameSession.cpp
 * @brief Implementación de las reglas y el bucle interno de una partida.
 */

namespace {

/// Vidas con las que arranca cada partida.
constexpr int kStartingLives = 3;

/// Presupuesto máximo de partículas simultáneas (jugo + chispas).
constexpr std::size_t kMaxParticles = 500;

/// Margen extra del radio de corte para que el tajo sea más indulgente.
constexpr float kCutRadiusFactor = 1.15f;

/// Volúmenes base de los efectos (el motor aplica además el volumen maestro).
constexpr float kSliceVolume = 0.55f;
constexpr float kBombVolume = 0.90f;
constexpr float kMissVolume = 0.55f;
constexpr float kGameOverVolume = 0.75f;

/// Ráfaga de jugo al cortar una fruta.
// El jugo se genera en todas direcciones, con velocidad y tamaño aleatorios.
constexpr int kJuiceParticles = 14;
constexpr float kJuiceSpeedMin = 90.0f;
constexpr float kJuiceSpeedMax = 360.0f;
constexpr float kJuiceRadiusMinFactor = 0.06f;
constexpr float kJuiceRadiusMaxFactor = 0.18f;
constexpr float kJuiceLifeMin = 0.30f;
constexpr float kJuiceLifeMax = 0.75f;
constexpr float kJuiceGravityScale = 0.85f;
constexpr float kJuiceDrag = 0.8f;

/// Explosión al cortar una bomba.
// El efecto es más grande y más rápido que el jugo, con chispas y humo.
constexpr int kExplosionParticles = 24;
constexpr float kExplosionSpeedMin = 220.0f;
constexpr float kExplosionSpeedMax = 680.0f;
constexpr float kExplosionRadiusMinFactor = 0.05f;
constexpr float kExplosionRadiusMaxFactor = 0.20f;
constexpr float kExplosionLifeMin = 0.25f;
constexpr float kExplosionLifeMax = 0.60f;
constexpr float kExplosionGravityScale = 0.45f;
constexpr float kExplosionDrag = 1.6f;
const glm::vec3 kSparkColor{1.00f, 0.62f, 0.15f};
const glm::vec3 kSmokeColor{0.28f, 0.27f, 0.30f};

/// Una vuelta completa, para repartir las partículas en todas las direcciones.
constexpr float kTwoPi = 6.28318530718f;

}  // namespace

GameSession::GameSession(const Input& input, float screenWidth, float screenHeight,
                         AssetManager& assets)
    : m_width(screenWidth),
      m_height(screenHeight),
      m_spawner(screenWidth, screenHeight),
      m_blade(input),
      m_assets(assets) { // Inicializa la sesión de juego con el ancho y alto de la pantalla, el generador de frutas, la espada controlada por el jugador y el administrador de recursos, preparando la partida para su ejecución.
    m_objects.reserve(64);
    m_particles.reserve(256);

    const auto seed = static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    m_rng.seed(seed);
}

// Reinicia la sesión de juego a su estado inicial.
void GameSession::reset() {
    m_objects.clear();
    m_particles.clear();
    m_score = 0;
    m_lives = kStartingLives;
    m_gameOver = false;
    m_bombExploded = false;
    m_blade.clearTrail();
    m_spawner = Spawner(m_width, m_height);
}

// Actualiza la sesión de juego, generando frutas, moviendo objetos y procesando cortes.
void GameSession::update(float dt) {
    if (m_gameOver) {
        return;
    }

    if (auto fruit = m_spawner.trySpawn(dt)) {
        m_objects.push_back(std::move(fruit));
    }

    for (auto& object : m_objects) {
        object->update(dt);
    }

    m_blade.update(dt);
    updateParticles(dt);
    sliceFruits();

    const int missed = countMissedFruits();
    if (missed > 0) {
        m_lives -= missed;
        m_assets.playSound("sfx_miss", kMissVolume);
    }
    m_lives = std::max(m_lives, 0);

    removeDeadObjects();

    if (m_lives == 0 && !m_gameOver) {
        m_gameOver = true;
        // La explosión de la bomba ya funciona como sonido de derrota.
        if (!m_bombExploded) {
            m_assets.playSound("sfx_gameover", kGameOverVolume);
        }
    }
}

void GameSession::updateEffects(float dt) {
    updateParticles(dt);
}

int GameSession::sliceFruits() {
    GameObjectList halves;
    int sliced = 0;

    for (auto& object : m_objects) { // Itera sobre todos los objetos en la sesión de juego, verificando si son frutas activas y si han sido cortadas por la espada del jugador, generando mitades de fruta y efectos visuales y sonoros según corresponda.
        auto* fruit = dynamic_cast<Fruit*>(object.get());
        if (fruit == nullptr || !fruit->hasFlag(FruitFlag::kActive)) {
            continue;
        }

        const Blade::CutResult cut = m_blade.cutAt(fruit->position(), fruit->radius() * kCutRadiusFactor); // Verifica si la espada ha cortado la fruta, calculando si alguno de los segmentos de la estela de la espada intersecta con el círculo que representa la fruta, considerando un margen adicional en el radio para hacer el corte más indulgente.
        if (!cut.hit) {
            continue;
        }

        if (fruit->hasFlag(FruitFlag::kBomb)) {
            // Cortar una bomba termina la partida: no genera mitades ni puntos.
            fruit->markSliced();
            emitExplosion(fruit->position(), fruit->radius());
            m_assets.playSound("sfx_bomb", kBombVolume);
            m_bombExploded = true;
            m_lives = 0;
            continue;
        }

        auto [first, second] = fruit->slice(cut.direction);
        if (first) {
            halves.push_back(std::move(first));
        }
        if (second) {
            halves.push_back(std::move(second));
        }

        emitJuice(fruit->position(), fruit->fleshColor(), fruit->radius());
        // Pequeña variación de tono para que los cortes no suenen idénticos.
        m_assets.playSound("sfx_slice", kSliceVolume, randomFloat(0.90f, 1.15f));
        ++sliced;
        ++m_score;
    }

    for (auto& half : halves) {
        m_objects.push_back(std::move(half));
    }

    return sliced;
}

int GameSession::countMissedFruits() {
    int missed = 0;

    for (const auto& object : m_objects) {
        const auto* fruit = dynamic_cast<const Fruit*>(object.get());
        if (fruit == nullptr
            || fruit->isAlive()
            || !fruit->hasFlag(FruitFlag::kActive)
            || fruit->hasFlag(FruitFlag::kBomb)) {
            continue;
        }
        ++missed;
    }

    return missed;
}

void GameSession::removeDeadObjects() {
    const auto isDead = [](const std::unique_ptr<GameObject>& object) {
        return !object->isAlive();
    };
    m_objects.erase(std::remove_if(m_objects.begin(), m_objects.end(), isDead),
                    m_objects.end()); // Elimina de la lista de objetos todos aquellos que ya no están vivos, utilizando un predicado que verifica el estado de cada objeto y aplicando `std::remove_if` seguido de `erase` para limpiar la lista de manera eficiente.
}

void GameSession::updateParticles(float dt) {
    for (auto& particle : m_particles) {
        particle->update(dt);
    }
    removeDeadParticles();
}

void GameSession::removeDeadParticles() {
    const auto isDead = [](const std::unique_ptr<Particle>& particle) {
        return !particle->isAlive();
    };
    m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(), isDead),
                      m_particles.end()); // Elimina de la lista de partículas todas aquellas que ya no están vivas, utilizando un predicado que verifica el estado de cada partícula y aplicando `std::remove_if` seguido de `erase` para limpiar la lista de manera eficiente.
}

void GameSession::emitJuice(const Vector2D<float>& origin, const glm::vec3& color,
                            float radius) {
    for (int i = 0; i < kJuiceParticles; ++i) {
        if (m_particles.size() >= kMaxParticles) {
            break;
        }

        const float angle = randomFloat(0.0f, kTwoPi);
        const float speed = randomFloat(kJuiceSpeedMin, kJuiceSpeedMax);
        const Vector2D<float> velocity{
            std::cos(angle) * speed,
            std::sin(angle) * speed,
        }; // Calcula la velocidad inicial de cada partícula de jugo generada al cortar una fruta, eligiendo un ángulo aleatorio entre 0 y 2π y una velocidad aleatoria dentro del rango definido por `kJuiceSpeedMin` y `kJuiceSpeedMax`, y luego descomponiendo esa velocidad en componentes X e Y utilizando funciones trigonométricas para determinar la dirección en la que se moverá la partícula.

        const float particleRadius =
            radius * randomFloat(kJuiceRadiusMinFactor, kJuiceRadiusMaxFactor);
        const float lifetime = randomFloat(kJuiceLifeMin, kJuiceLifeMax);

        // Variación ligera del color para que la ráfaga no sea uniforme.
        const float tint = randomFloat(0.80f, 1.12f);
        const glm::vec3 particleColor{
            std::min(color.r * tint, 1.0f),
            std::min(color.g * tint, 1.0f),
            std::min(color.b * tint, 1.0f),
        }; // Calcula el color de cada partícula de jugo generada al cortar una fruta, aplicando un factor de tinte aleatorio entre 0.80 y 1.12 a cada componente RGB del color base de la fruta, asegurándose de que los valores resultantes no excedan 1.0 para mantenerlos dentro del rango válido de colores, lo que permite que la ráfaga de jugo tenga variaciones sutiles en su apariencia y no se vea uniforme.

        m_particles.push_back(std::make_unique<Particle>(
            origin, velocity, particleRadius, lifetime, particleColor,
            kJuiceGravityScale, kJuiceDrag));
    }
}

void GameSession::emitExplosion(const Vector2D<float>& origin, float radius) {
    for (int i = 0; i < kExplosionParticles; ++i) {
        if (m_particles.size() >= kMaxParticles) {
            break;
        }

        const float angle = randomFloat(0.0f, kTwoPi);
        const float speed = randomFloat(kExplosionSpeedMin, kExplosionSpeedMax);
        const Vector2D<float> velocity{
            std::cos(angle) * speed,
            std::sin(angle) * speed,
        }; // Calcula la velocidad inicial de cada partícula generada al cortar una bomba, eligiendo un ángulo aleatorio entre 0 y 2π y una velocidad aleatoria dentro del rango definido por `kExplosionSpeedMin` y `kExplosionSpeedMax`, y luego descomponiendo esa velocidad en componentes X e Y utilizando funciones trigonométricas para determinar la dirección en la que se moverá la partícula, creando un efecto visual de explosión más grande y rápido que el jugo de fruta.

        const float particleRadius =
            radius * randomFloat(kExplosionRadiusMinFactor, kExplosionRadiusMaxFactor);
        const float lifetime = randomFloat(kExplosionLifeMin, kExplosionLifeMax);

        // Alterna chispas brillantes y humo oscuro.
        const glm::vec3& particleColor = (i % 2 == 0) ? kSparkColor : kSmokeColor;

        m_particles.push_back(std::make_unique<Particle>(
            origin, velocity, particleRadius, lifetime, particleColor,
            kExplosionGravityScale, kExplosionDrag));
    }
}

void GameSession::renderParticles(Renderer& renderer) {
    for (const auto& particle : m_particles) {
        particle->render(renderer);
    }
}

void GameSession::render(Renderer& renderer) {
    // Pasada 3D: frutas con malla low-poly y depth test.
    renderer.begin3D();
    for (const auto& object : m_objects) {
        if (object->uses3D()) {
            object->render(renderer);
        }
    }
    renderer.end3D();

    // Pasada 2D: mitades, jugo, chispas y estela.
    for (const auto& object : m_objects) {
        if (!object->uses3D()) {
            object->render(renderer);
        }
    }

    renderParticles(renderer);
    m_blade.render(renderer);
}

float GameSession::randomFloat(float min, float max) {
    std::uniform_real_distribution<float> distribution(min, max); // Crea una distribución uniforme de números flotantes en el rango [min, max), lo que significa que cada valor dentro de este rango tiene la misma probabilidad de ser elegido.
    return distribution(m_rng);
}
