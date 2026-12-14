#include <map>
#include <cmath>
#include <filesystem>
#include <utility>

#include "model/AnimatedModel.h"
#include "GEM/GEMLoader.h"
#include "pipeline/Shader.h"
#include "texture/TextureManager.h"

namespace Alder
{
    namespace
    {
        Vec3 toVec3(const GEMLoader::GEMVec3 &v)
        {
            return {v.x, v.y, v.z};
        }

        Quaternion toQuaternion(const GEMLoader::GEMQuaternion &q)
        {
            return {q.q[0], q.q[1], q.q[2], q.q[3]};
        }

        Matrix toMatrix(const GEMLoader::GEMMatrix &m)
        {
            Matrix result;
            for (int i = 0; i < 16; ++i)
                result.m[i] = m.m[i];
            return result;
        }

        ANIMATED_VERTEX toAnimatedVertex(const GEMLoader::GEMAnimatedVertex &source)
        {
            ANIMATED_VERTEX vertex{
                .pos = toVec3(source.position),
                .normal = toVec3(source.normal),
                .tangent = {source.tangent.x, source.tangent.y, source.tangent.z, source.tangent.w},
                .tu = source.u,
                .tv = source.v,
            };

            // normalize the source weights before blending the bone transforms.
            const auto &weights = source.boneWeights;
            const float weightSum = weights[0] + weights[1] + weights[2] + weights[3];
            for (int i = 0; i < 4; ++i)
            {
                vertex.boneIds[i] = source.bonesIDs[i];
                vertex.boneWeights[i] = weights[i] / weightSum;
            }
            return vertex;
        }

        Matrix interpolateLocalTransform(const GEMLoader::GEMAnimationFrame &current,
                                         const GEMLoader::GEMAnimationFrame &next,
                                         std::size_t boneIndex, float blend)
        {
            const Vec3 pos = lerp(toVec3(current.positions[boneIndex]), toVec3(next.positions[boneIndex]), blend);
            const Quaternion rot = Quaternion::slerp(toQuaternion(current.rotations[boneIndex]),
                                                     toQuaternion(next.rotations[boneIndex]), blend);
            const Vec3 scale = lerp(toVec3(current.scales[boneIndex]), toVec3(next.scales[boneIndex]), blend);
            return Matrix::translation(pos) * rot.toMatrix() * Matrix::scaling(scale);
        }
    }

    AnimatedModel::AnimatedModel() = default;
    AnimatedModel::~AnimatedModel() = default;

    bool AnimatedModel::load(const std::string &filename, const std::string &texturePath)
    {
        if (!std::filesystem::is_regular_file(filename))
            return false;

        // load meshes and animation data from the GEM file.
        GEMLoader::GEMModelLoader loader;
        if (!loader.isAnimatedModel(filename))
            return false;

        std::vector<GEMLoader::GEMMesh> gemMeshes;
        auto animation = std::make_unique<GEMLoader::GEMAnimation>();
        loader.load(filename, gemMeshes, *animation);
        if (gemMeshes.empty() || animation->bones.size() > kMaxBones)
            return false;

        // build GPU submeshes, load textures, and compute local bounds.
        std::vector<Submesh> submeshes;
        AABB bounds;
        submeshes.reserve(gemMeshes.size());
        for (auto &gemMesh : gemMeshes)
        {
            const std::string albedoPath = texturePath.empty() ? gemMesh.material.find("albedo").getValue() : texturePath;
            const Texture *albedo = g_texture_manager.load(albedoPath);
            if (!albedo)
                return false;

            std::vector<ANIMATED_VERTEX> vertices;
            vertices.reserve(gemMesh.verticesAnimated.size());
            for (const auto &gemVertex : gemMesh.verticesAnimated)
            {
                const auto vertex = toAnimatedVertex(gemVertex);
                bounds.expand(vertex.pos);
                vertices.push_back(vertex);
            }

            auto &submesh = submeshes.emplace_back();
            const auto vertexCount = static_cast<int>(vertices.size());
            const auto indexCount = static_cast<int>(gemMesh.indices.size());
            submesh.mesh.init(vertices.data(), sizeof(ANIMATED_VERTEX), vertexCount,
                              gemMesh.indices.data(), indexCount);
            submesh.albedo = albedo;
        }

        // save loaded data once all submeshes succeed.
        animation_ = std::move(animation);
        submeshes_ = std::move(submeshes);
        localBounds_ = bounds;
        return true;
    }

    const GEMLoader::GEMAnimationSequence *AnimatedModel::findClip(const std::string &name) const
    {
        for (const auto &clip : animation_->animations)
        {
            if (clip.name == name)
                return &clip;
        }
        return nullptr;
    }

    float AnimatedModel::duration(const std::string &clipName) const
    {
        const auto *clip = findClip(clipName);
        return clip ? static_cast<float>(clip->frames.size()) / clip->ticksPerSecond : 0.0f;
    }

    void AnimatedModel::samplePose(const std::string &clipName, float time)
    {
        const auto &clip = *findClip(clipName);
        const auto frameCount = clip.frames.size();

        // loop the clip and use the fraction between frames to blend the poses.
        const float frame = std::fmod(time * clip.ticksPerSecond, static_cast<float>(frameCount));
        const auto frameIndex = static_cast<std::size_t>(frame);
        const float blend = frame - static_cast<float>(frameIndex);
        const auto nextIndex = frameIndex + 1 < frameCount ? frameIndex + 1 : frameIndex;
        const auto &currentFrame = clip.frames[frameIndex];
        const auto &nextFrame = clip.frames[nextIndex];

        // calculate each parent's pose before its children's poses.
        const auto &bones = animation_->bones;
        for (std::size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
        {
            const Matrix local = interpolateLocalTransform(currentFrame, nextFrame, boneIndex, blend);
            const int parentIndex = bones[boneIndex].parentIndex;
            if (parentIndex >= 0)
                boneMatrices_[boneIndex] = boneMatrices_[parentIndex] * local;
            else
                boneMatrices_[boneIndex] = local;
        }

        // once all poses are ready, build the matrices that move the mesh vertices.
        const Matrix globalInverse = toMatrix(animation_->globalInverse);
        for (std::size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
        {
            const Matrix inverseBind = toMatrix(bones[boneIndex].offset);
            boneMatrices_[boneIndex] = boneMatrices_[boneIndex] * inverseBind * globalInverse;
        }
    }

    void AnimatedModel::draw(const Shader &pixelShader) const
    {
        for (const auto &submesh : submeshes_)
        {
            pixelShader.updateTexturePS("tex", submesh.albedo->heapOffset());
            submesh.mesh.draw();
        }
    }
}
