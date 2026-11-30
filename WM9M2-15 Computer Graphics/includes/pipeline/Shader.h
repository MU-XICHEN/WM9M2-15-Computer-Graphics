#pragma once
#include <d3dcompiler.h>
#include <d3d12shader.h>
#include <vector>

#include "pipeline/ConstantBuffer.h"

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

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
    void apply(unsigned int slotBaseIndex = 0);

    /**
     * reflect() only fetch the layout of the shader's constant buffers,
     * after which shader's constantBuffers_ doesn't handle the actual GPU resource binding, only describes the layout.
     *
     * Should be updated by cb's updateConstant() method, and then attach to a slot by SetGraphicsRootConstantBufferView(...).
     */
    void reflect();

private:
    ShaderType type_;
    ComPtr<ID3DBlob> bytecode_;
    // Note: currently, Shader only support single constant buffer in vector.
    // Because in loop of apply(), next one will override previous one immediately.
    std::vector<ConstantBuffer> constantBuffers_ = {};
};
