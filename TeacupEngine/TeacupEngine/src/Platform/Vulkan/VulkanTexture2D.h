//
// Created by 30205 on 2026/12/14.
//

#pragma once

#ifndef TEACUPENGINE_VULKANTECTURE2D_H
#define TEACUPENGINE_VULKANTECTURE2D_H

#include <vulkan/vulkan.h>
#include "Tcpch.h"

namespace Teacup
{
    class VulkanDevice;

    class VulkanTexture2D
    {
    public:
        VulkanTexture2D(
            VulkanDevice& device,
            const std::string& filePath);

        VulkanTexture2D(
            VulkanDevice& device,
            uint32_t width,
            uint32_t height,
            const void* pixels);

        ~VulkanTexture2D();

        VulkanTexture2D(const VulkanTexture2D&) = delete;
        VulkanTexture2D& operator=(const VulkanTexture2D&) = delete;

        VkImageView GetImageView() const
        {
            return m_ImageView;
        }

        VkSampler GetSampler() const
        {
            return m_Sampler;
        }

        uint32_t GetWidth() const
        {
            return m_Width;
        }

        uint32_t GetHeight() const
        {
            return m_Height;
        }

    private:
        void CreateTexture(
            uint32_t width,
            uint32_t height,
            const void* pixels);

        VulkanDevice& m_Device;

        VkImage m_Image = VK_NULL_HANDLE;
        VkDeviceMemory m_Memory = VK_NULL_HANDLE;
        VkImageView m_ImageView = VK_NULL_HANDLE;
        VkSampler m_Sampler = VK_NULL_HANDLE;

        uint32_t m_Width = 0;
        uint32_t m_Height = 0;
    };
}


#endif //TEACUPENGINE_VULKANTECTURE2D_H
