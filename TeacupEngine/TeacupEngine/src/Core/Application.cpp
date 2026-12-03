#include "Application.h"
#include "Core/Events/ApplicationEvent.h"
#include "Core/Log/Log.h"
#include <SDL3/SDL.h>
#include "Core/Input/Input.h"


#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

namespace Teacup
{
	Application::Application()
	{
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

        SDL_Window* window = SDL_CreateWindow("TeacupEngine", 960, 540, 0);
        if (!window)
        {
            SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
            SDL_Quit();
            return;
        }

        bool running = true;
        auto previous = SDL_GetTicksNS();
        while (running)
        {
            Input::BeginFrame();

            SDL_Event event{};
            while (SDL_PollEvent(&event))
            {
                switch (event.type)
                {
                    case SDL_EVENT_KEY_DOWN:
                    case SDL_EVENT_KEY_UP:
                        Input::HandleSDLEvent(event);
                        break;

                    case SDL_EVENT_QUIT:
                    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                        // 通知 Application 结束主循环
                        break;
                }
            }
            if (!running)
                break;

            if (Input::GetKeyDown(KeyCode::Space))
            {
                TC_CORE_INFO("Press Space");
            }
            const auto now = SDL_GetTicksNS();
            const auto dt = static_cast<float>((now - previous) / 1'000'000'000.0);
            previous = now;
            OnUpdate(dt);
            SDL_Delay(1);
        }

        SDL_DestroyWindow(window);
        SDL_Quit();
	}
}
