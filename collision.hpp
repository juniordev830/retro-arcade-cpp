#ifndef RETRO_ARCADE_COLLISION_HPP
#define RETRO_ARCADE_COLLISION_HPP

#include "core.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

// Axis-aligned bounds described by a center point and half-extents.
struct AABB2 {
    Vector2 center;
    Vector2 halfExtents;

    AABB2(Vector2 center, Vector2 halfExtents)
        : center(center), halfExtents(halfExtents) {
        if (!std::isfinite(center.x) || !std::isfinite(center.y)) {
            throw std::invalid_argument("collision center must be finite");
        }
        if (!std::isfinite(halfExtents.x) || !std::isfinite(halfExtents.y) ||
            halfExtents.x < 0.0F || halfExtents.y < 0.0F) {
            throw std::invalid_argument(
                "collision half-extents must be finite and non-negative");
        }
    }

    // Touching edges count as contact.
    bool intersects(const AABB2& other) const noexcept {
        const double dx = std::abs(
            static_cast<double>(center.x) - static_cast<double>(other.center.x));
        const double dy = std::abs(
            static_cast<double>(center.y) - static_cast<double>(other.center.y));
        const double reachX = static_cast<double>(halfExtents.x) +
                              static_cast<double>(other.halfExtents.x);
        const double reachY = static_cast<double>(halfExtents.y) +
                              static_cast<double>(other.halfExtents.y);
        return dx <= reachX && dy <= reachY;
    }

    bool contains(const Vector2& point) const noexcept {
        const double dx = std::abs(
            static_cast<double>(center.x) - static_cast<double>(point.x));
        const double dy = std::abs(
            static_cast<double>(center.y) - static_cast<double>(point.y));
        return dx <= static_cast<double>(halfExtents.x) &&
               dy <= static_cast<double>(halfExtents.y);
    }
};


struct ContactWindow {
    double enter;
    double leave;
};

// Inclusive contact window in [0, 1] for two moving arcade tiles.
inline std::optional<ContactWindow> sweptContactWindow(
        const AABB2& moving, const Vector2& displacement,
        const AABB2& target, const Vector2& targetDisplacement) {
    if (!std::isfinite(displacement.x) || !std::isfinite(displacement.y) ||
        !std::isfinite(targetDisplacement.x) || !std::isfinite(targetDisplacement.y)) {
        throw std::invalid_argument("displacement must be finite");
    }
    // Members are public, so a caller may have modified either box.
    const AABB2 first(moving.center, moving.halfExtents);
    const AABB2 second(target.center, target.halfExtents);

    double enter = 0.0;
    double leave = 1.0;
    const auto clipAxis = [&](double center, double fixedCenter,
                              double reach, double delta) {
        // Overlap requires the center difference to stay between ±reach.
        const double relative = center - fixedCenter;
        if (delta == 0.0) {
            return std::abs(relative) <= reach;
        }
        double near = (-reach - relative) / delta;
        double far = (reach - relative) / delta;
        if (near > far) {
            std::swap(near, far);
        }
        enter = std::max(enter, near);
        leave = std::min(leave, far);
        return enter <= leave;
    };
    // Subtract in double so equal-and-opposite float steps cannot overflow.
    const double relativeX = static_cast<double>(displacement.x) - targetDisplacement.x;
    const double relativeY = static_cast<double>(displacement.y) - targetDisplacement.y;
    if (!clipAxis(first.center.x, second.center.x,
                  static_cast<double>(first.halfExtents.x) + second.halfExtents.x,
                  relativeX) ||
        !clipAxis(first.center.y, second.center.y,
                  static_cast<double>(first.halfExtents.y) + second.halfExtents.y,
                  relativeY)) {
        return std::nullopt;
    }
    return ContactWindow{enter, leave};
}

inline std::optional<ContactWindow> sweptContactWindow(
        const AABB2& moving, const Vector2& displacement, const AABB2& target) {
    return sweptContactWindow(moving, displacement, target, Vector2{});
}

// Preserve the original first-contact query on the same calculation.
inline std::optional<double> sweptContact(const AABB2& moving,
                                         const Vector2& displacement,
                                         const AABB2& target,
                                         const Vector2& targetDisplacement) {
    const auto window = sweptContactWindow(moving, displacement, target, targetDisplacement);
    return window ? std::optional<double>{window->enter} : std::nullopt;
}

// The three-argument API still treats the target as fixed.
inline std::optional<double> sweptContact(const AABB2& moving,
                                         const Vector2& displacement,
                                         const AABB2& target) {
    return sweptContact(moving, displacement, target, Vector2{});
}

#endif
