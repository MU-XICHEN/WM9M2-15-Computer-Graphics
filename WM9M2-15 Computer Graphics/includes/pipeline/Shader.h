#pragma once
#include <d3dcompiler.h>
#include <d3d12shader.h>
#include <map>
#include <string>
#include <vector>

#include "pipeline/ConstantBuffer.h"

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

namespace Alder
{
    enum class ShaderType
    {
        Vertex,
        Pixel
    };

    class Shader
    {
    public:
        Shader(ShaderType type, ComPtr<ID3DBlob> bytecode);

        ID3DBlob *bytecode() const;
        ShaderType type() const;
        // update cb's variables.
        void updateConstant(const std::string &cbName, const std::string &varName, const void *data);
        void updateConstant(const std::string &varName, const void *data);
        void updateTexturePS(const std::string &name, unsigned int heapOffset) const;
        void apply(unsigned int slotBaseIndex);

        // read constant buffer layouts and texture registers from the bytecode.
        void reflect();

    private:
        ShaderType type_;
        ComPtr<ID3DBlob> bytecode_;
        // Note: currently, Shader only support single constant buffer in vector.
        // Because in loop of apply(), next one will override previous one immediately.
        std::vector<ConstantBuffer> constantBuffers_ = {};
        std::map<std::string, unsigned int> textureBindPoints_;
    };
}
