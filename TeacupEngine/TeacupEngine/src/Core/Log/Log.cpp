#include "Log.h"
#include <iostream>
#include "spdlog/sinks/stdout_color_sinks.h"

namespace Teacup
{
	std::shared_ptr<spdlog::logger> Log::s_CoreLogger;
	std::shared_ptr<spdlog::logger> Log::s_ClientLogger;

	void Log::Init()
	{
		spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");
		s_CoreLogger = spdlog::stdout_color_mt("TEACUP");
		s_CoreLogger->set_level(spdlog::level::trace);
		s_ClientLogger = spdlog::stdout_color_mt("APP");
		s_ClientLogger->set_level(spdlog::level::trace);
	}
	void Log::Info(const char* message)
	{
		std::cout << "[INFO]: " << message << std::endl;
	}
	void Log::Warn(const char* message)
	{
		std::cout << "[WARN]: " << message << std::endl;
	}
	void Log::Error(const char* message)
	{
		std::cerr << "[ERROR]: " << message << std::endl;
	}
}