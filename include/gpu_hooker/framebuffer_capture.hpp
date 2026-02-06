#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace gpu_hooker {

/**
 * Frame captured at Framebuffer/Scan-out level.
 *
 * Capture level: DXGI Output Duplication - the surface presented by DWM
 * to the display engine. This is the same buffer being scanned out to
 * HDMI/DP. Everything on screen (overlays, HUDs, etc) is already composited.
 */
struct FramebufferFrame {
    std::vector<uint8_t> pixels;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t stride = 0;
};

/**
 * Captures the desktop at framebuffer/scan-out level using DXGI Output Duplication.
 * Captures the exact pixels sent to the display (post-DWM compositing).
 */
class FramebufferCapture {
public:
    FramebufferCapture();
    ~FramebufferCapture();

    FramebufferCapture(const FramebufferCapture&) = delete;
    FramebufferCapture& operator=(const FramebufferCapture&) = delete;

    bool capture(FramebufferFrame& outFrame);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
