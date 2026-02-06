#define WIN32_LEAN_AND_MEAN
#include "gpu_hooker/png_writer.hpp"
#include <windows.h>
#include <wincodec.h>

#pragma comment(lib, "windowscodecs.lib")

namespace gpu_hooker {

static std::wstring toWide(const std::string& str) {
    if (str.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring result(size - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, result.data(), size);
    return result;
}

bool PngWriter::write(const std::string& filepath,
                      const uint8_t* bgraPixels,
                      uint32_t width,
                      uint32_t height,
                      uint32_t strideBytes) {
    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory2, nullptr, CLSCTX_INPROC_SERVER,
        __uuidof(IWICImagingFactory), (void**)&factory);
    if (FAILED(hr)) {
        hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
            __uuidof(IWICImagingFactory), (void**)&factory);
    }
    if (FAILED(hr)) return false;

    std::wstring wpath = toWide(filepath);
    IWICStream* stream = nullptr;
    hr = factory->CreateStream(&stream);
    if (FAILED(hr)) {
        factory->Release();
        return false;
    }

    hr = stream->InitializeFromFilename(wpath.c_str(), GENERIC_WRITE);
    if (FAILED(hr)) {
        stream->Release();
        factory->Release();
        return false;
    }

    IWICBitmapEncoder* encoder = nullptr;
    hr = factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
    if (FAILED(hr)) {
        stream->Release();
        factory->Release();
        return false;
    }

    hr = encoder->Initialize(stream, WICBitmapEncoderNoCache);
    if (FAILED(hr)) {
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    IWICBitmapFrameEncode* frameEncode = nullptr;
    IPropertyBag2* options = nullptr;
    hr = encoder->CreateNewFrame(&frameEncode, &options);
    if (FAILED(hr)) {
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }
    if (options) options->Release();

    hr = frameEncode->Initialize(nullptr);
    if (FAILED(hr)) {
        frameEncode->Release();
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    hr = frameEncode->SetSize(width, height);
    if (FAILED(hr)) {
        frameEncode->Release();
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    hr = frameEncode->SetPixelFormat(&format);
    if (FAILED(hr)) {
        frameEncode->Release();
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    hr = frameEncode->WritePixels(height, strideBytes, strideBytes * height, (BYTE*)bgraPixels);
    if (FAILED(hr)) {
        frameEncode->Release();
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    hr = frameEncode->Commit();
    frameEncode->Release();
    if (FAILED(hr)) {
        encoder->Release();
        stream->Release();
        factory->Release();
        return false;
    }

    hr = encoder->Commit();
    encoder->Release();
    stream->Release();
    factory->Release();

    return SUCCEEDED(hr);
}

}
