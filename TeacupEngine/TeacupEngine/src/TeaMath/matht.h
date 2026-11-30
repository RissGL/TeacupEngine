#pragma once
#include <cmath>

namespace Teacup
{
	struct matht
	{
		static constexpr float PI= 3.14159265358979323846f;
		static constexpr float Deg2Rad = PI / 180.0f;
		static constexpr float Rad2Deg = 180.0f / PI;

		template<typename T>
		static T& Max(const T& a, const T& b) {	return a > b ? a : b;}
		template<typename T>
		static T& Min(const T& a, const T& b) { return a > b ? b : a; }
		template<typename T>
		static T& Abs(const T& a) { return a < 0 ? -a : a; }
		template<typename T>
		static T& Mod(const T& a, const T& b) { return a - b * std::floor(a / b); }
		template<typename T>
		static T& Clamp(const T& value, const T& min, const T& max) { return Max(min,Min(max,value)); }
		template<typename T>
		static T& Lerp(const T& a, const T& b, float t) { return a + (b - a) * t; }
		static float Pow(float base, float exponent) { return std::pow(base, exponent); }
		static float Exp(float exponent) { return std::exp(exponent); }
		static float Sqrt(float value) { return std::sqrt(value); }
		static float Log(float value) { return std::log(value); }
		static float Log10(float value) { return std::log10(value); }
		static float Round(float value) { return std::round(value); }
		static float Ceil(float value) { return std::ceil(value); }
		static float Floor(float value) { return std::floor(value); }
		/// <summary>向上取整</summary>
		static int CeilToInt(float value) { return (int)std::ceil(value); }
		/// <summary>向下取整</summary>
		static int FloorToInt(float value) { return (int)std::floor(value); }
		/// <summary>四舍五入</summary>
		static int RoundToInt(float value) { return (int)std::round(value); }
		static float DeltaAngle(float current, float target)
		{
			float delta = Mod((target - current), 360.0f);
			if (delta<0.0f)	delta += 2 * PI;
			if (delta>PI)delta -= PI;
			return delta;
		}
		static float LerpAngle(float a, float b, float t) { float delta = DeltaAngle(a, b); return a + delta * t; }
		template<typename T>
		static T& LerpAngle(const T& a, const T& b, float t) { return a + (b - a) * t; }
	};
}