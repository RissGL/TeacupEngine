//
// Created by 30205 on 2026/11/30.
//

#ifndef TEACUPENGINE_VECTOR2_H
#define TEACUPENGINE_VECTOR2_H
#include <cmath>
#include "matht.h"

namespace Teacup
{
    struct vector2;

    inline vector2 operator+(const vector2& lhs, const vector2& rhs);
    inline vector2 operator*(float lhs, const vector2& rhs);

    struct vector2
    {
    public:
        vector2(float x, float y) :x(x), y(y) {}

        vector2(vector2 const& v) :x(v.x), y(v.y) {}
        float Length() const
        {
            return matht::Sqrt(x * x + y * y);
        }

        vector2& normalize()
        {
            float len = Length();

            if (len < 1e-6f)
                return *this;

            x /= len;
            y /= len;
            return *this;
        }
        vector2 normalized() const
        {
            vector2 ret(*this);
            ret.normalize();
            return ret;
        }

        float Distance(const vector2& otherPoint)const
        {
            return matht::Sqrt((x - otherPoint.x) * (x - otherPoint.x) + (y - otherPoint.y) * (y - otherPoint.y));
        }

        float Angle(const vector2& other)const
        {
            float dot = Dot(other);
            float len = Length() * other.Length();
            if (len < 1e-6f)
                return 0;

            float cosAngle = std::acos(dot / len);
            cosAngle = matht::Clamp(cosAngle, -1.0f, 1.0f);
            return cosAngle;
        }

        float SignedAngle(const vector2& other) const
        {
            float len = Length() * other.Length();
            if (len < 1e-6f)
            {
                return 0;
            }
            return std::atan2(Cross(other), Dot(other));
        }

        vector2 Slerp(const vector2& target, float t)const
        {
            vector2 result((*this).normalized());
            vector2 targetNorm(target.normalized());
            float angle = result.Angle(targetNorm);
            if (angle < 1e-6f)
            {
                return result;
            }
            float sinAngle = std::sin(angle);
            if (matht::PI - angle < 1e-6f)
            {
                vector2 perpendicular(-targetNorm.y, targetNorm.x);

                result = std::cos(matht::PI * t) * result
                    + std::sin(matht::PI * t) * perpendicular;

                return result;
            }
            result = std::sin((1 - t) * angle) / sinAngle * (result)+std::sin(t * angle) / sinAngle * targetNorm;
            return result;
        }

        float Cross(const vector2& other)const
        {
            return x * other.y - y * other.x;
        }

        float Dot(const vector2& other)const
        {
            return x * other.x + y * other.y;
        }

        float SqrMagnitude() const
        {
            return x * x + y * y;
        }

        float x;
        float y;
    };

    inline vector2 operator+(const vector2& lhs, const vector2& rhs)
    {
        return vector2(lhs.x + rhs.x, lhs.y + rhs.y);
    }

    inline vector2 operator+=(vector2& lhs, const vector2& rhs)
    {
        lhs.x += rhs.x;
        lhs.y += rhs.y;
        return lhs;
    }

    inline vector2 operator-=(vector2& lhs, const vector2& rhs)
    {
        lhs.x -= rhs.x;
        lhs.y -= rhs.y;
        return lhs;
    }

    inline vector2 operator*=(vector2& lhs, float rhs)
    {
        lhs.x *= rhs;
        lhs.y *= rhs;
        return lhs;
    }

    inline vector2 operator/=(vector2& lhs, float rhs)
    {
        lhs.x /= rhs;
        lhs.y /= rhs;
        return lhs;
    }

    inline vector2 operator-(const vector2& lhs, const vector2& rhs)
    {
        return vector2(lhs.x - rhs.x, lhs.y - rhs.y);
    }

    inline vector2 operator*(const vector2& lhs, float rhs)
    {
        return vector2(lhs.x * rhs, lhs.y * rhs);
    }

    inline vector2 operator/(const vector2& lhs, float rhs)
    {
        return vector2(lhs.x / rhs, lhs.y / rhs);
    }

    inline  vector2 operator*(float lhs, const vector2& rhs)
    {
        return vector2(lhs * rhs.x, lhs * rhs.y);
    }

    inline float operator*(const vector2 lhs, const vector2 rhs)
    {
        return lhs.x * rhs.x + lhs.y * rhs.y;
    }

    static float Distance(const vector2& a, const vector2& b)
    {
        return a.Distance(b);
    }

    static float Angle(const vector2& a, const vector2& b)
    {
        return a.Angle(b);
    }

    static float SignedAngle(const vector2& a, const vector2& b)
    {
        return a.SignedAngle(b);
    }
}
#endif //TEACUPENGINE_VECTOR2_H
