#pragma once

#define APP_NAME        "EnhancedSC"
#define APP_COMPANY     "Joshhhuaaa"
#define APP_COPYRIGHT   "Copyright (c) 2026 Joshhhuaaa"
#define APP_DESCRIPTION "Enhanced SC"
#define APP_FILENAME    APP_NAME ".asi"
#define APP_REPO_URL    "https://github.com/Joshhhuaaa/EnhancedSC"

#define VERSION_MAJOR    1
#define VERSION_MINOR    5
#define VERSION_PATCH    0
#define VERSION_REVISION ""

#define STRINGIFY_(x)   #x
#define STRINGIFY(x)    STRINGIFY_(x)
#define APP_STRING  STRINGIFY(VERSION_MAJOR) "." STRINGIFY(VERSION_MINOR) "." STRINGIFY(VERSION_PATCH) VERSION_REVISION
#define VERSION_NUMBER  VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH, 0
