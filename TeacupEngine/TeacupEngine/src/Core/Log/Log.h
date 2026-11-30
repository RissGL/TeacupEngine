#pragma once
#include "Core/Core.h"
#include "spdlog\spdlog.h"
#include <memory>

namespace Teacup
{
	class TC_API Log
	{
	public:
		static void Init();

		inline static std::shared_ptr<spdlog::logger>& GetCoreLogger() { return s_CoreLogger; }
		inline static std::shared_ptr<spdlog::logger>& GetClientLogger() { return s_ClientLogger; }


		inline static void Info(const char* message);
		inline static void Warn(const char* message);
		inline static void Error(const char* message);

	private:
		static std::shared_ptr<spdlog::logger> s_CoreLogger;
		static std::shared_ptr<spdlog::logger> s_ClientLogger;
	};
}

#define TC_CORE_TRACE(...) ::Teacup::Log::GetCoreLogger()->trace(__VA_ARGS__)
#define TC_CORE_INFO(...) ::Teacup::Log::GetCoreLogger()->info(__VA_ARGS__)
#define TC_CORE_WARN(...) ::Teacup::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define TC_CORE_ERROR(...) ::Teacup::Log::GetCoreLogger()->error(__VA_ARGS__)
#define TC_CORE_FATAL(...) ::Teacup::Log::GetCoreLogger()->critical(__VA_ARGS__)

#define TC_TRACE(...) ::Teacup::Log::GetClientLogger()->trace(__VA_ARGS__)
#define TC_INFO(...) ::Teacup::Log::GetClientLogger()->info(__VA_ARGS__)
#define TC_WARN(...) ::Teacup::Log::GetClientLogger()->warn(__VA_ARGS__)
#define TC_ERROR(...) ::Teacup::Log::GetClientLogger()->error(__VA_ARGS__)
#define TC_FATAL(...) ::Teacup::Log::GetClientLogger()->critical(__VA_ARGS__)
