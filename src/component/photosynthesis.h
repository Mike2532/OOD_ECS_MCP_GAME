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


private:
    double m_energyPerSecond;
};

#endif //OOD_ECS_PHOTOSYNTHESIS_H
