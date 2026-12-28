#ifndef OOD_ECS_FLEE_H
#define OOD_ECS_FLEE_H

class Flee
{
public:
    Flee(const double dangerRadius, const double fleeSpeed)
        : m_dangerRadius(dangerRadius), m_fleeSpeed(fleeSpeed)
    {
    }

    double GetDangerRadius() const {
        return m_dangerRadius;
    }

    double GetFleeSpeed() const {
        return m_fleeSpeed;
    }



private:
    double m_dangerRadius;
    double m_fleeSpeed;
};

#endif //OOD_ECS_FLEE_H
