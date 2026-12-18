//
// Created by 30205 on 2026/12/12.
//

#include "ImGuiLayer.h"

#include "imgui_impl_sdl3.h"
#include "imgui_impl_vulkan.h"
#include "imgui.h"

#include <cstdint>

namespace Teacup
{
    ImGuiLayer::ImGuiLayer(SDL_Window *window, VulkanDevice &device, VkRenderPass renderPass, uint32_t imageCount)
        :m_Window(window), m_Device(device), m_RenderPass(renderPass), m_ImageCount(imageCount)
    {
        CreateDescriptorPool();
        Init();
    }

    ImGuiLayer::~ImGuiLayer()
    {
        Shutdown();
    }

    void ImGuiLayer::BeginFrame()
    {
        ImGui_ImplSDL3_NewFrame();
        ImGui_ImplVulkan_NewFrame();
        ImGui::NewFrame();
    }

    void ImGuiLayer::EndFrame()
    {
        ImGui::Render();
    }

    void ImGuiLayer::Render(VkCommandBuffer commandBuffer)
    {
        if (!m_Initialized)
            return;

        ImGui_ImplVulkan_RenderDrawData(
            ImGui::GetDrawData(),
            commandBuffer);
    }

    void ImGuiLayer::ProcessEvent(const SDL_Event &event)
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
    }

    void ImGuiLayer::OnSwapChainRecreated(uint32_t imageCount)
      {
        m_ImageCount = imageCount;
        ImGui_ImplVulkan_SetMinImageCount(imageCount);
    }

    ImTextureID ImGuiLayer::AddTexture(VkImageView imageView)
    {
        const VkDescriptorSet descriptorSet =
            ImGui_ImplVulkan_AddTexture(
                imageView,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        return static_cast<ImTextureID>(
            reinterpret_cast<uintptr_t>(descriptorSet));
    }

    void ImGuiLayer::RemoveTexture(ImTextureID texture)
    {
        ImGui_ImplVulkan_RemoveTexture(
            reinterpret_cast<VkDescriptorSet>(
                static_cast<uintptr_t>(texture)));
    }

    void ImGuiLayer::Init()
    {

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        ImGui_ImplSDL3_InitForVulkan(m_Window);

        ImGui_ImplVulkan_InitInfo info{};
        info.ApiVersion = VK_API_VERSION_1_4;
        info.Instance = m_Device.GetVulkanInstance();
        info.PhysicalDevice = m_Device.GetVulkanPhysicalDevice();
        info.Device = m_Device.GetVulkanDevice();

        QueueFamilyIndices indices =
            m_Device.FindPhysicalQueueFamilies();

        info.QueueFamily = indices.graphicsFamily;
        info.Queue = m_Device.GetGraphicsQueue();

        info.DescriptorPool = m_DescriptorPool;
        info.MinImageCount = 2;
        info.ImageCount = m_ImageCount;

        info.PipelineInfoMain.RenderPass = m_RenderPass;
        info.PipelineInfoMain.Subpass = 0;
        info.PipelineInfoMain.MSAASamples =
            VK_SAMPLE_COUNT_1_BIT;

        if (!ImGui_ImplVulkan_Init(&info))
            throw std::runtime_error("ImGui_ImplVulkan_Init failed");

        m_Initialized = true;
    }

    void ImGuiLayer::CreateDescriptorPool()
    {
        VkDescriptorPoolSize poolSizes[] =
        {
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100 },
            { VK_DESCRIPTOR_TYPE_SAMPLER, 2 }
        };

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.flags =
            VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = 100;
        poolInfo.poolSizeCount = 2;
        poolInfo.pPoolSizes = poolSizes;

        if (vkCreateDescriptorPool(
                m_Device.GetVulkanDevice(),
                &poolInfo,
                nullptr,
                &m_DescriptorPool) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "failed to create ImGui descriptor pool");
        }
    }


    void ImGuiLayer::Shutdown()
    {
        if (!m_Initialized)
            return;

        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();

        if (m_DescriptorPool != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorPool(
                m_Device.GetVulkanDevice(),
                m_DescriptorPool,
                nullptr);
            m_DescriptorPool = VK_NULL_HANDLE;
        }

        m_Initialized = false;
    }
} // Teacup
