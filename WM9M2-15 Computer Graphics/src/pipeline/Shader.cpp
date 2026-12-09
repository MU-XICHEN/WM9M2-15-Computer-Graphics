#include "pipeline/Shader.h"
#include "pipeline/Pipeline.h"

#include <stdexcept>
#include <utility>

namespace Alder
{
    // Shader implementation

    Shader::Shader(ShaderType type, ComPtr<ID3DBlob> bytecode)
        : type_(type), bytecode_(std::move(bytecode)) {}

    ID3DBlob *Shader::bytecode() const
    {
        return bytecode_.Get();
    }

    void Shader::reflect()
    {
        ComPtr<ID3D12ShaderReflection> reflection;
        HRESULT hr = D3DReflect(bytecode_->GetBufferPointer(), bytecode_->GetBufferSize(), IID_PPV_ARGS(&reflection));
        if (FAILED(hr))
        {
            throw std::runtime_error("Failed to reflect shader");
        }

        D3D12_SHADER_DESC desc = {};
        hr = reflection->GetDesc(&desc);
        if (FAILED(hr))
        {
            throw std::runtime_error("Failed to read shader description");
        }

        // reflect constant buffers and their variables.
        for (unsigned int i = 0; i < desc.ConstantBuffers; ++i)
        {
            ID3D12ShaderReflectionConstantBuffer *cb = reflection->GetConstantBufferByIndex(i);
            D3D12_SHADER_BUFFER_DESC cbDesc = {};
            hr = cb->GetDesc(&cbDesc);
            if (FAILED(hr))
                throw std::runtime_error("Failed to reflect constant buffer");

            D3D12_SHADER_INPUT_BIND_DESC bindDesc = {};
            hr = reflection->GetResourceBindingDescByName(cbDesc.Name, &bindDesc);

            if (FAILED(hr))
                throw std::runtime_error("Failed to reflect resource binding description");

            /**
             * Currently pipeline only supports `registerCount()` constant buffer slots,
             * however, if user write a register larger than this in the shader, it will exceed the supported slots.
             */
            if (bindDesc.BindPoint >= registerCount())
                throw std::runtime_error("Constant buffer register exceeds root signature slot count");

            ConstantBuffer buffer;
            // create a constant buffer which describes the layout of the shader's constant buffer.
            for (unsigned int j = 0; j < cbDesc.Variables; ++j)
            {
                // iterate each variable in the constant buffer.
                D3D12_SHADER_VARIABLE_DESC vDesc = {};
                hr = cb->GetVariableByIndex(j)->GetDesc(&vDesc);
                if (FAILED(hr))
                    throw std::runtime_error("Failed to reflect constant buffer variable");

                ConstantBufferVariable bufferVariable = {vDesc.StartOffset, vDesc.Size};
                buffer.insertCbData(vDesc.Name, bufferVariable);
            }

            buffer.setName(cbDesc.Name);
            buffer.setBindPoint(bindDesc.BindPoint);
            buffer.init(cbDesc.Size);
            constantBuffers_.push_back(std::move(buffer));
        }

        // reflect textures and their bind points.
        for (unsigned int i = 0; i < desc.BoundResources; ++i)
        {
            D3D12_SHADER_INPUT_BIND_DESC bindDesc = {};
            hr = reflection->GetResourceBindingDesc(i, &bindDesc);
            if (FAILED(hr))
                throw std::runtime_error("Failed to reflect resource binding description");

            if (bindDesc.Type == D3D_SIT_TEXTURE)
                textureBindPoints_.emplace(bindDesc.Name, bindDesc.BindPoint);
        }
    }

    void Shader::updateConstant(const std::string &cbName, const std::string &varName, const void *data)
    {
        for (auto &cb : constantBuffers_)
        {
            if (cb.name() == cbName)
            {
                cb.update(varName, data);
            }
        }
    }

    void Shader::updateConstant(const std::string &varName, const void *data)
    {
        for (auto &cb : constantBuffers_)
        {
            cb.update(varName, data);
        }
    }

    void Shader::updateTexturePS(const std::string &name, unsigned int heapOffset) const
    {
        auto it = textureBindPoints_.find(name);
        if (it == textureBindPoints_.end())
            return;

        // place the texture at its reflected register relative to the table start.
        const auto handle = g_pipeline.srvHeap().getGPUHandle(heapOffset - it->second);
        g_pipeline.getCommandList()->SetGraphicsRootDescriptorTable(SRV_TABLE_SLOT_INDEX, handle);
    }

    void Shader::apply(unsigned int slotBaseIndex)
    {
        /**
         * Slot controls access to different constant buffers within a frame,
         * while `cb.next()` controls access to different constant buffers in subsequent frames.
         */
        for (auto &cb : constantBuffers_)
        {
            g_pipeline.getCommandList()->SetGraphicsRootConstantBufferView(slotBaseIndex + cb.bindPoint(), cb.getGPUAddress());
            /**
             * With double buffering, wait() in beginFrame() waits for frame N-2, not frame N-1.
             *
             * This means the GPU may not have finished drawing frame N-1 yet (or read its CB data),
             * while processing Frame N.
             *
             * If frame N writes to the same memory slot, it will overwrite the data for frame N-1.
             * So we call cb.next() to update offsetIndex_ and move to a new slot.
             */
            cb.next();
        }
    }
}
