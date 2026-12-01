#include "Spawner.h"

#include <algorithm>
#include <chrono>
#include <cmath>

/**
 * @file Spawner.cpp
 * @brief Implementación de la generación aleatoria de frutas.
 */

namespace {

/// Intervalo entre lanzamientos, en segundos.
constexpr float kMinSpawnInterval = 0.55f;
constexpr float kMaxSpawnInterval = 1.15f;

/// Radio de la fruta como fracción de la altura de la pantalla.
constexpr float kMinRadiusFactor = 0.035f;
constexpr float kMaxRadiusFactor = 0.065f;

/// Altura máxima del vuelo como fracción de la altura de la pantalla.
constexpr float kMinApexFactor = 0.45f;
constexpr float kMaxApexFactor = 0.80f;

/// Velocidad horizontal máxima como fracción del ancho de la pantalla.
constexpr float kMaxHorizontalSpeedFactor = 0.10f;

/// Velocidad angular aleatoria, en radianes/segundo.
constexpr float kMinAngularSpeed = 1.5f;
constexpr float kMaxAngularSpeed = 3.0f;

/// Bombas: lanzamientos de gracia antes de la primera y probabilidad después.
constexpr int kBombGraceSpawns = 4;
constexpr float kBombChance = 0.16f;
constexpr float kBombChanceLate = 0.28f;

/// Dificultad progresiva (Sprint 5): el juego aumenta de dificultad con los lanzamientos.
constexpr int kDifficultyRampSpawns = 30;
constexpr float kMinSpawnIntervalLate = 0.32f;
constexpr float kMaxSpawnIntervalLate = 0.80f;
constexpr float kMaxHorizontalSpeedFactorLate = 0.14f;

/// Las bombas son un poco más grandes para que se distingan a simple vista.
constexpr float kBombRadiusBonus = 1.08f;

/// La fruta nace en la franja central de la pantalla (20 %–80 % del ancho).
constexpr float kSpawnXMinFactor = 0.20f;
constexpr float kSpawnXMaxFactor = 0.80f;

/**
 * @brief Calcula la velocidad inicial necesaria para alcanzar una altura dada.
 * @param apex Altura máxima sobre el punto de lanzamiento, en píxeles.
 * @return Velocidad vertical en píxeles/segundo.
 *
 * De la conservación de energía, v² = 2·g·h, con g = -Physics2D::kGravity.y.
 */
float launchSpeedForApex(float apex) {
    const float gravity = -Physics2D::kGravity.y;
    return std::sqrt(2.0f * gravity * apex); // Calcula la velocidad inicial necesaria para alcanzar una altura máxima `apex` utilizando la fórmula de conservación de energía, donde la velocidad al alcanzar el punto más alto es cero y se relaciona con la aceleración debida a la gravedad `gravity`.
}

}  // namespace

Spawner::Spawner(float screenWidth, float screenHeight)
    : m_screenWidth(screenWidth), m_screenHeight(screenHeight) {
    const auto seed = static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()); // Genera una semilla basada en el tiempo actual para inicializar el generador de números aleatorios `m_rng`, asegurando que cada ejecución del programa produzca una secuencia diferente de números aleatorios.
    m_rng.seed(seed);
}

std::unique_ptr<Fruit> Spawner::trySpawn(float dt) {
    m_timeUntilSpawn -= dt;
    if (m_timeUntilSpawn > 0.0f) {
        return nullptr;
    }

    // La dificultad recorta el intervalo y aumenta la velocidad horizontal.
    const float level = difficulty();
    const float minInterval = kMinSpawnInterval
        + (kMinSpawnIntervalLate - kMinSpawnInterval) * level; // Calcula el intervalo mínimo de tiempo entre lanzamientos de frutas en función del nivel de dificultad actual, interpolando linealmente entre `kMinSpawnInterval` y `kMinSpawnIntervalLate` según el valor de `level`, que representa la progresión de la dificultad del juego.
    const float maxInterval = kMaxSpawnInterval
        + (kMaxSpawnIntervalLate - kMaxSpawnInterval) * level; // Calcula el intervalo máximo de tiempo entre lanzamientos de frutas en función del nivel de dificultad actual, interpolando linealmente entre `kMaxSpawnInterval` y `kMaxSpawnIntervalLate` según el valor de `level`, que representa la progresión de la dificultad del juego.
    m_timeUntilSpawn = randomFloat(minInterval, maxInterval);
    return spawnFruit();
}

std::unique_ptr<Fruit> Spawner::spawnFruit() {
    const bool bomb = shouldSpawnBomb();
    ++m_spawned;

    float radius = randomFloat(m_screenHeight * kMinRadiusFactor,
                               m_screenHeight * kMaxRadiusFactor); // Calcula un radio aleatorio para la fruta como una fracción de la altura de la pantalla, interpolando entre `kMinRadiusFactor` y `kMaxRadiusFactor` para determinar el tamaño de la fruta que se va a generar.
    if (bomb) {
        radius *= kBombRadiusBonus;
    }

    // Nace justo por debajo del borde inferior.
    const Vector2D<float> position{
        randomFloat(m_screenWidth * kSpawnXMinFactor, m_screenWidth * kSpawnXMaxFactor),
        -radius,
    };

    const float apex = randomFloat(m_screenHeight * kMinApexFactor,
                                   m_screenHeight * kMaxApexFactor); // Calcula una altura máxima aleatoria (apex) para el vuelo de la fruta como una fracción de la altura de la pantalla, interpolando entre `kMinApexFactor` y `kMaxApexFactor` para determinar qué tan alto debe llegar la fruta antes de comenzar a caer.
    const float maxHorizontalSpeed = kMaxHorizontalSpeedFactor
        + (kMaxHorizontalSpeedFactorLate - kMaxHorizontalSpeedFactor) * difficulty();
    const Vector2D<float> velocity{
        randomFloat(-m_screenWidth * maxHorizontalSpeed,
                     m_screenWidth * maxHorizontalSpeed), // Calcula una velocidad horizontal aleatoria para la fruta, interpolando entre un valor negativo y positivo basado en el ancho de la pantalla y la velocidad horizontal máxima determinada por la dificultad actual, lo que permite que la fruta se mueva hacia la izquierda o derecha al ser lanzada.
        launchSpeedForApex(apex),
    };

    const float angularVelocity = randomFloat(kMinAngularSpeed, kMaxAngularSpeed); // Calcula una velocidad angular aleatoria para la fruta, interpolando entre `kMinAngularSpeed` y `kMaxAngularSpeed` para determinar qué tan rápido debe girar la fruta mientras está en el aire.
    const FruitMeshId meshId = bomb ? FruitMeshId::kBomb : randomFruitKind();

    return std::make_unique<Fruit>(position, velocity, radius, angularVelocity, meshId); // Crea y devuelve un puntero único a una nueva instancia de `Fruit`, pasando la posición inicial, velocidad, radio, velocidad angular y el ID de malla correspondiente (ya sea una bomba o un tipo de fruta aleatorio) para inicializar correctamente la fruta que se va a generar en el juego.
}

bool Spawner::shouldSpawnBomb() {
    if (m_spawned < kBombGraceSpawns) {
        return false;
    }
    const float chance = kBombChance + (kBombChanceLate - kBombChance) * difficulty();
    return randomFloat(0.0f, 1.0f) < chance; // Determina si se debe generar una bomba en lugar de una fruta normal, calculando una probabilidad basada en la dificultad actual del juego y comparándola con un número aleatorio entre 0.0 y 1.0. Si el número aleatorio es menor que la probabilidad calculada, se decide generar una bomba.
}

float Spawner::difficulty() const {
    const float progress = static_cast<float>(m_spawned)
        / static_cast<float>(kDifficultyRampSpawns);
    return std::min(1.0f, progress); // Calcula el nivel de dificultad actual del juego en función de la cantidad de frutas generadas hasta el momento, normalizando el progreso entre 0.0 y 1.0 según `kDifficultyRampSpawns`, asegurándose de que el valor máximo de dificultad no exceda 1.0.
}

float Spawner::randomFloat(float min, float max) {
    std::uniform_real_distribution<float> distribution(min, max);
    return distribution(m_rng); // Genera un número flotante aleatorio dentro del rango especificado [min, max) utilizando una distribución uniforme y el generador de números aleatorios `m_rng`, asegurando que cada valor dentro del rango tenga la misma probabilidad de ser elegido.
}

FruitMeshId Spawner::randomFruitKind() {
    // Lista explícita de frutas: no depende del orden interno del enum.
    static constexpr FruitMeshId kKinds[] = {
        FruitMeshId::kMelon,
        FruitMeshId::kApple,
        FruitMeshId::kOrange,
        FruitMeshId::kLemon,
        FruitMeshId::kBanana,
    }; // Define una lista explícita de tipos de frutas disponibles para generar, asegurando que la selección aleatoria de frutas no dependa del orden interno del enum y permitiendo un control más claro sobre qué tipos de frutas pueden aparecer en el juego.
    constexpr int kCount = static_cast<int>(sizeof(kKinds) / sizeof(kKinds[0]));
    std::uniform_int_distribution<int> distribution(0, kCount - 1);
    return kKinds[distribution(m_rng)]; // Devuelve un tipo de fruta aleatorio de la lista `kKinds`, utilizando una distribución uniforme para seleccionar un índice válido dentro del rango de la lista, asegurando que cada tipo de fruta tenga la misma probabilidad de ser elegido.
}
