#ifndef OOD_ECS_SPATIALGRID_H
#define OOD_ECS_SPATIALGRID_H

#include <cmath>
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../component/position.h"
#include "../entitity/entity.h"

class SpatialGrid
{
public:
    explicit SpatialGrid(const int blockSize)
        : m_blockSize(blockSize)
    {
        if (blockSize <= 0) {
            throw std::invalid_argument("Block size must be positive");
        }
    }

    void AddEntity(const Entity entity, const Position& position) {
        m_blocks[GetBlock(position)].push_back(entity);
    }

    void Clear() {
        m_blocks.clear();
    }

    void RemoveEntity(const Entity entity, const Position& position) {
        const auto it = m_blocks.find(GetBlock(position));
        if (it == m_blocks.end()) {
            return;
        }
        std::erase(it->second, entity);
        if (it->second.empty()) {
            m_blocks.erase(it);
        }
    }

    void MoveEntity(const Entity entity, const Position& oldPosition, const Position& newPosition) {
        if (GetBlock(oldPosition) == GetBlock(newPosition)) {
            return;
        }
        AddEntity(entity, newPosition);
        RemoveEntity(entity, oldPosition);
    }

    std::vector<Entity> FindCandidates(const Position& center, const double radius) const {
        if (radius < 0) {
            throw std::invalid_argument("Search radius must be non-negative");
        }

        const auto [minX, minY] = GetBlock(Position(center.GetX() - radius, center.GetY() - radius));
        const auto [maxX, maxY] = GetBlock(Position(center.GetX() + radius, center.GetY() + radius));
        std::vector<Entity> entities;

        if (const auto blockCount = (static_cast<double>(maxX) - minX + 1) * (static_cast<double>(maxY) - minY + 1); blockCount > m_blocks.size()) {
            for (const auto& [block, contents] : m_blocks) {
                if (block.first >= minX && block.first <= maxX && block.second >= minY && block.second <= maxY) {
                    entities.insert(entities.end(), contents.begin(), contents.end());
                }
            }
            return entities;
        }

        for (auto x = minX; x <= maxX; ++x) {
            for (auto y = minY; y <= maxY; ++y) {
                const auto it = m_blocks.find({x, y});
                if (it == m_blocks.end()) {
                    continue;
                }
                entities.insert(entities.end(), it->second.begin(), it->second.end());
            }
        }

        return entities;
    }

private:
    struct BlockHash
    {
        std::size_t operator()(const std::pair<int, int>& block) const {
            const auto first = std::hash<int>{}(block.first);
            const auto second = std::hash<int>{}(block.second);
            return first ^ (second + 0x9e3779b9 + (first << 6) + (first >> 2));
        }
    };

    int m_blockSize;
    std::unordered_map<std::pair<int, int>, std::vector<Entity>, BlockHash> m_blocks;

    std::pair<int, int> GetBlock(const Position& position) const {
        const auto x = std::floor(position.GetX() / m_blockSize);
        const auto y = std::floor(position.GetY() / m_blockSize);
        return {static_cast<int>(x), static_cast<int>(y)};
    }
};

#endif //OOD_ECS_SPATIALGRID_H
