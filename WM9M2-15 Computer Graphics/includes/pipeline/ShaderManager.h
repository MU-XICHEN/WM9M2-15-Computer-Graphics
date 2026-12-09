#pragma once

#include <memory>
#include <string>

#include "base/Singleton.h"
#include "pipeline/Shader.h"

namespace Alder
{
    class ShaderManagerImpl;

    /**
     * ShaderManager generates cso files while loading shaders.
     * If the timestamp of the source file is newer than the cached cso file , or the cso file does not exist,
     * it will recompile the shader.
     */
    class ShaderManager : public Singleton
    {
    public:
        ShaderManager() noexcept;
        virtual ~ShaderManager();

        void startUp() override;
        void shutDown() override;

        Shader *load(ShaderType type, const std::string &inputName, const std::string &path);

    private:
        std::unique_ptr<ShaderManagerImpl> impl_ = nullptr;
    };

    extern ShaderManager g_shader_manager;
}
