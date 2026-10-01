#include "stdafx.h"
#include "fov.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <cmath>

namespace
{
    constexpr unsigned kNodeViewport  = 0x04;  // FSceneNode::Viewport
    constexpr unsigned kCameraFOV     = 0x200; // FCameraSceneNode::FOV, degrees
    constexpr unsigned kViewportSizeX = 0x7C;
    constexpr unsigned kViewportSizeY = 0x80;

    constexpr float kBaseAspect = 4.0f / 3.0f;
    constexpr float kDegToRad   = 3.14159265f / 180.0f;

    // FOV is horizontal, tuned for 4:3; narrower screens already gain vertical view
    void OnCameraSceneNode(SafetyHookContext& ctx)
    {
        char* node = reinterpret_cast<char*>(ctx.ebx);
        char* viewport = *reinterpret_cast<char**>(node + kNodeViewport);
        if (viewport == nullptr)
            return;

        const int w = *reinterpret_cast<int*>(viewport + kViewportSizeX);
        const int h = *reinterpret_cast<int*>(viewport + kViewportSizeY);
        if (w <= 0 || h <= 0)
            return;

        const float aspect = static_cast<float>(w) / static_cast<float>(h);
        float& fov = *reinterpret_cast<float*>(node + kCameraFOV);
        if (aspect <= kBaseAspect || !(fov > 0.0f && fov < 180.0f))
            return;

        fov = 2.0f * atanf(tanf(fov * 0.5f * kDegToRad) * aspect / kBaseAspect) / kDegToRad;
    }
}

void FieldOfView::Initialize()
{
    // mov [ebx+200h],ecx in the FCameraSceneNode ctor, hooked right after the FOV store
    if (uint8_t* result = Memory::PatternScan(g_GameDLLs.Engine, "89 8B 00 02 00 00 8B CB 89 42 04 89 72 08", "Camera FOV"))
    {
        static SafetyHookMid CameraFOVMidHook{};
        CameraFOVMidHook = safetyhook::create_mid(result + 6, &OnCameraSceneNode);
        LOG_HOOK(CameraFOVMidHook, "Camera FOV")
    }
}
