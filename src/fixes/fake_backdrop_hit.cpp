#include "stdafx.h"
#include "fake_backdrop_hit.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

namespace
{
    struct Vec3 { float x, y, z; };

    struct CheckResult // FCheckResult
    {
        void* next;
        void* actor;
        Vec3  location;
        Vec3  normal;
        void* primitive;
        float time;
        int   item; // BSP node index
        void* material;
        int   unknown[2];
    };
    static_assert(sizeof(CheckResult) == 0x38);

    constexpr unsigned kLevelModel      = 0x84;  // ULevel::Model
    constexpr unsigned kCollisionRadius = 0x1AC;
    constexpr unsigned kCollisionHeight = 0x1B0;
    constexpr unsigned kTraceExactNode  = 0x200; // resolves the coplanar node containing the hit point
    constexpr float    kTraceSlack      = 1.0f;

    using LineCheckFn = int(__thiscall*)(void* model, CheckResult* hit, void* owner, Vec3 end, Vec3 start, Vec3 extent, unsigned flags);
    LineCheckFn g_LineCheck = nullptr;

    // Box traces report the first node on the wall's plane, or the hull's parent node, so a plain wall can pass for a
    // fake backdrop. Only a zero-extent trace resolves the polygon that was hit.
    void ResolveHitNode(SafetyHookContext& ctx)
    {
        if (static_cast<int>(ctx.ecx) == -1)
            return;

        const char* actor = reinterpret_cast<const char*>(ctx.ebp);
        const CheckResult& hit = *reinterpret_cast<const CheckResult*>(ctx.ebx);
        const Vec3& start = hit.location;
        const Vec3& normal = hit.normal;
        const float reach = *reinterpret_cast<const float*>(actor + kCollisionRadius) * std::sqrt(normal.x * normal.x + normal.y * normal.y)
                          + *reinterpret_cast<const float*>(actor + kCollisionHeight) * std::abs(normal.z) + kTraceSlack;
        const Vec3 end = { start.x - normal.x * reach, start.y - normal.y * reach, start.z - normal.z * reach };

        CheckResult exact{};
        exact.item = -1;
        void* model = *reinterpret_cast<void* const*>(ctx.eax + kLevelModel);
        const bool missed = g_LineCheck(model, &exact, nullptr, end, start, Vec3{}, kTraceExactNode) != 0;
        ctx.ecx = missed ? -1 : exact.item;
    }
}

void FakeBackdropHit::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    static SafetyHookMid hitNode{};
    g_LineCheck = reinterpret_cast<LineCheckFn>(GetProcAddress(g_GameDLLs.Engine,
        "?LineCheck@UModel@@UAEHAAUFCheckResult@@PAVAActor@@VFVector@@22K@Z"));
    uint8_t* site = Memory::PatternScan(g_GameDLLs.Engine, "8B 4B 28 83 F9 FF 74 40", "Fake backdrop hit node");
    if (g_LineCheck != nullptr && site != nullptr)
        hitNode = safetyhook::create_mid(site + 3, &ResolveHitNode);

    spdlog::log(hitNode ? spdlog::level::info : spdlog::level::warn,
                "[FakeBackdropHit] Initialized (lineCheck={}, hitNode={})",
                g_LineCheck != nullptr ? "found" : "MISSING", hitNode ? "installed" : "FAILED");
}
