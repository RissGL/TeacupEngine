#pragma once
#include "Tcpch.h"
#include "Events/InputStruct.h"
//#include "SDL3/SDL_events.h"
#include "Window/Window.h"


union SDL_Event;
namespace Teacup
{
	class TC_API Application
	{
	public:
		Application();
		virtual ~Application();

		virtual void Run();

	protected:
		virtual void OnUpdate(float) ;
		/*virtual void OnKeyPressed(KeyPressed) {}
		virtual void OnMouseButtonPressed(MouseButtonPressed) {}
		virtual void OnMouseButtonReleased(MouseButtonReleased) {}
		virtual void OnMouseMoved(MouseMoved) {}*/
	private:
		virtual void HandleSDLEvent(const SDL_Event &event);
		WindowProps	m_WindowProps;
		UniPtr<Window> m_Window;
		bool m_Running;
	};

	//在客户端定义一个函数来创建应用程序的实例
	Application* CreateApplication();
}
