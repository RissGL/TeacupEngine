//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_WINDOW_H
#define TEACUPENGINE_WINDOW_H
#include "Tcpch.h"
#include "Core/Events/Event.h"

union SDL_Event;
struct SDL_Window;

namespace Teacup
{
    struct WindowProps
    {
        int width;
        int height;
        std::string title;

        WindowProps(int width, int height, std::string title) : width(width), height(height), title(title)
        {
        }
    };


    class Window
    {
    public:
        virtual ~Window() = default;

        using EventCallbackFun = std::function<void(Event &)>;

        virtual void OnUpdate() =0;

        virtual int GetWidth() const =0;

        virtual int GetHeight() const =0;

        virtual void SetEventCallback(EventCallbackFun fun) =0;

        virtual void SetVSync(bool enabled) =0;

        virtual bool IsVSync() const =0;

        static UniPtr<Window> CreateTeaWindow(const WindowProps &props);

        virtual void HandleSDLWindowEvent(const SDL_Event &event) =0;

        virtual SDL_Window *GetSDLWindow() const =0;

    protected:
        virtual void Shutdown() =0;
    };
} // Teacup

#endif //TEACUPENGINE_WINDOW_H
