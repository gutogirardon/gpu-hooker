#define WIN32_LEAN_AND_MEAN
#include "gpu_hooker/framebuffer_capture.hpp"
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace gpu_hooker {

struct FramebufferCapture::Impl {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
};

FramebufferCapture::FramebufferCapture() : impl_(std::make_unique<Impl>()) {}

FramebufferCapture::~FramebufferCapture() = default;

bool FramebufferCapture::capture(FramebufferFrame& outFrame) {
    auto& impl = *impl_;
    outFrame = {};

    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &impl.device, &featureLevel, &impl.context);
    if (FAILED(hr)) return false;

    IDXGIDevice* dxgiDevice = nullptr;
    hr = impl.device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);
    if (FAILED(hr)) {
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    IDXGIAdapter* adapter = nullptr;
    hr = dxgiDevice->GetAdapter(&adapter);
    dxgiDevice->Release();
    if (FAILED(hr)) {
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    IDXGIOutput* output = nullptr;
    hr = adapter->EnumOutputs(0, &output);
    adapter->Release();
    if (FAILED(hr)) {
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    IDXGIOutput1* output1 = nullptr;
    hr = output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
    output->Release();
    if (FAILED(hr)) {
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    IDXGIOutputDuplication* duplication = nullptr;
    hr = output1->DuplicateOutput(impl.device, &duplication);
    output1->Release();
    if (FAILED(hr)) {
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    IDXGIResource* desktopResource = nullptr;
    DXGI_OUTDUPL_FRAME_INFO frameInfo;
    hr = duplication->AcquireNextFrame(1000, &frameInfo, &desktopResource);
    if (FAILED(hr)) {
        duplication->Release();
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    ID3D11Texture2D* desktopTexture = nullptr;
    hr = desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&desktopTexture);
    desktopResource->Release();
    if (FAILED(hr)) {
        duplication->ReleaseFrame();
        duplication->Release();
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    D3D11_TEXTURE2D_DESC desc;
    desktopTexture->GetDesc(&desc);

    D3D11_TEXTURE2D_DESC stagingDesc = {};
    stagingDesc.Width = desc.Width;
    stagingDesc.Height = desc.Height;
    stagingDesc.MipLevels = 1;
    stagingDesc.ArraySize = 1;
    stagingDesc.Format = desc.Format;
    stagingDesc.SampleDesc.Count = 1;
    stagingDesc.Usage = D3D11_USAGE_STAGING;
    stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    stagingDesc.BindFlags = 0;

    ID3D11Texture2D* stagingTexture = nullptr;
    hr = impl.device->CreateTexture2D(&stagingDesc, nullptr, &stagingTexture);
    if (FAILED(hr)) {
        desktopTexture->Release();
        duplication->ReleaseFrame();
        duplication->Release();
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    impl.context->CopyResource(stagingTexture, desktopTexture);
    desktopTexture->Release();
    duplication->ReleaseFrame();
    duplication->Release();

    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = impl.context->Map(stagingTexture, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) {
        stagingTexture->Release();
        impl.context->Release();
        impl.device->Release();
        impl.device = nullptr;
        impl.context = nullptr;
        return false;
    }

    outFrame.width = desc.Width;
    outFrame.height = desc.Height;
    outFrame.stride = mapped.RowPitch;
    outFrame.pixels.resize(mapped.RowPitch * desc.Height);
    memcpy(outFrame.pixels.data(), mapped.pData, outFrame.pixels.size());

    impl.context->Unmap(stagingTexture, 0);
    stagingTexture->Release();
    impl.context->Release();
    impl.device->Release();
    impl.device = nullptr;
    impl.context = nullptr;

    return true;
}

}
