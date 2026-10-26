#pragma once

#include "stdafx.h"

class ScriptBoolReader
{
public:
    static void RegisterBool(const wchar_t* propertyName, bool defaultValue);
    static void RegisterFloat(const wchar_t* propertyName, float defaultValue);
    static void RegisterInt(const wchar_t* propertyName, int defaultValue);
    static void RegisterByte(const wchar_t* propertyName, uint8_t defaultValue);

    static bool Read(const wchar_t* propertyName);
    static float ReadFloat(const wchar_t* propertyName);
    static int ReadInt(const wchar_t* propertyName);
    static uint8_t ReadByte(const wchar_t* propertyName);

    static bool IsResolved(const wchar_t* propertyName);

    // Points into the live GameInfo; re-query on each use instead of caching
    static void* GetAddress(const wchar_t* propertyName, uint32_t* outBitmask);

    // Level travel frees the GameInfo before the next OnTick notices, and its memory is reused at once
    static void Invalidate();

    using PerFrameCallback = void(*)(void* playerController);

    static void RegisterPerFrameCallback(PerFrameCallback cb);

    // OnTick callbacks run before the tick body processes input, so they see one-frame-stale state
    static void RegisterPostTickCallback(PerFrameCallback cb);

    static void OnTick(void* playerController);
    static void OnPostTick(void* playerController);
};
