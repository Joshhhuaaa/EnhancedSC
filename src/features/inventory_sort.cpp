#include "stdafx.h"
#include "inventory_sort.hpp"

#include "hook_dlls.hpp"
#include "helper.hpp"
#include "logging.hpp"

// AddInventoryItem appends each new item class, so the menus list items in whatever order the level
// or the player added them. Each class is one stack in InventoryList and the menus only filter that
// list by category, so moving whole stacks changes the order without unequipping anything.
namespace
{
    constexpr unsigned kObjectName    = 0x20;  // UObject::Name
    constexpr unsigned kObjectClass   = 0x24;  // UObject::Class
    constexpr unsigned kInventoryList = 0x2A8; // AEInventory::InventoryList

    struct ItemStack // FInvItemInfo
    {
        char** items;
        int    num;
        int    max;
    };

    struct ItemStacks
    {
        ItemStack* data;
        int        num;
        int        max;
    };

    // Each category from the bottom of the inventory to the top
    constexpr const wchar_t* kOrder[] =
    {
        L"EF2000", L"ERingAirfoilRound", L"EStickyShocker", L"ESmokeGrenade", L"EDiversionCamera", L"EStickyCamera",
        L"EFn7", L"ELockpick", L"EDisposablePick", L"EOpticCable", L"ELaserMic", L"ECameraJammer",
        L"EMedKit", L"EFlare", L"EChemFlare", L"EFragGrenade", L"EConcussionGrenade", L"EWallMine",
    };

    using FNameCtorFn = void(__thiscall*)(int* name, const wchar_t* text, int findType);

    FNameCtorFn      g_FNameCtor = nullptr;
    int              g_OrderNames[std::size(kOrder)]{};
    SafetyHookInline g_AddItemHook{};

    size_t Rank(const ItemStack& stack)
    {
        if (stack.num <= 0)
            return std::size(kOrder);

        const char* itemClass = *reinterpret_cast<char**>(stack.items[0] + kObjectClass);
        const int name = *reinterpret_cast<const int*>(itemClass + kObjectName);
        return std::find(std::begin(g_OrderNames), std::end(g_OrderNames), name) - std::begin(g_OrderNames);
    }

    void __fastcall AddInventoryItem_Hook(char* inventory, void*, void* item)
    {
        g_AddItemHook.thiscall<void>(inventory, item);

        if (g_OrderNames[0] == 0)
        {
            for (size_t i = 0; i < std::size(kOrder); i++)
                g_FNameCtor(&g_OrderNames[i], kOrder[i], 1 /* FNAME_Add */);
        }

        // Stable, so items not in the list keep the game's order
        auto& stacks = *reinterpret_cast<ItemStacks*>(inventory + kInventoryList);
        std::stable_sort(stacks.data, stacks.data + stacks.num,
            [](const ItemStack& a, const ItemStack& b) { return Rank(a) < Rank(b); });
    }
}

void InventorySort::InitEchelonHooks()
{
    if (g_GameDLLs.Echelon != nullptr && g_GameDLLs.Core != nullptr)
    {
        g_FNameCtor = reinterpret_cast<FNameCtorFn>(GetProcAddress(g_GameDLLs.Core, "??0FName@@QAE@PBGW4EFindName@@@Z"));
        void* addItem = reinterpret_cast<void*>(
            GetProcAddress(g_GameDLLs.Echelon, "?AddInventoryItem@AEInventory@@QAEXPAVAEInventoryItem@@@Z"));

        if (g_FNameCtor != nullptr && addItem != nullptr)
            g_AddItemHook = safetyhook::create_inline(addItem, &AddInventoryItem_Hook);
    }

    spdlog::log(g_AddItemHook ? spdlog::level::info : spdlog::level::warn,
                "[InventorySort] Initialized (hook={})", g_AddItemHook ? "installed" : "FAILED");
}
