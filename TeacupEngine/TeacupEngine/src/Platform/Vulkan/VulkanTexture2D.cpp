//
// Created by 30205 on 2026/12/14.
//

#include "VulkanTexture2D.h"

#include "Platform/Vulkan/Base/VulkanDevice.h"
#include "Platform/Vulkan/Buffer/VulkanBuffer.h"

#include "Tcpch.h"
#include <filesystem>


#include <SDL3/SDL.h>

namespace Teacup
{
    static std::filesystem::path ResolveTexturePath(
        const std::string& path)
    {
        std::filesystem::path requested(path);

        if (requested.is_absolute() || std::filesystem::exists(requested))
            return requested;

        const char* basePath = SDL_GetBasePath();
        if (basePath)
        {
            std::filesystem::path candidate =
                std::filesystem::path(basePath) / requested;

            if (std::filesystem::exists(candidate))
                return candidate;
        }

        return requested;
    }

    VulkanTexture2D::VulkanTexture2D(
        VulkanDevice& device,
        const std::string& filePath)
        : m_Device(device)
    {
        const std::filesystem::path resolved =
            ResolveTexturePath(filePath);

        SDL_Surface* loaded =
            SDL_LoadPNG(resolved.string().c_str());

        if (!loaded)
            throw std::runtime_error(SDL_GetError());

        SDL_Surface* rgba =
            SDL_ConvertSurface(
                loaded,
                SDL_PIXELFORMAT_RGBA32);

        SDL_DestroySurface(loaded);

        if (!rgba)
            throw std::runtime_error(SDL_GetError());

        const uint32_t width =
            static_cast<uint32_t>(rgba->w);
        const uint32_t height =
            static_cast<uint32_t>(rgba->h);

        std::vector<uint8_t> pixels(
            width * height * 4);

        const auto* src =
            static_cast<const uint8_t*>(rgba->pixels);

        for (uint32_t y = 0; y < height; ++y)
        {
            std::memcpy(
                pixels.data() + y * width * 4,
                src + y * rgba->pitch,
                width * 4);
        }

        SDL_DestroySurface(rgba);

        CreateTexture(width, height, pixels.data());
    }

    VulkanTexture2D::VulkanTexture2D(
    VulkanDevice& device,
    uint32_t width,
    uint32_t height,
    const void* pixels)
    : m_Device(device)
    {
        CreateTexture(width, height, pixels);
    }

    VulkanTexture2D::~VulkanTexture2D()
    {
        VkDevice device = m_Device.GetVulkanDevice();

        if (m_Sampler)
            vkDestroySampler(device, m_Sampler, nullptr);

        if (m_ImageView)
            vkDestroyImageView(device, m_ImageView, nullptr);

        if (m_Image)
            vkDestroyImage(device, m_Image, nullptr);

        if (m_Memory)
            vkFreeMemory(device, m_Memory, nullptr);
    }

    void VulkanTexture2D::CreateTexture(
        uint32_t width,
        uint32_t height,
        const void *pixels)
    {
        m_Width = width;
        m_Height = height;

        const VkDeviceSize imageSize =
                static_cast<VkDeviceSize>(width) * height * 4;

        VulkanBuffer staging(
            m_Device,
            imageSize,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            true);

        staging.SetData(pixels, imageSize, 0);

        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {width, height, 1};
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage =
                VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                VK_IMAGE_USAGE_SAMPLED_BIT;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        m_Device.CreateImageWithInfo(
            imageInfo,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            m_Image,
            m_Memory);

        m_Device.TransitionImageLayout(
            m_Image,
            VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        m_Device.CopyBufferToImage(
            staging.GetBuffer(),
            m_Image,
            width,
            height);

        m_Device.TransitionImageLayout(
            m_Image,
            VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = m_Image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(
                m_Device.GetVulkanDevice(),
                &viewInfo,
                nullptr,
                &m_ImageView) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to create image view");
        }

        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.maxLod = 0.0f;

        if (vkCreateSampler(
                m_Device.GetVulkanDevice(),
                &samplerInfo,
                nullptr,
                &m_Sampler) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to create sampler");
        }
    }
}
