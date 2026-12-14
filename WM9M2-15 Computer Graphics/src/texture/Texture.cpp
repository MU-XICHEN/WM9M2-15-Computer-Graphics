#include <cstring>
#include <vector>

#include "texture/Texture.h"
#include "pipeline/Pipeline.h"
#include "render/ImageLoader.h"

namespace Alder
{
    bool Texture::load(const std::string &filename)
    {
        // load pixel data from disk.
        ImageData image(filename);

        if (!image.pixels)
        {
            return false;
        }

        // create the 2d texture resource on GPU memory.
        D3D12_HEAP_PROPERTIES heapProps = {};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapProps.CreationNodeMask = 1;
        heapProps.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC textureDesc = {};
        memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
        textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        textureDesc.Width = image.width;
        textureDesc.Height = image.height;
        textureDesc.DepthOrArraySize = 1;
        textureDesc.MipLevels = 1;
        textureDesc.Format = format_;
        textureDesc.SampleDesc.Count = 1;
        textureDesc.SampleDesc.Quality = 0;
        textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

        ID3D12Device *device = g_pipeline.device();
        HRESULT hr = device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &textureDesc,
                                                     D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&resource_));
        if (FAILED(hr))
        {
            return false;
        }

        // get the upload size and the byte offset between texture rows.
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
        UINT numRows = 0;
        UINT64 rowSizeInBytes = 0;
        UINT64 uploadSizeInBytes = 0;
        device->GetCopyableFootprints(&textureDesc, 0, 1, 0, &footprint, &numRows, &rowSizeInBytes, &uploadSizeInBytes);

        const auto uploadSize = static_cast<unsigned int>(uploadSizeInBytes);
        const auto rowSize = static_cast<std::size_t>(rowSizeInBytes);
        std::vector<unsigned char> uploadData(uploadSize);
        // copy the image rows into the CPU upload buffer.
        for (std::size_t row = 0; row < numRows; ++row)
        {
            // copy the pixel bytes and leave room for padding at the end of each row.
            std::memcpy(uploadData.data() + footprint.Offset + row * footprint.Footprint.RowPitch,
                        image.pixels.get() + row * rowSize, rowSize);
        }
        // upload the data from CPU memory to the GPU resource
        g_pipeline.uploadResource(resource_.Get(), uploadData.data(), uploadSize,
                                  D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);

        // keep the descriptor index for later GPU handle lookup
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = format_;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = textureDesc.MipLevels;

        // write srv to the descriptor heap
        // reserve the next descriptor slot and save its index.
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = g_pipeline.srvHeap().nextCPUHandle(heapOffset_);
        // create the shader resource view at the CPU handle.
        device->CreateShaderResourceView(resource_.Get(), &srvDesc, srvHandle);

        return true;
    }
}
