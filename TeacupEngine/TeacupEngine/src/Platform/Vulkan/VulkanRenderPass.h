//
// Created by 30205 on 2026/12/11.
//

#ifndef TEACUPENGINE_VULKANRENDERPASS_H
#define TEACUPENGINE_VULKANRENDERPASS_H
#include "Base/VulkanDevice.h"


namespace Teacup
{
    class VulkanRenderPass
    {
        public:
        VulkanRenderPass(VulkanDevice& device,VkFormat colorFormat,VkFormat depthFormat);
        ~VulkanRenderPass();

        VkRenderPass GetRenderPass() const{return m_RenderPass;};
        VkFormat GetColorFormat() const{return m_ColorFormat;};
        VkFormat GetDepthFormat() const{return m_DepthFormat;};
        private:
        void CreateRenderPass();

        VulkanDevice& m_Device;

        VkRenderPass m_RenderPass=VK_NULL_HANDLE;
        VkFormat m_ColorFormat=VK_FORMAT_UNDEFINED;
        VkFormat m_DepthFormat=VK_FORMAT_UNDEFINED;
    };
}

#endif //TEACUPENGINE_VULKANRENDERPASS_H
