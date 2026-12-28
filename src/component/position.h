#ifndef OOD_ECS_POSITION_H
#define OOD_ECS_POSITION_H

#include <utility>

class Position
{
public:
    Position(const double x, const double y)
        : m_x(x), m_y(y)
    {
    }

    void SetPosition(const std::pair<double, double>& pos) {
        m_x = pos.first;
        m_y = pos.second;
    }

    void MoveX(const double value) {
        m_x += value;
    }

    void MoveY(const double value) {
        m_y += value;
    }

    std::pair<double, double> GetPosition() const {
        return std::make_pair(m_x, m_y);
    }

    double GetX() const {
        return m_x;
    }

    double GetY() const {
        return m_y;
    }

private:
    double m_x;
    double m_y;
};

#endif //OOD_ECS_POSITION_H