//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_WINDOWS_WINDOW_H
#define TEACUPENGINE_WINDOWS_WINDOW_H

#include "Tcpch.h"
#include "Window/Window.h"
#include <SDL3/SDL.h>

namespace Teacup
{
    class WindowsWindow: public Teacup::Window
    {
    public:
        WindowsWindow(const Teacup::WindowProps& props);
        virtual ~WindowsWindow();

        int GetWidth() const override;
        int GetHeight() const override;

        void OnUpdate() override;
        void SetEventCallback(EventCallbackFun fun) override { m_WindowData.eventCallback = fun; };
        void SetVSync(bool enabled) override;
        bool IsVSync() const override;

        virtual void* GetNativeWindow() const {return m_Window;};
        virtual SDL_Window *GetSDLWindow()const override {return m_Window;};
        virtual void HandleSDLWindowEvent(const SDL_Event &event) override;
    protected:
        virtual void Init(const WindowProps& props);

        virtual void Shutdown() override;

    private:

        struct WindowData
        {
            std::string title;
            int width;
            int height;
            bool vsync;

            EventCallbackFun eventCallback;
        };
        WindowData m_WindowData;
        SDL_Window * m_Window;
    };


}
#endif //TEACUPENGINE_WINDOWS_WINDOW_H
