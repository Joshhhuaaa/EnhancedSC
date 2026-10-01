#include "stdafx.h"
#include "vision_grain.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    // Grain cell size: 1 = sized as at 480 lines, 0 = stock (cells shrink as the resolution grows)
    constexpr float  kGrainScale      = 1.0f;
    constexpr float  kReferenceHeight = 480.0f;
    constexpr double kStep            = 1.0 / 30.0;

    using FrandFn = float(__cdecl*)();
    FrandFn g_Frand = nullptr;

    double Now()
    {
        static const double frequency = []
        {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            return static_cast<double>(f.QuadPart);
        }();
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        return static_cast<double>(now.QuadPart) / frequency;
    }

    // The grain's random rotation and UV offset are redrawn every rendered frame, so it animates with the
    // frame rate. Each draw path asks for angle, V, U in that order; the angle call rolls new values at 30 Hz.
    struct Cluster
    {
        float  v[3] = {};
        double last = -1.0;

        void Refresh()
        {
            const double now = Now();
            if (last >= 0.0)
            {
                const double elapsed = now - last;
                if (elapsed < kStep)
                    return;
                last += static_cast<double>(static_cast<int64_t>(elapsed / kStep)) * kStep;
            }
            else
                last = now;
            v[0] = g_Frand();
            v[1] = g_Frand();
            v[2] = g_Frand();
        }
    };

    // 0 night vision (shader), 1 night vision (fixed function), 2/3 the two thermal draw paths
    Cluster g_Clusters[4];

    template <int C, int I>
    float __cdecl HeldFrand()
    {
        if constexpr (I == 0)
            g_Clusters[C].Refresh();
        return g_Clusters[C].v[I];
    }

    template <int C, int I>
    FrandFn g_Slot = &HeldFrand<C, I>;

    // `call dword ptr [__imp_appFrand]`: point the operand at our slot instead
    template <int C, int I>
    bool Redirect(uint8_t* call)
    {
        if (call[0] != 0xFF || call[1] != 0x15 || **reinterpret_cast<FrandFn**>(call + 2) != g_Frand)
            return false;
        Memory::Write<FrandFn*>(reinterpret_cast<uintptr_t>(call + 2), &g_Slot<C, I>);
        return true;
    }

    template <int C>
    int RedirectCluster(uint8_t* angle, uint8_t* v, uint8_t* u)
    {
        return Redirect<C, 0>(angle) + Redirect<C, 1>(v) + Redirect<C, 2>(u);
    }

    float Blend(float stock, float referenced)
    {
        return stock + (referenced - stock) * kGrainScale;
    }

    // Tile counts are viewport size / noise texture size; scale them as if the viewport were 480 lines tall
    void ScaleNightVisionGrain(SafetyHookContext& ctx)
    {
        const int height = *reinterpret_cast<int*>(ctx.esp + 0xCD0);
        if (height <= 0)
            return;
        const float scale = Blend(1.0f, kReferenceHeight / static_cast<float>(height));
        *reinterpret_cast<float*>(ctx.esp + 0x14) *= scale; // V tiles
        *reinterpret_cast<float*>(ctx.esp + 0x28) *= scale; // U tiles
    }

    void ScaleThermalGrainHeight(SafetyHookContext& ctx) // eax = viewport SizeY
    {
        ctx.eax = static_cast<uintptr_t>(Blend(static_cast<float>(ctx.eax), kReferenceHeight));
    }

    void ScaleThermalGrainWidth(SafetyHookContext& ctx) // eax = SizeX, edx = viewport
    {
        const int height = *reinterpret_cast<int*>(ctx.edx + 0x80);
        if (height <= 0)
            return;
        const float width = static_cast<float>(ctx.eax);
        const int scaled = static_cast<int>(Blend(width, width * kReferenceHeight / static_cast<float>(height)));
        ctx.eax = static_cast<uintptr_t>((std::max)(scaled, 1));
    }

    bool ResolveFrand()
    {
        if (g_Frand == nullptr && g_GameDLLs.Core != nullptr)
            g_Frand = reinterpret_cast<FrandFn>(GetProcAddress(g_GameDLLs.Core, "?appFrand@@YAMXZ"));
        return g_Frand != nullptr;
    }
}

void VisionGrain::Initialize()
{
    if (g_GameDLLs.Engine == nullptr || !ResolveFrand())
    {
        spdlog::warn("[VisionGrain] Engine or appFrand missing, thermal grain not installed");
        return;
    }

    static SafetyHookMid heightHooks[2]{};
    static SafetyHookMid widthHooks[2]{};
    const auto scale = Memory::PatternScanAll(g_GameDLLs.Engine, "8B 82 80 00 00 00 99 F7 F9 8D 4C 24 30");
    for (size_t i = 0; i < scale.size() && i < 2; ++i)
    {
        heightHooks[i] = safetyhook::create_mid(scale[i] + 0x06, &ScaleThermalGrainHeight);
        widthHooks[i]  = safetyhook::create_mid(scale[i] + 0x3C, &ScaleThermalGrainWidth);
    }

    const auto angle = Memory::PatternScanAll(g_GameDLLs.Engine, "89 4A 4C FF 15 ?? ?? ?? ?? A1");
    const auto uv = Memory::PatternScanAll(g_GameDLLs.Engine,
        "D9 5C 24 28 FF 15 ?? ?? ?? ?? D8 4C 24 28 51 D9 1C 24 FF 15 ?? ?? ?? ??");
    int redirected = 0;
    if (angle.size() == 2 && uv.size() == 2)
    {
        redirected += RedirectCluster<2>(angle[0] + 0x03, uv[0] + 0x04, uv[0] + 0x12);
        redirected += RedirectCluster<3>(angle[1] + 0x03, uv[1] + 0x04, uv[1] + 0x12);
    }

    spdlog::log(scale.size() == 2 && redirected == 6 ? spdlog::level::info : spdlog::level::warn,
                "[VisionGrain] Thermal: {} scale sites, {}/6 frand sites", scale.size(), redirected);
}

void VisionGrain::InitD3DDrvHooks()
{
    if (g_GameDLLs.D3DDrv == nullptr || !ResolveFrand())
        return;

    static SafetyHookMid scaleHook{};
    int redirected = 0;
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.D3DDrv,
            "D9 5C 24 14 FF 15 ?? ?? ?? ?? D9 5C 24 10 FF 15 ?? ?? ?? ?? D8 4C 24 14 D9 5C 24 24 FF 15 ?? ?? ?? ?? D8 4C 24 28",
            "Night vision grain"))
    {
        // Redirect before the mid hook copies the angle call
        redirected += RedirectCluster<0>(p + 0x04, p + 0x0E, p + 0x1C);
        scaleHook = safetyhook::create_mid(p + 0x04, &ScaleNightVisionGrain);
    }
    // Fixed-function path (GeForce 2 class hardware, EmulateGF2Mode=1)
    if (uint8_t* p = Memory::PatternScan(g_GameDLLs.D3DDrv,
            "D9 5C 24 28 FF 15 ?? ?? ?? ?? D9 5C 24 1C FF 15 ?? ?? ?? ?? D8 4C 24 28 D9 5C 24 7C FF 15 ?? ?? ?? ?? D8 4C 24 14",
            "Night vision grain (fixed function)"))
        redirected += RedirectCluster<1>(p + 0x04, p + 0x0E, p + 0x1C);

    spdlog::log(scaleHook && redirected == 6 ? spdlog::level::info : spdlog::level::warn,
                "[VisionGrain] Night vision: scale hook={}, {}/6 frand sites", scaleHook ? "installed" : "FAILED",
                redirected);
}
