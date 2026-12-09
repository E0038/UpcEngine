#include "ModuleResources.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <stdexcept>

#include "Application.h"
#include "ModuleVulkan.h"
#include "vk/utils/DDSTextureLoaderVk.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace {
    size_t alignUpTo(size_t value, size_t alignment) {
        return (value + alignment - 1) & ~(alignment - 1);
    }
}

bool ModuleResources::init() {
    auto vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available");
        return false;
    }

    try {
        commandPool = vk::raii::CommandPool(vk->getRaiiDevice(), vk::CommandPoolCreateInfo{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = vk->getQueueIndex()
        });
        commandBuffers = vk::raii::CommandBuffers(vk->getRaiiDevice(), vk::CommandBufferAllocateInfo{
            .commandPool = *commandPool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = 1
        });
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to initialize Vulkan resources: " + std::string(e.what()));
        return false;
    }
}

bool ModuleResources::cleanUp() {
    // The command buffers must not be freed while the GPU is still using them.
    app->getModuleVk()->getRaiiQueue().waitIdle();
    commandBuffers.clear();
    commandPool.clear();
    return true;
}

ModuleResources::Buffer ModuleResources::createUploadBuffer(const void *data, size_t size,
                                                                const char *name,
                                                                vk::BufferUsageFlags usage) const {
    if (data == nullptr || size == 0) {
        LOG_ERROR("VK", "createUploadBuffer called with no data");
        return {};
    }

    Buffer buffer = createEmptyUploadBuffer(size, name, usage);

    void *mapped = buffer.memory.mapMemory(0, size);
    std::memcpy(mapped, data, size);
    buffer.memory.unmapMemory();

    return buffer;
}

ModuleResources::Buffer ModuleResources::createEmptyUploadBuffer(size_t size, const char *name,
                                                                    vk::BufferUsageFlags usage) const {
    return createBuffer(size, usage, vk::MemoryPropertyFlagBits::eHostVisible |
                                    vk::MemoryPropertyFlagBits::eHostCoherent, name);
}

ModuleResources::Buffer ModuleResources::createDefaultBuffer(const void *data, size_t size,
                                                                 const char *name,
                                                                 vk::BufferUsageFlags usage) {
    if (data == nullptr || size == 0) {
        LOG_ERROR("VK", "createDefaultBuffer called with no data");
        return {};
    }

    Buffer defaultBuffer = createEmptyDefaultBuffer(size, name, usage);

    // Staging buffer
    Buffer stagingBuffer = createUploadBuffer(data, size, "tmp_upload_buffer",vk::BufferUsageFlagBits::eTransferSrc);

    copyBuffer(stagingBuffer, defaultBuffer, size);

    return defaultBuffer;
}

ModuleResources::Buffer ModuleResources::createEmptyDefaultBuffer(size_t size, const char *name,
                                                                      vk::BufferUsageFlags usage) const {
    return createBuffer(size, usage | vk::BufferUsageFlagBits::eTransferDst,
                        vk::MemoryPropertyFlagBits::eDeviceLocal, name);
}

ModuleResources::Buffer ModuleResources::createBuffer(size_t size, vk::BufferUsageFlags usage,
                                                          vk::MemoryPropertyFlags properties,
                                                          const char *name) const {
    if (size == 0) {
        LOG_ERROR("VK", "createBuffer called with size 0");
        return {};
    }

    vk::raii::Buffer buffer( app->getModuleVk()->getRaiiDevice(), vk::BufferCreateInfo{
        .size = size,
        .usage = usage,
        .sharingMode = vk::SharingMode::eExclusive
    });

    const vk::MemoryRequirements requirements = buffer.getMemoryRequirements();
    vk::raii::DeviceMemory memory(app->getModuleVk()->getRaiiDevice(), vk::MemoryAllocateInfo{
        .allocationSize = requirements.size,
        .memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, properties)
    });
    buffer.bindMemory(*memory, 0);

    Buffer result{
        .memory = std::move(memory),
        .buffer = std::move(buffer),
        .size = static_cast<vk::DeviceSize>(size)
    };

    setName(vk::ObjectType::eBuffer,
            reinterpret_cast<uint64_t>(static_cast<VkBuffer>(*result.buffer)), name);

    return result;
}

uint32_t ModuleResources::findMemoryType(uint32_t typeBits, vk::MemoryPropertyFlags properties) const {
    const vk::PhysicalDeviceMemoryProperties memoryProperties = app->getModuleVk()->getRaiiPhysicalDevice().getMemoryProperties();

    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) &&
            (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("failed to find a suitable memory type");
}

void ModuleResources::copyBuffer(const Buffer &src, const Buffer &dst, vk::DeviceSize size) {
    vk::raii::CommandBuffer &commandBuffer = commandBuffers.front();
    commandBuffer.reset();
    commandBuffer.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    commandBuffer.copyBuffer(*src.buffer, *dst.buffer, vk::BufferCopy{
        .srcOffset = 0,
        .dstOffset = 0,
        .size = size
    });

    // Make the transfer writes visible to whatever reads the buffer next.
    const vk::BufferMemoryBarrier barrier{
        .srcAccessMask = vk::AccessFlagBits::eTransferWrite,
        .dstAccessMask = vk::AccessFlagBits::eMemoryRead,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = *dst.buffer,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
                                  vk::PipelineStageFlagBits::eAllCommands,
                                  {}, {}, barrier, {});

    commandBuffer.end();

    app->getModuleVk()->getRaiiQueue().submit(vk::SubmitInfo{
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer
    });
    app->getModuleVk()->getRaiiQueue().waitIdle();
}

void ModuleResources::setName(vk::ObjectType objectType, uint64_t handle, const char *name) const {
    if (name == nullptr || !app->getModuleVk()->isDebugUtilsEnabled()) {
        return;
    }

    try {
        app->getModuleVk()->getRaiiDevice().setDebugUtilsObjectNameEXT(vk::DebugUtilsObjectNameInfoEXT{
            .objectType = objectType,
            .objectHandle = handle,
            .pObjectName = name
        });
    } catch (const vk::SystemError &e) {
        // ignore errors if debug information fails to write, is no critical
        LOG_WARNING("VK", "Failed to name Vulkan object: " + std::string(e.what()));
    }
}

ModuleResources::Texture ModuleResources::loadTexture(const std::filesystem::path &fp,const char *name) const {
    std::string extension = fp.extension().string();

    std::ranges::for_each(extension.begin(), extension.end(), [](char &c) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    });

    try {
        if (extension == ".dds") {
            return loadDDSTexture(fp, name);
        }

        const Image img = loadImage(fp);
        if (!img.isValid()) {
            return {};
        }
        return createTextureFromImage(img, name);
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to load texture '" + fp.string() + "': " + e.what());
        return {};
    }
}

ModuleResources::Image ModuleResources::loadImage(const std::filesystem::path &fp) const {
    const std::string path = fp.string();
    const std::vector<char> fileData = ModuleVulkan::readFile(path);
    const auto *dataPtr = reinterpret_cast<const stbi_uc *>(fileData.data());
    const int dataLen = static_cast<int>(fileData.size());

    int width = 0;
    int height = 0;
    int channels = 0;

    Image image;

    if (stbi_is_hdr_from_memory(dataPtr, dataLen) != 0) {
        float *pixels = stbi_loadf_from_memory(dataPtr, dataLen, &width, &height, &channels, 4);
        if (pixels == nullptr) {
            LOG_ERROR("VK", "Failed to load image '" + path + "': " +
                                    (stbi_failure_reason() ? stbi_failure_reason() : "unknown error"));
            return {};
        }

        const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
        image.pixels.resize(pixelCount * sizeof(float));
        std::memcpy(image.pixels.data(), pixels, image.pixels.size());
        stbi_image_free(pixels);
        image.format = vk::Format::eR32G32B32A32Sfloat;
    } else {
        stbi_uc *pixels = stbi_load_from_memory(dataPtr, dataLen, &width, &height, &channels, 4);
        if (pixels == nullptr) {
            LOG_ERROR("VK", "Failed to load image '" + path + "': " +
                                    (stbi_failure_reason() ? stbi_failure_reason() : "unknown error"));
            return {};
        }

        const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
        image.pixels.assign(pixels, pixels + pixelCount);
        stbi_image_free(pixels);
        image.format = vk::Format::eR8G8B8A8Unorm;
    }

    image.width = static_cast<uint32_t>(width);
    image.height = static_cast<uint32_t>(height);

    return image;
}

ModuleResources::Texture ModuleResources::createTextureFromImage(const Image &img,
                                                                     const char *name) const {
    if (!img.isValid()) {
        LOG_ERROR("VK", "createTextureFromImage called with an invalid image");
        return {};
    }

    try {
        const vk::ImageCreateInfo createInfo{
            .imageType = vk::ImageType::e2D,
            .format = img.format,
            .extent = vk::Extent3D{img.width, img.height, 1},
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = vk::SampleCountFlagBits::e1,
            .tiling = vk::ImageTiling::eOptimal,
            .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
            .sharingMode = vk::SharingMode::eExclusive,
            .initialLayout = vk::ImageLayout::eUndefined
        };

        Texture texture;
        texture.image = vk::raii::Image(app->getModuleVk()->getRaiiDevice(), createInfo);
        texture.format = img.format;
        texture.extent = vk::Extent2D{img.width, img.height};
        texture.mipLevels = 1;
        texture.arrayLayers = 1;

        const std::vector subresources{
            SubresourceData{
                .data = img.pixels.data(),
                .size = img.pixels.size(),
                .subresource = vk::ImageSubresourceLayers{
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0,
                    .baseArrayLayer = 0,
                    .layerCount = 1
                },
                .extent = vk::Extent3D{img.width, img.height, 1}
            }
        };

        return finalizeTexture(std::move(texture), vk::ImageType::e2D, {}, vk::ImageAspectFlagBits::eColor,
                               subresources, name);
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create texture from image: " + std::string(e.what()));
        return {};
    }
}

ModuleResources::Texture ModuleResources::loadDDSTexture(const std::filesystem::path &fp,
                                                             const char *name) const {
//todo:  find a better loading lib for dds files
    VkImage rawImage = VK_NULL_HANDLE;
    std::vector<DDSTextureLoaderVk::LoadedSubresourceData> ddsSubresources;
    VkImageCreateInfo ddsInfo{};
    DDSTextureLoaderVk::DDS_ALPHA_MODE alphaMode = DDSTextureLoaderVk::DDS_ALPHA_MODE_UNKNOWN;

    const std::string path = fp.string();
    const std::vector<char> ddsFileData = ModuleVulkan::readFile(path);
    const vk::PhysicalDeviceProperties properties = app->getModuleVk()->getRaiiPhysicalDevice().getProperties();
    const VkPhysicalDeviceLimits *deviceLimits = properties.limits;

    const DDSTextureLoaderVk::DDS_LOADER_RESULT result = DDSTextureLoaderVk::LoadDDSTextureFromMemoryEx(
        static_cast<VkDevice>(app->getModuleVk()->getDevice()),
        reinterpret_cast<const uint8_t *>(ddsFileData.data()),
        ddsFileData.size(),
        0,
        deviceLimits,
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        0,
        DDSTextureLoaderVk::DDS_LOADER_DEFAULT,
        nullptr,
        &rawImage,
        ddsSubresources,
        &ddsInfo,
        &alphaMode);

    if (result != DDSTextureLoaderVk::DDS_LOADER_SUCCESS) {
        LOG_ERROR("VK", "Failed to load DDS texture '" + path + "': " +
                                DDSTextureLoaderVk::DDSLoaderResultToString(result));
        return {};
    }

    Texture texture;
    // Take ownership of the image created by the DDS loader so vkDestroyImage
    // is called automatically when the texture goes away.
    texture.image = vk::raii::Image(app->getModuleVk()->getRaiiDevice(), rawImage);
    texture.format = static_cast<vk::Format>(ddsInfo.format);
    texture.extent = vk::Extent2D{ddsInfo.extent.width, ddsInfo.extent.height};
    texture.mipLevels = ddsInfo.mipLevels;
    texture.arrayLayers = ddsInfo.arrayLayers;

    std::vector<SubresourceData> subresources;
    subresources.reserve(ddsSubresources.size());
    vk::ImageAspectFlags aspectMask{};

    for (const auto &subresource: ddsSubresources) {
        const vk::ImageAspectFlags aspect =
                static_cast<vk::ImageAspectFlags>(subresource.SubresourceSlice.aspectMask);
        aspectMask |= aspect;

        subresources.push_back(SubresourceData{
            .data = subresource.PData,
            .size = subresource.DataByteSize,
            .subresource = vk::ImageSubresourceLayers{
                .aspectMask = aspect,
                .mipLevel = subresource.SubresourceSlice.mipLevel,
                .baseArrayLayer = subresource.SubresourceSlice.arrayLayer,
                .layerCount = 1
            },
            .extent = vk::Extent3D{
                .width = subresource.Extent.width, .height = subresource.Extent.height, .depth = subresource.Extent.depth
            }
        });
    }

    return finalizeTexture(std::move(texture), static_cast<vk::ImageType>(ddsInfo.imageType),
                           static_cast<vk::ImageCreateFlags>(ddsInfo.flags), aspectMask,
                           subresources, name);
}

ModuleResources::Texture ModuleResources::finalizeTexture(
    Texture texture, vk::ImageType imageType, vk::ImageCreateFlags createFlags,
    vk::ImageAspectFlags aspectMask, const std::vector<SubresourceData> &subresources,
    const char *name) const {
    if (!texture.isValid()) {
        return {};
    }

    try {
        if (aspectMask == vk::ImageAspectFlags{}) {
            aspectMask = vk::ImageAspectFlagBits::eColor;
        }

        texture.memory = allocateImageMemory(texture.image, vk::MemoryPropertyFlagBits::eDeviceLocal);
        texture.image.bindMemory(*texture.memory, 0);
        texture.layout = vk::ImageLayout::eUndefined;

        if (name != nullptr) {
            setName(vk::ObjectType::eImage,
                    reinterpret_cast<uint64_t>(static_cast<VkImage>(*texture.image)), name);
        }

        uploadTexture(texture, aspectMask, subresources);

        vk::ImageViewType viewType = vk::ImageViewType::e2D;
        if (imageType == vk::ImageType::e1D) {
            viewType = vk::ImageViewType::e1D;
        } else if (imageType == vk::ImageType::e3D) {
            viewType = vk::ImageViewType::e3D;
        } else if (static_cast<bool>(createFlags & vk::ImageCreateFlagBits::eCubeCompatible)) {
            viewType = texture.arrayLayers > 6 ? vk::ImageViewType::eCubeArray : vk::ImageViewType::eCube;
        }

        const vk::ImageViewCreateInfo viewInfo{
            .image = *texture.image,
            .viewType = viewType,
            .format = texture.format,
            .subresourceRange = vk::ImageSubresourceRange{
                .aspectMask = aspectMask,
                .baseMipLevel = 0,
                .levelCount = texture.mipLevels,
                .baseArrayLayer = 0,
                .layerCount = texture.arrayLayers
            }
        };
        texture.imageView = vk::raii::ImageView(app->getModuleVk()->getRaiiDevice(), viewInfo);

        if (name != nullptr) {
            setName(vk::ObjectType::eImageView,
                    reinterpret_cast<uint64_t>(static_cast<VkImageView>(*texture.imageView)), name);
        }

        return texture;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to finalize texture: " + std::string(e.what()));
        return {};
    }
}

void ModuleResources::uploadTexture(Texture &texture, vk::ImageAspectFlags aspectMask,
                                      const std::vector<SubresourceData> &subresources) const {
    if (texture.mipLevels == 0 || texture.arrayLayers == 0) {
        return;
    }

    const bool depthOrStencil = static_cast<bool>(
        aspectMask & (vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil));
    const vk::ImageLayout finalLayout = depthOrStencil
                                            ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
                                            : vk::ImageLayout::eShaderReadOnlyOptimal;

    const vk::ImageSubresourceRange range{
        .aspectMask = aspectMask,
        .baseMipLevel = 0,
        .levelCount = texture.mipLevels,
        .baseArrayLayer = 0,
        .layerCount = texture.arrayLayers
    };

    const vk::raii::CommandBuffer &commandBuffer = commandBuffers.front();
    commandBuffer.reset();
    commandBuffer.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    const vk::ImageMemoryBarrier toTransfer{
        .srcAccessMask = {},
        .dstAccessMask = vk::AccessFlagBits::eTransferWrite,
        .oldLayout = vk::ImageLayout::eUndefined,
        .newLayout = vk::ImageLayout::eTransferDstOptimal,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = *texture.image,
        .subresourceRange = range
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                                  vk::PipelineStageFlagBits::eTransfer,
                                  {}, {}, {}, toTransfer);

    // Declared outside the block below so it stays alive until the submission
    // completes: the recorded copy command references the staging buffer.
    Buffer staging;

    if (!subresources.empty()) {
        const vk::PhysicalDeviceLimits limits = app->getModuleVk()->getRaiiPhysicalDevice().getProperties().limits;
        const size_t alignment = std::max<size_t>(1, limits.optimalBufferCopyOffsetAlignment);

        std::vector<vk::DeviceSize> offsets(subresources.size());
        vk::DeviceSize totalSize = 0;
        for (size_t i = 0; i < subresources.size(); ++i) {
            totalSize = static_cast<vk::DeviceSize>(alignUpTo(static_cast<size_t>(totalSize), alignment));
            offsets[i] = totalSize;
            totalSize += static_cast<vk::DeviceSize>(subresources[i].size);
        }

        staging = createEmptyUploadBuffer(totalSize, "tmp_texture_upload",
                                          vk::BufferUsageFlagBits::eTransferSrc);

        void *mapped = staging.memory.mapMemory(0, totalSize);
        for (size_t i = 0; i < subresources.size(); ++i) {
            if (subresources[i].data != nullptr && subresources[i].size > 0) {
                std::memcpy(static_cast<uint8_t *>(mapped) + offsets[i], subresources[i].data,
                            subresources[i].size);
            }
        }
        staging.memory.unmapMemory();

        std::vector<vk::BufferImageCopy> regions;
        regions.reserve(subresources.size());
        for (size_t i = 0; i < subresources.size(); ++i) {
            regions.push_back(vk::BufferImageCopy{
                .bufferOffset = offsets[i],
                .bufferRowLength = 0,
                .bufferImageHeight = 0,
                .imageSubresource = subresources[i].subresource,
                .imageOffset = vk::Offset3D{0, 0, 0},
                .imageExtent = subresources[i].extent
            });
        }

        commandBuffer.copyBufferToImage(*staging.buffer, *texture.image,
                                        vk::ImageLayout::eTransferDstOptimal, regions);
    }

    const vk::ImageMemoryBarrier toShaderRead{
        .srcAccessMask = vk::AccessFlagBits::eTransferWrite,
        .dstAccessMask = vk::AccessFlagBits::eShaderRead,
        .oldLayout = vk::ImageLayout::eTransferDstOptimal,
        .newLayout = finalLayout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = *texture.image,
        .subresourceRange = range
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
                                  vk::PipelineStageFlagBits::eAllCommands,
                                  {}, {}, {}, toShaderRead);

    commandBuffer.end();

    app->getModuleVk()->getRaiiQueue().submit(vk::SubmitInfo{
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer
    });
    app->getModuleVk()->getRaiiQueue().waitIdle();

    texture.layout = finalLayout;
}

vk::raii::DeviceMemory ModuleResources::allocateImageMemory(
    const vk::raii::Image &image, vk::MemoryPropertyFlags properties) const {
    const vk::MemoryRequirements requirements = image.getMemoryRequirements();

    return vk::raii::DeviceMemory(app->getModuleVk()->getRaiiDevice(), vk::MemoryAllocateInfo{
        .allocationSize = requirements.size,
        .memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, properties)
    });
}

std::filesystem::path ModuleResources::findAssetPath(const std::filesystem::path &relative) {
#ifdef PLATFORM_ANDROID
    return relative;
#else
    const auto currentpath= std::filesystem::current_path();
    //already running from Game path
    if (currentpath.filename() == "Game")
        return  currentpath / relative;
    else {
        return  currentpath.parent_path().parent_path() / relative;
    }
#endif
}