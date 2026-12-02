#pragma once

#include "Core.h"
#include "Core/Events/Event.h"

namespace Teacup
{
	class TC_API Application
	{
	public:
		Application();
		virtual ~Application();

		virtual void Run();
	private:

	};

	//在客户端定义一个函数来创建应用程序的实例
	Application* CreateApplication();
}