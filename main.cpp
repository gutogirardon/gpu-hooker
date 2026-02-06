#include "gpu_hooker/framebuffer_capture.hpp"
#include "gpu_hooker/png_writer.hpp"
#include "gpu_hooker/timestamp.hpp"
#include <windows.h>
#include <iostream>

int main() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    gpu_hooker::FramebufferCapture capture;
    gpu_hooker::FramebufferFrame frame;

    if (!capture.capture(frame)) {
        std::cerr << "Failed to capture framebuffer" << std::endl;
        CoUninitialize();
        return 1;
    }

    std::string filename = gpu_hooker::getTimestampFilename();
    gpu_hooker::PngWriter writer;

    if (!writer.write(filename, frame.pixels.data(), frame.width, frame.height, frame.stride)) {
        std::cerr << "Failed to save screenshot" << std::endl;
        CoUninitialize();
        return 1;
    }

    std::cout << "Screenshot saved: " << filename << std::endl;
    CoUninitialize();
    return 0;
}
