#pragma once
#include <vector>
#include <utility>

struct PresetDef
{
    const char* name;
    const char* category;
    const char* voices;   // preference list for the macOS voice: "Serena;Kate;en_GB"
    std::vector<std::pair<const char*, float>> values; // unspecified params use defaults
};

const std::vector<PresetDef>& getFactoryPresets();
