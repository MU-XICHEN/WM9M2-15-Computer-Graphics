#pragma once
#include <wrl/client.h>
#include <string>
#include <unordered_map>
#include <memory>

#include "base/Singleton.h"
#include "pipeline/Shader.h"

#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

/**
 * ShaderManager generates cso files while loading shaders.
 * If the timestamp of the source file is newer than the cached cso file , or the cso file does not exist,
 * it will recompile the shader.
 */
class ShaderManager : public Singleton
{
public:
    ShaderManager() = default;
    virtual ~ShaderManager() = default;

    void startUp() override;
    void shutDown() override;

    Shader *load(ShaderType type, const std::string &inputName, const std::string &path);

private:
    Shader *loadCso(ShaderType type, const std::string &key, const std::string &path);
    Shader *get(const std::string &key) const;
    std::unique_ptr<std::unordered_map<std::string, Shader>> shaders_ = nullptr;
};

extern ShaderManager g_shader_manager;
