#ifndef OOD_ECS_METABOLISM_H
#define OOD_ECS_METABOLISM_H

class Metabolism
{
public:
    explicit Metabolism(const double energyPerSecond)
        : m_energyPerSecond(energyPerSecond)
    {
    }

    double GetEnergyPerSecond() const {
        return m_energyPerSecond;
    }

    void Multiply(const double factor) {
        m_energyPerSecond *= factor;
    }

private:
    double m_energyPerSecond;
};

#endif //OOD_ECS_METABOLISM_H
