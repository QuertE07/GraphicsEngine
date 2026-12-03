#include "pch.h"
#include "Renderer.h"
#include "Model.h"
#include "Math/Transform.h"
#include "Math/MathUtils.h"
#include "Texture.h"
#include "Pipeline.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "MaterialInstance.h"

bool gl::Renderer::Initialize(const char* name, int width, int height)
{
    SDL_Init(SDL_INIT_VIDEO);
    m_width = width;
    m_height = height;

    m_window = SDL_CreateWindow(name, m_width, m_height, 0);
    if (m_window == nullptr) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }

    SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL;
    SDL_SetHint(SDL_HINT_GPU_DRIVER, "vulkan");
    m_gpuDevice = SDL_CreateGPUDevice(formats, true, NULL);
    if (!m_gpuDevice)
    {
        std::cerr << "Failed to create GPU Device: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(m_window);
        SDL_Quit();
        return false;
    }

    SDL_ClaimWindowForGPUDevice(m_gpuDevice, m_window);

    std::cout << "GPU Driver Initialized: " << SDL_GetGPUDeviceDriver(m_gpuDevice) << std::endl;

    if (!TTF_Init()) {
        std::cerr << "TTF_Init Error: " << SDL_GetError() << std::endl;
        return false;
    }

    CreateDepthBuffer();

    return true;
}

void gl::Renderer::Shutdown()
{
    TTF_Quit();
    SDL_DestroyRenderer(m_renderer);
    SDL_DestroyWindow(m_window);
    SDL_Quit();
}

void gl::Renderer::Clear() const
{
    SDL_RenderClear(m_renderer);
}

void gl::Renderer::Present() const
{
    SDL_RenderPresent(m_renderer);
}

bool gl::Renderer::BeginFrame()
{
    m_commandBuffer = SDL_AcquireGPUCommandBuffer(m_gpuDevice);
    if (!m_commandBuffer)
    {
        std::cerr << "Could not acquire command buffer: " << SDL_GetError() << std::endl;
        return false;
    }

    m_swapchainTexture = nullptr;

    if (!SDL_WaitAndAcquireGPUSwapchainTexture(m_commandBuffer, m_window, &m_swapchainTexture, nullptr, nullptr))
    {
        std::cerr << "Could not acquire swapchain texture: " << SDL_GetError() << std::endl;
        return false;
    }

    if (!m_swapchainTexture)
    {
        SDL_SubmitGPUCommandBuffer(m_commandBuffer);
        return false;
    }

    return true;
}

bool gl::Renderer::EndFrame()
{
    EndRenderPass();

    if (!SDL_SubmitGPUCommandBuffer(m_commandBuffer))
    {
        std::cerr << "Could not submit command buffer: " << SDL_GetError() << std::endl;
        return false;
    }
    m_commandBuffer = nullptr;
    m_swapchainTexture = nullptr;
    return true;
}

void gl::Renderer::BeginRenderPass()
{
    if (m_swapchainTexture != nullptr)
    {
        // configure the color target attachments (This handles clearing the screen)
        SDL_GPUColorTargetInfo color_target_info{};
        color_target_info.texture = m_swapchainTexture;
        color_target_info.clear_color = SDL_FColor{ m_clearColor.r, m_clearColor.g, m_clearColor.b, 1.0f };
        color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        color_target_info.store_op = SDL_GPU_STOREOP_STORE;

        // configure the depth target (This handles the depth sorting)
        SDL_GPUDepthStencilTargetInfo depth_target_info = {};
        depth_target_info.texture = m_depthTexture;
        depth_target_info.clear_depth = 1.0f;
        depth_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        depth_target_info.store_op = SDL_GPU_STOREOP_DONT_CARE;
        depth_target_info.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depth_target_info.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

        m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &color_target_info, 1, &depth_target_info);
    }
}

void gl::Renderer::BeginRenderPass(Texture& colorTexture, Texture& depthTexture)
{
    if (m_swapchainTexture != nullptr)
    {
        // configure the color target attachments (This handles clearing the screen)
        SDL_GPUColorTargetInfo color_target_info{};
        color_target_info.texture = colorTexture.GetGPUTexture();
        color_target_info.clear_color = SDL_FColor{ m_clearColor.r, m_clearColor.g, m_clearColor.b, 1.0f };
        color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        color_target_info.store_op = SDL_GPU_STOREOP_STORE;

        // configure the depth target (This handles the depth sorting)
        SDL_GPUDepthStencilTargetInfo depth_target_info = {};
        depth_target_info.texture = depthTexture.GetGPUTexture();
        depth_target_info.clear_depth = 1.0f;
        depth_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        depth_target_info.store_op = SDL_GPU_STOREOP_DONT_CARE;
        depth_target_info.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depth_target_info.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

        m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &color_target_info, 1, &depth_target_info);
    }
}

void gl::Renderer::EndRenderPass()
{
    if (m_renderPass)
    {
        SDL_EndGPURenderPass(m_renderPass);
        m_renderPass = nullptr;
    }
}

void gl::Renderer::SetColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a) const
{
    SDL_SetRenderDrawColor(m_renderer, r, g, b, a);
}

void gl::Renderer::SetColor(float r, float g, float b, float a) const
{
    SDL_SetRenderDrawColorFloat(m_renderer, r, g, b, a);
}

void gl::Renderer::SetColor(const glm::vec3& color) const
{
    SDL_SetRenderDrawColorFloat(m_renderer, color.r, color.g, color.b, 1.0f);
}

void gl::Renderer::DrawPoint(float x, float y) const
{
    SDL_RenderPoint(m_renderer, x, y);
}

void gl::Renderer::DrawLine(float x1, float y1, float x2, float y2) const
{
    SDL_RenderLine(m_renderer, x1, y1, x2, y2);
}

void gl::Renderer::DrawFillRect(float x, float y, float w, float h) const
{
    SDL_FRect rect{ x, y, w, h };
    SDL_RenderFillRect(m_renderer, &rect);
}

void gl::Renderer::DrawRect(float x, float y, float w, float h) const
{
    SDL_FRect rect{ x, y, w, h };
    SDL_RenderRect(m_renderer, &rect);
}

void gl::Renderer::DrawDebugText(float x, float y, const char* text) const
{
    SDL_RenderDebugText(m_renderer, x, y, text);
}

void gl::Renderer::SetPipeline(const Pipeline& pipeline) const
{
    // bind the pipeline to the current render pass with SDL_BindGPUGraphicsPipeline(renderPass, gpuPipeline)
    // the pipeline sets the shaders and render settings used by the draw calls that follow
    // use pipeline.GetGPUPipeline() to get the sdl pipeline
    SDL_BindGPUGraphicsPipeline(m_renderPass, pipeline.m_gpuPipeline);
}

void gl::Renderer::SetVertexBuffer(const VertexBuffer& vertexBuffer) const
{
    // describe which buffer to bind and where to start reading from
    SDL_GPUBufferBinding binding{
        .buffer = vertexBuffer.m_gpuBuffer, // todo: the vertex buffer's gpu buffer
        .offset = 0   // start reading at the beginning of the buffer
    };

    // bind the vertex buffer to the current render pass with SDL_BindGPUVertexBuffers()
    // the draw calls that follow read their vertices from this buffer
    // parameters:
    //   render pass   - the current render pass (m_renderPass)
    //   first slot    - 0, matches the buffer slot set in Pipeline::AddVertexBuffer()
    //   bindings      - pointer to the binding above
    //   binding count - 1, we are binding one buffer
    SDL_BindGPUVertexBuffers(m_renderPass, 0, &binding, 1);
}

void gl::Renderer::SetIndexBuffer(const IndexBuffer& indexBuffer) const
{
    // describe which buffer to bind and where to start reading from
    SDL_GPUBufferBinding binding{
        .buffer = indexBuffer.m_gpuBuffer, // todo: the index buffer's gpu buffer
        .offset = 0   // start reading at the beginning of the buffer
    };

    // bind the index buffer to the current render pass with SDL_BindGPUIndexBuffer()
    // the draw calls that follow read their indices from this buffer
    // parameters:
    //   render pass   - the current render pass (m_renderPass)
    //   bindings      - pointer to the binding above
    SDL_BindGPUIndexBuffer(m_renderPass, &binding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
}

void gl::Renderer::Draw(uint32_t vertexCount)
{
    // draw using the currently bound pipeline and vertex buffer with SDL_DrawGPUPrimitives()
    // parameters:
    //   render pass    - the current render pass (m_renderPass)
    //   vertex count   - the number of vertices to draw (vertexCount)
    //   instance count - 1, draw one copy (more than 1 is used for instancing)
    //   first vertex   - 0, start at the first vertex in the buffer
    //   first instance - 0, start at the first instance
    SDL_DrawGPUPrimitives(m_renderPass, vertexCount, 1, 0, 0);
}

void gl::Renderer::DrawIndex(const IndexBuffer& indexBuffer) const
{
    SDL_DrawGPUIndexedPrimitives(m_renderPass, indexBuffer.GetIndexCount(), 1, 0, 0, 0);
}

void gl::Renderer::SetVertexUniform(UniformSlot slot, const void* data, uint32_t size) const
{
    SDL_PushGPUVertexUniformData(m_commandBuffer, (uint32_t)slot, data, size);
}

void gl::Renderer::SetFragmentUniform(UniformSlot slot, const void* data, uint32_t size) const
{
    SDL_PushGPUFragmentUniformData(m_commandBuffer, (uint32_t)slot, data, size);
}

void gl::Renderer::SetFragmentTexture(uint32_t slot, const Texture& texture)
{
    SDL_GPUTextureSamplerBinding binding
    {
        .texture = texture.GetGPUTexture(),
        .sampler = texture.GetGPUSampler()
    };

    SDL_BindGPUFragmentSamplers(m_renderPass, slot, &binding, 1);
}

void gl::Renderer::SetMaterial(const MaterialInstance& materialInstance) const
{
    SetPipeline(materialInstance.GetMaterial().GetPipeline());
    materialInstance.Bind(m_commandBuffer, m_renderPass);
}

void gl::Renderer::CreateDepthBuffer()
{
    SDL_GPUTextureCreateInfo depthInfo{
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width = (uint32_t)m_width,
        .height = (uint32_t)m_height,
        .layer_count_or_depth = 1,
        .num_levels = 1,
        .sample_count = SDL_GPU_SAMPLECOUNT_1
    };

    m_depthTexture = SDL_CreateGPUTexture(m_gpuDevice, &depthInfo);
}
