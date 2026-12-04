//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_WINDOW_H
#define TEACUPENGINE_WINDOW_H
#include "Tcpch.h"
#include "Core/Events/Event.h"

namespace Teacup
{
    struct WindowProps
    {
        int width;
        int height;
        std::string title;
        WindowProps(int width, int height, std::string title) : width(width), height(height), title(title) {}
    };


    class Window
    {
        public:
        virtual ~Window()=default;

        using EventCallbackFun = std::function<void(Event&)>;

        virtual int GetWidth() const=0;
        virtual int GetHeight() const=0;

        virtual void SetEventCallback(EventCallbackFun fun)=0;
        virtual void SetVSync(bool enabled)=0;
        virtual bool IsVSync() const=0;

        static UniPtr<Window> CreateTeaWindow(const WindowProps& props=WindowProps());

        protected:
        virtual void Init()=0;
        virtual void Shutdown()=0;

    };

} // Teacup

#endif //TEACUPENGINE_WINDOW_H
