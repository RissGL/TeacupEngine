#pragma once
#include "Tcpch.h"
#include "Events/InputStruct.h"
//#include "SDL3/SDL_events.h"
#include "Window/Window.h"
#include "Layer/LayerStack.h"
#include "Editor/EditorLayer.h"

union SDL_Event;

namespace Teacup
{
    class Scene2D;
    class VulkanRender;
    class VulkanDevice;
    class VulkanContext;
    class ImGuiLayer;
    class VulkanRenderTarget;
    class VulkanFullscreenPass;

    class TC_API Application
    {
    public:
        Application();

        virtual ~Application();

        virtual void Run();

    protected:
        virtual void OnUpdate(float);

        virtual void PushLayer(Layer* layer);

        virtual  void PushOverlay(Layer* overlay);

        virtual bool RemoveLayer(Layer &layer);

        void Shutdown();
    private:
        void HandleSDLEvent(const SDL_Event &event);

        int lunchWindowWidth = 1920;
        int lunchWindowHeight = 1080;

        WindowProps m_WindowProps;
        UniPtr<Window> m_Window;
        UniPtr<VulkanContext> m_VulkanContext;
        UniPtr<VulkanDevice> m_VulkanDevice;
        UniPtr<VulkanRender> m_Render;
        UniPtr<LayerStack> m_LayerStack;

        UniPtr<ImGuiLayer> m_ImGuiLayer;
        UniPtr<Scene2D> m_Scene;
        UniPtr<VulkanFullscreenPass> m_FullscreenPass;
        std::vector<UniPtr<VulkanRenderTarget>> m_SceneTargets;
        std::vector<uint64_t> m_SceneTextureIDs;
        EditorLayer* m_EditorLayer;
        bool m_Running;
    };

    //在客户端定义一个函数来创建应用程序的实例
    Application *CreateApplication();
}
