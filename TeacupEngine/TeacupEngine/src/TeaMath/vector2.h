//
// Created by 30205 on 2026/11/30.
//

#ifndef TEACUPENGINE_VECTOR2_H
#define TEACUPENGINE_VECTOR2_H
#include <cmath>

struct vector2
{
    public:
    vector2(float x,float y):x(x),y(y) {}

    vector2(vector2 const &v):x(v.x),y(v.y) {}
    float Length() const
    {
        return std::sqrt(x*x+y*y);
    }

    vector2& normalize()
    {
        float len = Length();

        if (len==0)
            return *this;

        x /=len;
        y /=len;
        return *this;
    }
    vector2 normalized() const
    {
        vector2 ret(*this);
        ret.normalize();
        return ret;
    }


    float Cross(const vector2& other)const
    {
        return x*other.y-y*other.x;
    }

    float Dot(const vector2& other)const
    {
        return x*other.x+y*other.y;
	}

    float SqrMagnitude() const
    {
        return x*x+y*y;
	}


    float x;
    float y;
};

inline vector2 operator+(const vector2& lhs, const vector2& rhs)
{
    return vector2(lhs.x+rhs.x,lhs.y+rhs.y);
}

inline vector2 operator+=(vector2& lhs, const vector2& rhs)
{
    lhs.x+=rhs.x;
    lhs.y+=rhs.y;
    return lhs;
}

inline vector2 operator-=(vector2& lhs, const vector2& rhs)
{
    lhs.x-=rhs.x;
    lhs.y-=rhs.y;
    return lhs;
}

inline vector2 operator*=(vector2& lhs, float rhs)
{
    lhs.x*=rhs;
    lhs.y*=rhs;
    return lhs;
}

inline vector2 operator/=(vector2& lhs, float rhs)
{
    lhs.x/=rhs;
    lhs.y/=rhs;
    return lhs;
}

inline vector2 operator-(const vector2& lhs, const vector2& rhs)
{
    return vector2(lhs.x-rhs.x,lhs.y-rhs.y);
}

inline vector2 operator*(const vector2& lhs, float rhs)
{
    return vector2(lhs.x*rhs,lhs.y*rhs);
}

inline vector2 operator/(const vector2& lhs, float rhs)
{
    return vector2(lhs.x/rhs,lhs.y/rhs);
}

inline  vector2 operator*(float lhs, const vector2& rhs)
{
    return vector2(lhs*rhs.x,lhs*rhs.y);
}

inline float operator*(const vector2 lhs, const vector2 rhs)
{
	return lhs.x * rhs.x + lhs.y * rhs.y;
}


#endif //TEACUPENGINE_VECTOR2_H
