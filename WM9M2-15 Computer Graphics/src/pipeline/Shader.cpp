#include "pipeline/Shader.h"
#include "pipeline/Pipeline.h"

#include <stdexcept>
#include <utility>

namespace Alder
{
    // Shader implementation

    Shader::Shader(ComPtr<ID3DBlob> bytecode)
        : bytecode_(std::move(bytecode)) {}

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

            // reject registers outside the available constant buffer slots.
            if (bindDesc.BindPoint >= registerCount())
                throw std::runtime_error("Constant buffer register exceeds root signature slot count");

            ConstantBuffer buffer;
            // store each shader variable's byte offset and size.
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

        const auto handle = g_pipeline.srvHeap().getGPUHandle(heapOffset);
        g_pipeline.getCommandList()->SetGraphicsRootDescriptorTable(SRV_TABLE_SLOT_INDEX + it->second, handle);
    }

    void Shader::apply(unsigned int slotBaseIndex)
    {
        // the root slot selects the shader buffer. cb.next() moves to the next data slot.
        for (auto &cb : constantBuffers_)
        {
            g_pipeline.getCommandList()->SetGraphicsRootConstantBufferView(slotBaseIndex + cb.bindPoint(), cb.getGPUAddress());
            // use a fresh slot for the next update. The GPU may still be reading this slot.
            cb.next();
        }
    }
}
