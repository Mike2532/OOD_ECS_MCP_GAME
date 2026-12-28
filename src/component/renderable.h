#ifndef OOD_ECS_RENDERABLE_H
#define OOD_ECS_RENDERABLE_H

#include <cstdint>

enum class RenderShape
{
    Circle,
    Square,
    Triangle
};

struct RenderColor
{
    std::uint8_t red;
    std::uint8_t green;
    std::uint8_t blue;
    std::uint8_t alpha = 255;
};

class Renderable
{
public:
    Renderable(const RenderShape shape, const double size, const RenderColor color)
        : m_shape(shape), m_size(size), m_color(color)
    {
    }

    RenderShape GetShape() const {
        return m_shape;
    }

    double GetSize() const {
        return m_size;
    }

    RenderColor GetColor() const {
        return m_color;
    }

private:
    RenderShape m_shape;
    double m_size;
    RenderColor m_color;
};

#endif //OOD_ECS_RENDERABLE_H
