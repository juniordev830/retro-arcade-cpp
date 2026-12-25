#ifndef RETRO_ARCADE_CORE_HPP
#define RETRO_ARCADE_CORE_HPP

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

struct Vector2 {
    float x;
    float y;

    Vector2(float x = 0.0F, float y = 0.0F) : x(x), y(y) {}

    Vector2 operator+(const Vector2& other) const {
        return Vector2(x + other.x, y + other.y);
    }

    Vector2 operator-(const Vector2& other) const {
        return Vector2(x - other.x, y - other.y);
    }

    float magnitude() const {
        return std::hypot(x, y);
    }

    Vector2 normalized() const {
        if (!std::isfinite(x) || !std::isfinite(y)) {
            throw std::invalid_argument("vector components must be finite");
        }
        const double length = std::hypot(static_cast<double>(x), static_cast<double>(y));
        if (length == 0.0) return Vector2();
        return Vector2(static_cast<float>(x / length), static_cast<float>(y / length));
    }

    float distanceTo(const Vector2& other) const {
        return (*this - other).magnitude();
    }
};

class Entity {
public:
    std::string name;
    Vector2 position;
    Vector2 velocity;

    Entity(std::string name, float x, float y)
        : name(std::move(name)), position(x, y), velocity(0.0F, 0.0F) {}

    void update(float deltaTime) {
        if (!std::isfinite(deltaTime) || deltaTime < 0.0F) {
            throw std::invalid_argument("deltaTime must be finite and non-negative");
        }
        if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
            !std::isfinite(velocity.x) || !std::isfinite(velocity.y)) {
            throw std::invalid_argument("position and velocity must be finite");
        }

        const double nextX = static_cast<double>(position.x) +
                             static_cast<double>(velocity.x) * deltaTime;
        const double nextY = static_cast<double>(position.y) +
                             static_cast<double>(velocity.y) * deltaTime;
        constexpr double limit = std::numeric_limits<float>::max();
        if (std::abs(nextX) > limit || std::abs(nextY) > limit) {
            throw std::overflow_error("entity position overflowed");
        }
        position = Vector2(static_cast<float>(nextX), static_cast<float>(nextY));
    }
};

#endif
