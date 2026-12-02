#include "Application.h"
#include <iostream>
#include "Core/Events/ApplicationEvent.h"
#include "Core/Log/Log.h"
#include <SDL3/SDL.h>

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
        while (running)
        {
            SDL_Event event{};
            while (running && SDL_PollEvent(&event))
            {
                switch (event.type)
                {
                case SDL_EVENT_QUIT:
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    running = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    // The declared Teacup key codes use the same physical scancode values.
                    if (event.key.scancode > SDL_SCANCODE_UNKNOWN &&
                        event.key.scancode <= SDL_SCANCODE_ENDCALL)
                        OnKeyPressed({ static_cast<KeyCode>(event.key.scancode), event.key.repeat });
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.button == SDL_BUTTON_LEFT)
                        OnMouseButtonPressed({ MouseButton::Left });
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    OnMouseMoved({ event.motion.x, event.motion.y });
                    break;
                }
            }
            if (running)
                SDL_Delay(1);
        }
	}
}
