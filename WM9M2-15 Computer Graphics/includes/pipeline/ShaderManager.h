#pragma once

#include <memory>
#include <string>

#include "base/Singleton.h"
#include "pipeline/Shader.h"

namespace Alder
{
    class ShaderManagerImpl;

    /**
     * load compiled shaders from the CSO cache.
     * recompile when the cache is missing or older than the source.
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
