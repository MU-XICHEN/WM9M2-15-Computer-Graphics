#pragma once
#include <wrl/client.h>
#include <GEHeader/GE_Math.h>
#include "pipeline/Pipeline.h"
#include "pipeline/PSOManager.h"
#include "pipeline/ShaderManager.h"
#include "model/Mesh.h"

using Microsoft::WRL::ComPtr;

struct PRIM_VERTEX
{
    Vec3 position;
    Colour colour;
};

class DrawHolder
{
public:
    Mesh mesh_;
    Shader *vs_shader_ = nullptr;
    Shader *ps_shader_ = nullptr;

    float time_ = 0.0f;

    Matrix world_;
    Matrix viewProj_;

    STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
    {
        STATIC_VERTEX v;
        v.pos = p;
        v.normal = n;
        v.tangent = Vec4(0, 0, 0, 1.0f); // For now
        v.tu = tu;
        v.tv = tv;
        return v;
    }

    bool init()
    {
        vs_shader_ = g_shader_manager.load(ShaderType::Vertex, "test_shader.txt", "resources/shaders/");
        ps_shader_ = g_shader_manager.load(ShaderType::Pixel, "test_shader.txt", "resources/shaders/");

        if (!vs_shader_ || !ps_shader_)
            return false;

        std::vector<STATIC_VERTEX> vertices;
        vertices.push_back(addVertex(Vec3(-1, 0, -1), Vec3(0, 1, 0), 0, 0));
        vertices.push_back(addVertex(Vec3(1, 0, -1), Vec3(0, 1, 0), 1, 0));
        vertices.push_back(addVertex(Vec3(-1, 0, 1), Vec3(0, 1, 0), 0, 1));
        vertices.push_back(addVertex(Vec3(1, 0, 1), Vec3(0, 1, 0), 1, 1));
        std::vector<unsigned int> indices;
        indices.push_back(2);
        indices.push_back(1);
        indices.push_back(0);
        indices.push_back(1);
        indices.push_back(2);
        indices.push_back(3);
        mesh_.init(vertices, indices);

        g_pso_manager.createPSO("StaticModel", vs_shader_->bytecode(), ps_shader_->bytecode(), mesh_.inputLayoutDesc);
        return true;
    }

    void draw(float dt, int width, int height)
    {
        time_ += dt;

        g_pipeline.beginRenderPass();
        g_pso_manager.bind("StaticModel"); // set pso.

        Vec4 from = Vec4(11 * cos(time_), 5, 11 * sinf(time_), 1.0f);

        Vec4 cubePos = Vec4(0.0f, 0.0f, 0.0f, 1.0f);
        Vec4 up = Vec4(0.0f, 1.0f, 0.0f, 0.0f);

        // projection matrix
        const float fov = 52.0f * std::numbers::pi_v<float> / 180.0f;
        const Matrix projection = Matrix::createProjectiveMatrix(fov, static_cast<float>(width) / height, 0.1f, 100.0f);

        const Matrix view = Matrix::lookAt(from, cubePos, up);
        viewProj_ = projection * view;

        // world matrix: rotate, then translate.
        world_ = Matrix::translation(Vec3(cubePos.x, cubePos.y, cubePos.z)) * Matrix::rotationY(0.4f);

        vs_shader_->updateConstant("W", &world_);
        vs_shader_->updateConstant("VP", &viewProj_);

        vs_shader_->apply();
        mesh_.draw();
    }
};
