#ifndef OOD_ECS_MOVEMENT_H
#define OOD_ECS_MOVEMENT_H

class Movement
{
public:
    Movement(const double normalSpeed, const double energyPerMeter)
        : m_normalSpeed(normalSpeed), m_energyPerMeter(energyPerMeter)
    {
    }

    double GetNormalSpeed() const {
        return m_normalSpeed;
    }


    double GetEnergyPerMeter() const {
        return m_energyPerMeter;
    }

private:
    double m_normalSpeed;
    double m_energyPerMeter;
};

#endif //OOD_ECS_MOVEMENT_H
