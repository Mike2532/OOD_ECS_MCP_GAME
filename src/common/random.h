#ifndef OOD_ECS_RANDOM_H
#define OOD_ECS_RANDOM_H

#include <random>

inline double RandomUnit(std::mt19937& generator) {
    return static_cast<double>(generator()) / (static_cast<double>(generator.max()) + 1);
}

#endif //OOD_ECS_RANDOM_H
