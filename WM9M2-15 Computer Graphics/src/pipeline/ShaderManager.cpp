#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <wrl/client.h>

#include "pipeline/ShaderManager.h"

namespace Alder
{
    using Microsoft::WRL::ComPtr;

    class ShaderManagerImpl
    {
    public:
        Shader *loadCso(ShaderType type, const std::string &key, const std::string &path);
        Shader *get(const std::string &key);

        std::unordered_map<std::string, Shader> shaders_;
    };

    namespace
    {
        bool compileShader(const std::filesystem::path &txtPath, const char *entry, const char *target,
                           ComPtr<ID3DBlob> &bytecode);
    }

    ShaderManager::ShaderManager() noexcept = default;
    ShaderManager::~ShaderManager() = default;

    void ShaderManager::startUp()
    {
        impl_ = std::make_unique<ShaderManagerImpl>();
    }

    void ShaderManager::shutDown()
    {
        impl_.reset();
    }

    Shader *ShaderManagerImpl::loadCso(ShaderType type, const std::string &key, const std::string &path)
    {
        std::filesystem::path csoPath = std::filesystem::path(path) / (key + ".cso");
        if (!std::filesystem::exists(csoPath))
        {
            return nullptr;
        }

        ComPtr<ID3DBlob> bytecode;
        HRESULT hr = D3DReadFileToBlob(csoPath.c_str(), bytecode.GetAddressOf());
        if (FAILED(hr))
        {
            return nullptr;
        }

        Shader shader(type, std::move(bytecode));
        shader.reflect();
        auto result = shaders_.emplace(key, std::move(shader));
        return &result.first->second;
    }

    Shader *ShaderManager::load(ShaderType type, const std::string &inputName, const std::string &path)
    {
        const std::string name = std::filesystem::path(inputName).stem().string();
        const std::string key = name + "_" + (type == ShaderType::Vertex ? "vs" : "ps");
        // check if the shader is already loaded.
        if (Shader *shader = impl_->get(key))
        {
            return shader;
        }

        const std::filesystem::path filePath = std::filesystem::path(path) / inputName;
        const std::filesystem::path csoPath = std::filesystem::path(path) / (key + ".cso");
        const bool sourceIsNewer = std::filesystem::exists(filePath) &&
                                   std::filesystem::exists(csoPath) &&
                                   std::filesystem::last_write_time(filePath) > std::filesystem::last_write_time(csoPath);

        // use cached bytecode only when the source is not newer.
        if (!sourceIsNewer)
        {
            if (Shader *shader = impl_->loadCso(type, key, path))
                return shader;
        }

        // compile the shader from the source file when cached bytecode cannot be used.
        ComPtr<ID3DBlob> bytecode;
        switch (type)
        {
        case ShaderType::Vertex:
            if (!compileShader(filePath, "VS", "vs_5_0", bytecode))
                return nullptr;
            break;
        case ShaderType::Pixel:
            if (!compileShader(filePath, "PS", "ps_5_0", bytecode))
                return nullptr;
            break;
        }

        // write the compiled bytecode to the CSO file for next use.
        D3DWriteBlobToFile(bytecode.Get(), csoPath.c_str(), TRUE);

        Shader shader(type, std::move(bytecode));
        shader.reflect();
        auto result = impl_->shaders_.emplace(key, std::move(shader));
        return &result.first->second;
    }

    Shader *ShaderManagerImpl::get(const std::string &key)
    {
        auto it = shaders_.find(key);
        return it != shaders_.end() ? &it->second : nullptr;
    }

    namespace
    {
        bool compileShader(const std::filesystem::path &txtPath, const char *entry, const char *target,
                           ComPtr<ID3DBlob> &bytecode)
        {
            // read the shader source file into buffer
            std::string filePath = txtPath.string();
            std::ifstream txtFile(txtPath, std::ios::binary);
            if (!txtFile.is_open())
            {
                std::string message = "Failed to open shader file: " + filePath;
                MessageBoxA(NULL, message.c_str(), "Shader Error", MB_OK);
                return false;
            }

            std::stringstream buffer;
            buffer << txtFile.rdbuf();
            if (txtFile.bad())
            {
                std::string message = "Failed to read shader file: " + filePath;
                MessageBoxA(NULL, message.c_str(), "Shader Error", MB_OK);
                return false;
            }
            std::string source = buffer.str();

            // compile the shader source into bytecode
            ComPtr<ID3DBlob> status;
            HRESULT hr = D3DCompile(source.data(), source.size(), filePath.c_str(), NULL,
                                    D3D_COMPILE_STANDARD_FILE_INCLUDE, entry, target, 0, 0,
                                    bytecode.ReleaseAndGetAddressOf(), status.GetAddressOf());
            if (FAILED(hr))
            {
                std::string message = "Failed to compile shader: " + filePath + " (" + entry + ")";
                if (status)
                {
                    message += "\n";
                    message += static_cast<const char *>(status->GetBufferPointer());
                }
                MessageBoxA(NULL, message.c_str(), "Shader Compilation Error", MB_OK);
                return false;
            }

            return true;
        }
    }
}
