#include "Application.h"
#include "Core/Events/ApplicationEvent.h"
#include "Core/Log/Log.h"
#include <SDL3/SDL.h>
#include "Core/Input/Input.h"
#include "Time/TeaTime.h"
#include <stdexcept>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>


namespace Teacup
{
	Application::Application()
	    : m_WindowProps{1920, 1080, "Teacup Engine"}
	{
	    m_Window=Window::CreateTeaWindow(m_WindowProps);


	}
	Application::~Application()
	{
	}
    void Application::Run()
	{
        SDL_SetMainReady();
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            SDL_Log("SDL_Init: %s", SDL_GetError());
            return;
        }

        bool running = true;
        auto previous = SDL_GetTicksNS();
        while (running)
        {
            TeaTime::OnUpdate();
            Input::BeginFrame();

            SDL_Event event{};
            while (running && SDL_PollEvent(&event))
            {
            	running = HandleSDLEvent(event);
            }
            if (!running)
                break;

            if (Input::GetKeyDown(KeyCode::Space))
            {
                TC_CORE_INFO("Running TeaTime:{0}",TeaTime::MsToHourMinSS(TeaTime::GetTime()).ToString());
            }
            const auto now = SDL_GetTicksNS();
            const auto dt = static_cast<float>((now - previous) / 1'000'000'000.0);
            previous = now;
            OnUpdate(dt);
            SDL_Delay(1);
        }

        m_Window.reset();
        SDL_Quit();
	}

    inline bool Application::HandleSDLEvent(const SDL_Event &event)
    {
	    switch (event.type)
	    {
	        case SDL_EVENT_KEY_DOWN:
	    	case SDL_EVENT_KEY_UP:
	    	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	    	case SDL_EVENT_MOUSE_BUTTON_UP:
	    	case SDL_EVENT_MOUSE_MOTION:
	    	case SDL_EVENT_MOUSE_WHEEL:
	            Input::HandleSDLEvent(event);
	            break;

	    	case SDL_EVENT_QUIT:
	    		return false;
	    		break;
	    	case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
	    	case SDL_EVENT_WINDOW_RESIZED:
	    		m_Window->HandleSDLWindowEvent(event);
	            break;
	    }
		return true;
    }
}
