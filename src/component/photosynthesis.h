#ifndef OOD_ECS_PHOTOSYNTHESIS_H
#define OOD_ECS_PHOTOSYNTHESIS_H

class Photosynthesis
{
public:
    explicit Photosynthesis(const double energyPerSecond)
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

#endif //OOD_ECS_PHOTOSYNTHESIS_H
