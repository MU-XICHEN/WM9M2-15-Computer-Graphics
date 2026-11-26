#pragma once
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <string>
#include <unordered_map>
#include <memory>

#include "base/Singleton.h"

#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

enum class ShaderType
{
    Vertex,
    Pixel
};

class ShaderManager : public Singleton
{
public:
    ShaderManager() = default;
    virtual ~ShaderManager() = default;

    void startUp() override;
    void shutDown() override;

    ID3DBlob *load(ShaderType type, const std::string &name, const std::string &path);

private:
    ID3DBlob *loadCso(const std::string &key, const std::string &path);
    ID3DBlob *get(const std::string &key) const;
    std::unique_ptr<std::unordered_map<std::string, ComPtr<ID3DBlob>>> shaders_ = nullptr;
};

extern ShaderManager g_shader_manager;
