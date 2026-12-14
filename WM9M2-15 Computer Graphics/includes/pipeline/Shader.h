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
        explicit Shader(ComPtr<ID3DBlob> bytecode);

        ID3DBlob *bytecode() const;
        // update a named value in the constant buffers.
        void updateConstant(const std::string &varName, const void *data);
        void updateTexturePS(const std::string &name, unsigned int heapOffset) const;
        void apply(unsigned int slotBaseIndex);

        // read constant buffer layouts and texture registers from the bytecode.
        void reflect();

    private:
        ComPtr<ID3DBlob> bytecode_;
        // store the constant buffers found in the shader.
        std::vector<ConstantBuffer> constantBuffers_ = {};
        std::map<std::string, unsigned int> textureBindPoints_;
    };
}
