#pragma once

#include "stdafx.h"

// Reads any EPlayerController property, not just enums; ScriptBoolReader reads EchelonGameInfo
class ScriptEnumReader
{
public:
    static void RegisterEnum(const wchar_t* propertyName, uint8_t defaultValue);
    static void RegisterBool(const wchar_t* propertyName, bool defaultValue);
    static void RegisterFloat(const wchar_t* propertyName, float defaultValue);
    static void RegisterPtr(const wchar_t* propertyName);
    static void RegisterInt(const wchar_t* propertyName, int32_t defaultValue);

    static uint8_t Read(const wchar_t* propertyName);
    static bool ReadBool(const wchar_t* propertyName);
    static float ReadFloat(const wchar_t* propertyName);
    static void* ReadPtr(const wchar_t* propertyName);
    static int32_t ReadInt(const wchar_t* propertyName);

    static bool ReadVector(const wchar_t* propertyName, float out[3]);
    static void RegisterVector(const wchar_t* propertyName);

    static bool ObjectIsA(void* obj, const wchar_t* className);

    static void OnTick(void* playerController);
};
