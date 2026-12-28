#ifndef OOD_ECS_DIET_H
#define OOD_ECS_DIET_H

#include <set>
#include <utility>
#include "foodtype.h"

class Diet
{
public:
    Diet(std::set<FoodType> foodTypes, const double detectionRadius, const double eatingRadius, const double energyPerSecond)
        : m_foodTypes(std::move(foodTypes)),
        m_detectionRadius(detectionRadius),
        m_eatingRadius(eatingRadius),
        m_energyPerSecond(energyPerSecond)
    {
    }

    bool CanEat(const FoodType foodType) const {
        return m_foodTypes.contains(foodType);
    }

    double GetDetectionRadius() const {
        return m_detectionRadius;
    }

    double GetEatingRadius() const {
        return m_eatingRadius;
    }

    double GetEnergyPerSecond() const {
        return m_energyPerSecond;
    }

    void Multiply(const double factor) {
        m_detectionRadius *= factor;
        m_eatingRadius *= factor;
        m_energyPerSecond *= factor;
    }

private:
    std::set<FoodType> m_foodTypes;
    double m_detectionRadius;
    double m_eatingRadius;
    double m_energyPerSecond;
};

#endif //OOD_ECS_DIET_H
