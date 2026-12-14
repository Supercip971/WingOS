#pragma once

#include <libc/math.h>

#include "libcore/logic.hpp"

namespace wgfx
{
class Vec2
{
public:
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;

    constexpr Vec2(float _x, float _y) : x(_x), y(_y) {}

    constexpr Vec2 operator+(const Vec2 &other) const
    {
        return Vec2(x + other.x, y + other.y);
    }

    constexpr Vec2 operator-(const Vec2 &other) const
    {
        return Vec2(x - other.x, y - other.y);
    }

    constexpr Vec2 operator*(float scalar) const
    {
        return Vec2(x * scalar, y * scalar);
    }

    constexpr Vec2 operator/(float scalar) const
    {
        return Vec2(x / scalar, y / scalar);
    }

    constexpr bool operator==(const Vec2 &other) const
    {
        return x == other.x && y == other.y;
    }

    constexpr bool operator!=(const Vec2 &other) const
    {
        return x != other.x || y != other.y;
    }

    constexpr Vec2 &operator+=(const Vec2 &other)
    {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2 &operator-=(const Vec2 &other)
    {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2 &operator*=(float scalar)
    {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    constexpr Vec2 &operator/=(float scalar)
    {
        x /= scalar;
        y /= scalar;
        return *this;
    }

    constexpr float squared_length() const
    {
        return x * x + y * y;
    }

    // NOLINTBEGIN
    constexpr Vec2 rounded(float factor) const
    {
        return Vec2(
            roundf(x * factor) / factor, roundf(y * factor) / factor);
    }

    // NOLINTEND

    constexpr bool nearlyEqual(const Vec2 &other) const
    {
        return fc::abs(x - other.x) < 0.1f && fc::abs(y - other.y) < 0.1f;
    }
};
} // namespace wgfx
