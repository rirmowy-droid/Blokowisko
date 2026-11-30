#pragma once
#include <juce_core/juce_core.h>
#include <string>

inline juce::String pl (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String pl (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
