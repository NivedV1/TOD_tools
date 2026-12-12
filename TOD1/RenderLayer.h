#pragma once
#include "Types.h"
#include "MemoryManager.h"

class FrameBuffer;

using Matrix = DirectX::XMMATRIX;

//  One render layer (frame buffer + view/projection state + clear
//  state). Allocated as an array by GfxInternal; per-layer accessors
//  live in GfxInternal.cpp. Moved out of GfxInternal.h into its own
//  header; GfxInternal.h includes this file.
#ifdef PLATFORM_LINUX
// These matrices are created and consumed by DirectXMath's SSE routines.
#pragma pack(push)
#pragma pack()
#endif
class RenderLayer
{
public:
    Vector3f            FrameResolution;
    FrameBuffer        *FrameBufferPtr;
    FrameBuffer        *_f10;
    uint32_t            _f14;
    Matrix              ViewMatrix;
    Matrix              MatrixUnk;
    uint32_t            _f98;
    Matrix              MatrixUnk_1;
    uint32_t            _fDC;
    union
    {
        struct
        {
            float         Fov;
            float         XYRatio;
            float         NearClip;
            float         FarClip;
        }                   ProjectionMatrixParams;

        Vector4f            ProjectionMatrixParamsVector;
    };
    ScreenResolution    ViewportResolution_1;
    ScreenResolution    ViewportResolution_2;
    uint32_t            ClearFlags;
    ColorRGB            ClearColor;

public:
    RenderLayer() = default;
    RenderLayer(const Vector3f& bufferSize); // @41FE80

    void* operator new(size_t size)
    {
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, 0);
        ptr = nullptr;
    }
};
#ifdef PLATFORM_LINUX
#pragma pack(pop)
static_assert(alignof(RenderLayer) >= alignof(Matrix), "Render layer matrices must be aligned");
#endif

//  NOTE: old class size with old 'D3DMATRIX' structs.
//ASSERT_CLASS_SIZE(RenderLayer, 276);
ASSERT_CLASS_SIZE(RenderLayer, 304);
