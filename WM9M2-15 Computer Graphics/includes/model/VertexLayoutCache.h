#pragma once

#include <GEHeader/GE_Math.h>
#include <d3d12.h>

namespace Alder
{
    struct STATIC_VERTEX
    {
        Vec3 pos;
        Vec3 normal;
        Vec4 tangent;
        float tu;
        float tv;
    };

    struct MeshInstance
    {
        Matrix world;
        float phase = 0.0f;
    };

    struct ANIMATED_VERTEX
    {
        Vec3 pos;
        Vec3 normal;
        Vec4 tangent;
        float tu;
        float tv;
        unsigned int boneIds[4];
        float boneWeights[4];
    };

    class VertexLayoutCache
    {
    public:
        static const D3D12_INPUT_LAYOUT_DESC getStaticLayout()
        {
            return {elements_, 4};
        }

        static const D3D12_INPUT_LAYOUT_DESC getInstancedLayout()
        {
            return {elements_, std::size(elements_)};
        }

        static D3D12_INPUT_LAYOUT_DESC getAnimatedLayout()
        {
            static constexpr D3D12_INPUT_ELEMENT_DESC elements[] = {
                elements_[0], elements_[1], elements_[2], elements_[3],
                {"BONEIDS", 0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                 D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                {"BONEWEIGHTS", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                 D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            };
            return {elements, std::size(elements)};
        }

    private:
        static constexpr D3D12_INPUT_ELEMENT_DESC elements_[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
             D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            // slot 1 advances once per instance and reads the world matrix row by row.
            {"WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
            {"WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
            {"WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
            {"WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
            {"PHASE", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
             D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
        };
    };
}
