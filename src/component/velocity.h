#ifndef OOD_ECS_VELOCITY_H
#define OOD_ECS_VELOCITY_H

#include <algorithm>
#include <limits>
#include <stdexcept>

class Velocity
{
public:
    explicit Velocity(const double velocity = 0)
        : m_velocity(velocity)
    {
    }

    double GetVelocity() const {
        return m_velocity;
    }

    void VelocityUp(const double value) {
        if (value < 0) {
            throw std::invalid_argument("VelocityUp value must be positive");
        }
        m_velocity += value;
    }

    void VelocityDown(const double value) {
        if (value > 0) {
            throw std::invalid_argument("VelocityDown value must be negative");
        }
        if (abs(value) - m_velocity > std::numeric_limits<double>::epsilon()) {
            throw std::invalid_argument("velocity can not be negative");
        }
        m_velocity = std::max(0.0, m_velocity + value);
    }

    void Multiply(const double factor) {
        m_velocity *= factor;
    }

private:
    double m_velocity;
};

#endif //OOD_ECS_VELOCITY_H
