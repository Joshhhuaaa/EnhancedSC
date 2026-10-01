#include "stdafx.h"
#include "softbody_tick.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

#include <unordered_map>

namespace
{
    constexpr unsigned kActorSoftBody  = 0x2A8; // AESoftBodyActor -> UESoftBody
    constexpr unsigned kActorLevel     = 0x6C;
    constexpr unsigned kActorLocation  = 0xD4;
    constexpr unsigned kActorRotation  = 0xE0;
    constexpr unsigned kLevelTime      = 0x3C4; // ALevelInfo::TimeSeconds

    constexpr unsigned kBodyCachedRot  = 0x7C;  // owner transform cached at the end of the last Update
    constexpr unsigned kBodyCachedLoc  = 0x88;
    constexpr unsigned kBodyVerts      = 0x94;
    constexpr unsigned kBodyVertCount  = 0x98;
    constexpr unsigned kBodyLastRender = 0x150; // -10 from the ctor, refreshed by Render
    constexpr unsigned kBodySmoothedDt = 0x158;

    constexpr unsigned kVertStride  = 0x48;
    constexpr unsigned kVertPos     = 0x04;
    constexpr unsigned kVertPrevPos = 0x10; // Verlet: velocity is pos - prevPos
    constexpr unsigned kVertImpulse = 0x34;

    constexpr unsigned kBodyTick              = 0x84 / 4; // vtable slots
    constexpr unsigned kBodyUpdateBuffers     = 0x74 / 4;
    constexpr unsigned kBodyUpdateAttachments = 0xB8 / 4;
    constexpr unsigned kBodyUpdateBounds      = 0xBC / 4;

    constexpr float kFixedDt  = 1.0f / 30.0f;
    constexpr float kMinDt    = 1.0f / 1000.0f;
    constexpr int   kMaxSteps = 8;

    float g_FixedDt = kFixedDt; // UESoftBody::Update reads its delta from here
    float* g_TickFadeOut = nullptr;

    using ActorTickFn = int(__thiscall*)(void* actor, float deltaTime, int tickType);
    ActorTickFn g_ActorTick = nullptr;

    float g_Accumulator = 0.0f;
    int   g_Steps       = 0;
    float g_Alpha       = 0.0f;

    struct State
    {
        std::vector<float> back;  // t - 1/30
        std::vector<float> front; // t
        int nVerts = 0;
    };

    // Keyed by UESoftBody. A new body at a reused address starts dormant, which erases the old entry first
    std::unordered_map<void*, State> g_States;

    template <typename T>
    T& At(void* object, unsigned offset)
    {
        return *reinterpret_cast<T*>(static_cast<char*>(object) + offset);
    }

    float* VertPos(void* verts, int i)
    {
        return reinterpret_cast<float*>(static_cast<char*>(verts) + i * kVertStride + kVertPos);
    }

    // UESoftBody::Tick only updates while Level.TimeSeconds < tickFadeOut + lastRenderTime
    bool IsSimulating(void* actor, void* body)
    {
        void* level = At<void*>(actor, kActorLevel);
        return level != nullptr
            && At<float>(level, kLevelTime) < (g_TickFadeOut != nullptr ? *g_TickFadeOut : 5.0f) + At<float>(body, kBodyLastRender);
    }

    // Everything stored while dormant is released on the first Update: the owner's transform change since the
    // cached one becomes an impulse on every vertex, plus any pos/prevPos delta or leftover impulse. Start at rest.
    void NeutraliseStoredEnergy(void* actor, void* body, void* verts, int n)
    {
        memcpy(static_cast<char*>(body) + kBodyCachedRot, static_cast<char*>(actor) + kActorRotation, 12);
        memcpy(static_cast<char*>(body) + kBodyCachedLoc, static_cast<char*>(actor) + kActorLocation, 12);
        for (int i = 0; i < n; ++i)
        {
            char* vert = static_cast<char*>(verts) + i * kVertStride;
            memcpy(vert + kVertPrevPos, vert + kVertPos, 12);
            memset(vert + kVertImpulse, 0, 12);
        }
    }

    void Capture(void* verts, int n, std::vector<float>& out)
    {
        out.resize(n * 3);
        for (int i = 0; i < n; ++i)
            memcpy(&out[i * 3], VertPos(verts, i), 12);
    }

    void Restore(void* verts, int n, const std::vector<float>& in)
    {
        for (int i = 0; i < n; ++i)
            memcpy(VertPos(verts, i), &in[i * 3], 12);
    }

    void Lerp(void* verts, int n, const std::vector<float>& a, const std::vector<float>& b, float t)
    {
        for (int i = 0; i < n; ++i)
        {
            float* p = VertPos(verts, i);
            for (int k = 0; k < 3; ++k)
                p[k] = a[i * 3 + k] + t * (b[i * 3 + k] - a[i * 3 + k]);
        }
    }

    void CallSlot(void* body, unsigned slot)
    {
        reinterpret_cast<void(__thiscall*)(void*)>((*reinterpret_cast<void***>(body))[slot])(body);
    }

    void Substep(void* body)
    {
        At<float>(body, kBodySmoothedDt) = kFixedDt;
        CallSlot(body, kBodyTick);
    }

    // AESoftBodyActor::Tick: run the cloth in fixed 30 Hz steps and render it interpolated between the last two
    safetyhook::InlineHook g_TickHook{};
    int __fastcall Tick_Hook(void* actor, void* /*edx*/, float deltaTime, int tickType)
    {
        void* body = At<void*>(actor, kActorSoftBody);
        void* verts = body != nullptr ? At<void*>(body, kBodyVerts) : nullptr;
        const int n = body != nullptr ? At<int>(body, kBodyVertCount) : 0;
        if (verts == nullptr || n <= 0)
            return g_TickHook.thiscall<int>(actor, deltaTime, tickType);

        if (!IsSimulating(actor, body))
        {
            g_States.erase(body);
            return g_TickHook.thiscall<int>(actor, deltaTime, tickType);
        }

        State& state = g_States[body];
        if (state.nVerts != n)
        {
            NeutraliseStoredEnergy(actor, body, verts, n);
            state.nVerts = n;
            Capture(verts, n, state.back);
            Substep(body);
            Capture(verts, n, state.front);
        }

        Restore(verts, n, state.front);
        for (int i = 0; i < g_Steps; ++i)
        {
            state.back = state.front;
            Substep(body);
            Capture(verts, n, state.front);
        }
        Lerp(verts, n, state.back, state.front, g_Alpha);

        // Rendering, attachments and culling bounds follow the interpolated positions
        CallSlot(body, kBodyUpdateAttachments);
        CallSlot(body, kBodyUpdateBounds);
        CallSlot(body, kBodyUpdateBuffers);

        // AActor::Tick without the body's own Tick
        return g_ActorTick(actor, deltaTime, tickType);
    }

    void ClearStates(SafetyHookContext& /*ctx*/)
    {
        g_States.clear();
    }
}

void SoftbodyTick::Advance(float deltaTime)
{
    if (!g_TickHook)
        return;
    g_Accumulator += (deltaTime > kMinDt) ? deltaTime : kMinDt;
    g_Steps = 0;
    while (g_Accumulator >= kFixedDt)
    {
        g_Accumulator -= kFixedDt;
        if (++g_Steps >= kMaxSteps)
        {
            g_Accumulator = 0.0f; // drop the backlog after a load or hitch instead of bursting substeps
            break;
        }
    }
    g_Alpha = g_Accumulator / kFixedDt;
}

void SoftbodyTick::Initialize()
{
    if (g_GameDLLs.Engine == nullptr)
        return;

    g_ActorTick = reinterpret_cast<ActorTickFn>(GetProcAddress(g_GameDLLs.Engine, "?Tick@AActor@@UAEHMW4ELevelTick@@@Z"));
    g_TickFadeOut = reinterpret_cast<float*>(GetProcAddress(g_GameDLLs.Engine, "?tickFadeOut@UESoftBody@@2MA"));

    // UESoftBody::Update: `fld [Level+0x55C]` -> `fld [g_FixedDt]`
    uint8_t* update = Memory::PatternScan(g_GameDLLs.Engine,
        "56 8B F1 57 8B 46 5C 8B 48 6C D9 81 5C 05 00 00 D8 15", "Softbody update delta");
    uint8_t* tick = Memory::PatternScan(g_GameDLLs.Engine,
        "56 8B F1 8B 8E A8 02 00 00 85 C9 74 08 8B 01 FF 90 84 00 00 00", "Softbody actor tick");
    uint8_t* loadGame = Memory::PatternScan(g_GameDLLs.Engine, "8B 85 40 01 00 00 6A 00 8B 48 18", "Softbody load game");

    if (g_ActorTick != nullptr && update != nullptr && tick != nullptr && loadGame != nullptr)
    {
        Memory::Write<uint8_t>(reinterpret_cast<uintptr_t>(update + 11), 0x05);
        Memory::Write<float*>(reinterpret_cast<uintptr_t>(update + 12), &g_FixedDt);
        g_TickHook = safetyhook::create_inline(tick, &Tick_Hook);
        static SafetyHookMid loadGameHook{};
        loadGameHook = safetyhook::create_mid(loadGame, &ClearStates);
    }

    spdlog::log(g_TickHook ? spdlog::level::info : spdlog::level::warn,
                "[SoftbodyTick] Initialized (hook={})", g_TickHook ? "installed" : "FAILED");
}
