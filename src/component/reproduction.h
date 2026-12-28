#ifndef OOD_ECS_REPRODUCTION_H
#define OOD_ECS_REPRODUCTION_H

#include <algorithm>
#include <cmath>
#include <limits>
#include "../common/time.h"

enum class ReproductionMethod{Division, Reproduction};

class Reproduction
{
public:
    Reproduction(const double energyThreshold, const Time interval, const unsigned maxOffspringCount,
        const double energyPerOffspring, const double spawnRadius, const ReproductionMethod method
    ) : m_energyThreshold(energyThreshold), m_interval(interval), m_maxOffspringCount(maxOffspringCount),
        m_energyPerOffspring(energyPerOffspring), m_spawnRadius(spawnRadius), m_method(method)
    {
    }

    double GetEnergyThreshold() const {
        return m_energyThreshold;
    }

    Time GetInterval() const {
        return m_interval;
    }

    unsigned GetMaxOffspringCount() const {
        return m_maxOffspringCount;
    }

    double GetEnergyPerOffspring() const {
        return m_energyPerOffspring;
    }

    double GetSpawnRadius() const {
        return m_spawnRadius;
    }

    ReproductionMethod GetMethod() const {
        return m_method;
    }

    void AdvanceTime(const Time dt) {
        m_elapsedTime += dt;
    }

    Time GetElapsedTime() const {
        return m_elapsedTime;
    }

    bool IsIntervalPassed() const {
        return m_elapsedTime >= m_interval;
    }

    void ResetTimer() {
        m_elapsedTime = Time{0};
    }

    void Multiply(const double factor) {
        m_energyThreshold *= factor;
        m_interval *= factor;
        const auto count = std::round(m_maxOffspringCount * factor);
        m_maxOffspringCount = static_cast<unsigned>(std::min<double>(count, std::numeric_limits<unsigned>::max()));
        m_energyPerOffspring *= factor;
        m_spawnRadius *= factor;
    }

private:
    double m_energyThreshold;
    Time m_interval;
    unsigned m_maxOffspringCount;
    double m_energyPerOffspring;
    double m_spawnRadius;
    ReproductionMethod m_method;
    Time m_elapsedTime{0};
};

#endif //OOD_ECS_REPRODUCTION_H
