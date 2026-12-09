#pragma once
#include <filesystem>
#include <vector>

#include "Globals.h"
#include "Module.h"

//forward declared, I needed to use the module alot so it made sense to have quick pointer.
class ModuleVulkan;

class ModuleResources : public Module {
public:
    [[nodiscard]] static std::filesystem::path findAssetPath(const std::filesystem::path &relative);

    //todo: maybe move this structs to a sperated header
    struct Buffer {
        // The memory must be declared before the buffer so the buffer is
        // destroyed (and move-assigned) before the memory it is bound to.
        vk::raii::DeviceMemory memory = nullptr;
        vk::raii::Buffer buffer = nullptr;
        vk::DeviceSize size = 0;
    };

    // GPU texture. Try to Mirror the ID3D12Resource returned by the DX12
    // with also the image view/sampler-side metadata Vulkan needs.
    struct Texture {
        // Declaration order matters: the view is destroyed first, then the
        // image, and finally the memory it is bound to.
        vk::raii::DeviceMemory memory = nullptr;
        vk::raii::Image image = nullptr;
        vk::raii::ImageView imageView = nullptr;
        vk::Format format = vk::Format::eUndefined;
        vk::Extent2D extent{};
        uint32_t mipLevels = 1;
        uint32_t arrayLayers = 1;
        vk::ImageLayout layout = vk::ImageLayout::eUndefined;

        [[nodiscard]] bool isValid() const { return *image != nullptr; }
        explicit operator bool() const { return isValid(); }
    };

    // CPU-side image, used by loadImage()/createTextureFromImage() for the
    // formats decoded with stb_image (png, jpg, tga, bmp, hdr...). DDS files
    // carry their own GPU format/layout, so they are loaded straight to the
    // GPU through the DDS loader instead of going through this struct.
    struct Image {
        uint32_t width = 0;
        uint32_t height = 0;
        vk::Format format = vk::Format::eUndefined;
        std::vector<uint8_t> pixels;

        [[nodiscard]] bool isValid() const {
            return width > 0 && height > 0 && !pixels.empty() && format != vk::Format::eUndefined;
        }

        explicit operator bool() const { return isValid(); }
    };

    bool init() override;

    bool cleanUp() override;

    // Host visible/coherent buffer with the data already copied into it.
    Buffer createUploadBuffer(const void *data, size_t size, const char *name = nullptr,
                              vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eTransferSrc |
                                                          vk::BufferUsageFlagBits::eVertexBuffer) const;

    // Empty host visible/coherent buffer.
    Buffer createEmptyUploadBuffer(size_t size, const char *name = nullptr,
                                   vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eTransferSrc |
                                                               vk::BufferUsageFlagBits::eVertexBuffer) const;

    // Device local buffer filled through a staging (upload) buffer, like the DX12 counterpart.
    Buffer createDefaultBuffer(const void *data, size_t size, const char *name = nullptr,
                               vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eVertexBuffer);

    // Empty device local buffer.
    Buffer createEmptyDefaultBuffer(size_t size, const char *name = nullptr,
                                    vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eVertexBuffer) const;

    // Loads a texture from disk and uploads it to device-local memory.
    // Supports .dds (through DDSTextureLoaderVk) as well as the common image
    // formats handled by stb_image (.png, .jpg, .tga, .bmp, .hdr...).
    [[nodiscard]] Texture loadTexture(const std::filesystem::path &fp, const char *name = nullptr) const;

    // Decodes a common image file into CPU memory. DDS files are not supported
    // here because they are loaded directly to the GPU by loadTexture().
    [[nodiscard]] Image loadImage(const std::filesystem::path &fp) const;

    // Uploads a CPU image (as returned by loadImage) to a device-local texture.
    [[nodiscard]] Texture createTextureFromImage(const Image &img, const char *name = nullptr) const;

private:
    // Description of one mip/array-layer/plane to upload, independent of where
    // it came from (DDS loader or stb_image).
    struct SubresourceData {
        const uint8_t *data = nullptr;
        size_t size = 0;
        vk::ImageSubresourceLayers subresource{};
        vk::Extent3D extent{};
    };

    [[nodiscard]] Texture loadDDSTexture(const std::filesystem::path &fp, const char *name) const;

    // Allocates/binds memory, uploads the subresources and creates the image view.
    [[nodiscard]] Texture finalizeTexture(Texture texture, vk::ImageType imageType,
                                          vk::ImageCreateFlags createFlags,
                                          vk::ImageAspectFlags aspectMask,
                                          const std::vector<SubresourceData> &subresources,
                                          const char *name) const;

    void uploadTexture(Texture &texture, vk::ImageAspectFlags aspectMask,
                       const std::vector<SubresourceData> &subresources) const;

    [[nodiscard]] vk::raii::DeviceMemory allocateImageMemory(
        const vk::raii::Image &image, vk::MemoryPropertyFlags properties) const;

    Buffer createBuffer(size_t size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties,
                        const char *name) const;

    [[nodiscard]] uint32_t findMemoryType(uint32_t typeBits, vk::MemoryPropertyFlags properties) const;

    void copyBuffer(const Buffer &src, const Buffer &dst, vk::DeviceSize size);

    void setName(vk::ObjectType objectType, uint64_t handle, const char *name) const;

    vk::raii::CommandPool commandPool = nullptr;
    vk::raii::CommandBuffers commandBuffers = nullptr;
};
