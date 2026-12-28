#ifndef OOD_ECS_ENERGY_H
#define OOD_ECS_ENERGY_H

#include <algorithm>
#include <stdexcept>

class Energy
{
public:
    explicit Energy(const double maxEnergy)
        : Energy(maxEnergy, maxEnergy)
    {
    }

    Energy(const double maxEnergy, const double energy)
        : m_maxEnergy(maxEnergy), m_currentEnergy(energy)
    {
        if (energy < 0 || energy > maxEnergy) {
            throw std::invalid_argument("Energy must be between zero and maximum energy");
        }
    }

    double GetMaxEnergy() const {
        return m_maxEnergy;
    }

    double GetCurrentEnergy() const {
        return m_currentEnergy;
    }

    void AddEnergy(const double value) {
        if (value < 0) {
            throw std::invalid_argument("Added energy must be non-negative");
        }
        m_currentEnergy = std::min(m_maxEnergy, m_currentEnergy + value);
    }

    void ConsumeEnergy(const double value) {
        if (value < 0) {
            throw std::invalid_argument("Consumed energy must be non-negative");
        }
        m_currentEnergy = std::max(0.0, m_currentEnergy - value);
    }

    void Multiply(const double factor) {
        m_maxEnergy *= factor;
        m_currentEnergy *= factor;
    }

private:
    double m_maxEnergy;
    double m_currentEnergy;
};

#endif //OOD_ECS_ENERGY_H
