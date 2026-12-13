#pragma once

#include <memory>
#include <string>

#include "model/Mesh.h"

namespace GEMLoader
{
    class GEMAnimation;
    struct GEMAnimationSequence;
}

namespace Alder
{
    class AnimatedModel
    {
    public:
        AnimatedModel();
        ~AnimatedModel();
        bool load(const std::string &filename, const std::string &texturePath);
        float duration(const std::string &clipName) const;
        // sample a clip validated by duration() after loading the model.
        void samplePose(const std::string &clipName, float time);
        const Matrix *boneMatrices() const { return boneMatrices_; }
        const AABB &localBounds() const { return localBounds_; }
        void draw(const Shader &pixelShader) const;

    private:
        // matches the vertex shader's bone palette.
        static constexpr std::size_t kMaxBones = 256;

        struct Submesh
        {
            Mesh mesh;
            const Texture *albedo;
        };

        const GEMLoader::GEMAnimationSequence *findClip(const std::string &name) const;

        std::vector<Submesh> submeshes_;
        AABB localBounds_;
        std::unique_ptr<GEMLoader::GEMAnimation> animation_;
        Matrix boneMatrices_[kMaxBones];
    };
}
