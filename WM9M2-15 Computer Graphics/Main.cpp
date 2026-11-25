#include <GEHeader/GE_Math.h>
#include <Windows.h>
#include <fstream>
#include <sstream>
#include "window/Window.h"
#include "base/Core.h"

// todo: remove
static std::string readFileTxt(const char *filename)
{
    std::ifstream file(filename);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

struct PRIM_VERTEX
{
    Vec3 position;
    Colour colour;
};

class ScreenSpaceTriangle
{
public:
    ID3D12Resource *vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vbView;

    D3D12_INPUT_ELEMENT_DESC inputLayout[2];
    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

    PSOManager psos;

    // note: resetcommendlist before this.
    void init(Core *core, void *vertices, int vertexSizeInBytes, int numVertices)
    {
        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC vbDesc = {};
        vbDesc.Width = numVertices * vertexSizeInBytes;
        vbDesc.Height = 1;
        vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        vbDesc.DepthOrArraySize = 1;
        vbDesc.MipLevels = 1;
        vbDesc.SampleDesc.Count = 1;
        vbDesc.SampleDesc.Quality = 0;
        vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        core->device()->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
                                                D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));

        core->uploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes,
                             D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
        vbView.StrideInBytes = vertexSizeInBytes;
        vbView.SizeInBytes = numVertices * vertexSizeInBytes;

        inputLayout[0] = {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
        inputLayout[1] = {"COLOUR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
                          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
        inputLayoutDesc.NumElements = 2;
        inputLayoutDesc.pInputElementDescs = inputLayout;
    }

    void draw(Core *core)
    {
        core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
        core->getCommandList()->DrawInstanced(3, 1, 0, 0);
    }
};

class SomethingToDraw
{
public:
    ID3DBlob *vertexShader;
    ID3DBlob *pixelShader;

    PSOManager psos;
    ScreenSpaceTriangle prim;

    void init(Core *core)
    {
        PRIM_VERTEX vertices[3];
        vertices[0].position = Vec3(0, 1.0f, 0);
        vertices[0].colour = Colour(0, 1.0f, 0);
        vertices[1].position = Vec3(-1.0f, -1.0f, 0);
        vertices[1].colour = Colour(1.0f, 0, 0);
        vertices[2].position = Vec3(1.0f, -1.0f, 0);
        vertices[2].colour = Colour(0, 0, 1.0f);

        prim.init(core, vertices, sizeof(PRIM_VERTEX), 3);

        std::string path = "C:\\dev\\WM9M2-15 Computer Graphics\\WM9M2-15 Computer Graphics\\shaders\\shaders.txt";
        std::string vertexShaderStr = readFileTxt(path.c_str());
        std::string pixelShaderStr = readFileTxt(path.c_str());

        ID3DBlob *status;
        HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
                                NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
        if (FAILED(hr))
        {
            MessageBoxA(NULL, (char *)status->GetBufferPointer(), "Vertex Shader Compilation Error", MB_OK);
            return;
        }

        hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
                        NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
        if (FAILED(hr))
        {
            MessageBoxA(NULL, (char *)status->GetBufferPointer(), "Pixel Shader Compilation Error", MB_OK);
            return;
        }

        psos.createPSO(core, "Triangle", vertexShader, pixelShader, prim.inputLayoutDesc);
    }

    void draw(Core *core)
    {
        core->beginRenderPass();
        psos.bind(core, "Triangle");
        prim.draw(core);
    }
};

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    Window window;
    window.create(800, 600, "My Window");

    Core core;
    core.init(window.hwnd(), window.width(), window.height());

    SomethingToDraw toDraw;
    toDraw.init(&core);

    while (true)
    {

        // record other rendering commands here.
        if (!window.processMessages())
            break;

        // wait for previous commands to complete, and
        // reset command lists for the new frame.
        core.beginFrame();

        toDraw.draw(&core);

        // run the command list and present the frame.
        core.finishFrame();
    }
    return 0;
}
