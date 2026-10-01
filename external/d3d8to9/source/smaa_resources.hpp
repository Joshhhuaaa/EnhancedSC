#pragma once

// The embedded SMAA assets (smaa_resources.cpp holds the 1.4 MB of initializers in
// its own translation unit). Only smaa.cpp consumes them.
extern const unsigned char SMAA_HLSL[];
extern const unsigned int  SMAA_HLSL_len;
extern const unsigned char SMAA_AREATEX_DDS[];
extern const unsigned int  SMAA_AREATEX_DDS_len;
extern const unsigned char SMAA_SEARCHTEX_DDS[];
extern const unsigned int  SMAA_SEARCHTEX_DDS_len;
