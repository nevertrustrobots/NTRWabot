// Cable color by signal type. Pure C++, so the naming rules can be tested without Rack.
#pragma once
#include <algorithm>
#include <cctype>
#include <regex>
#include <string>

enum class SignalKind { AUDIO, PITCH, GATE, MODULATION, UNKNOWN };

// The input tells what the signal is used for, so it is checked first.
inline SignalKind signalKind(const std::string& outName, const std::string& inName) {
    static const std::regex extra(R"(\(.*?\))");
    static const std::regex gate(R"(\b(gate|trig|trigger|clock|clk|reset|run|sync)s?\b)");
    static const std::regex pitch(R"(v/oct|\bpitch\b|\bvoct\b)");
    static const std::regex explicitMod(R"(\bmod\b|modulation)");  // beats pitch
    static const std::regex mod(R"(envelope|\benv\b|\blfo\b|\bcv\b)");
    static const std::regex audio(R"(\b(left|right|mono|audio|signal|send|return|sine|triangle|sawtooth|saw|square|noise)s?\b|device output)");

    for (const std::string* name : {&inName, &outName}) {
        std::string n = *name;
        std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        n = std::regex_replace(n, extra, "");
        if (std::regex_search(n, gate))        return SignalKind::GATE;
        if (std::regex_search(n, explicitMod)) return SignalKind::MODULATION;
        if (std::regex_search(n, pitch))       return SignalKind::PITCH;
        if (std::regex_search(n, mod))         return SignalKind::MODULATION;
        if (std::regex_search(n, audio))       return SignalKind::AUDIO;
    }
    return SignalKind::UNKNOWN;
}

// 0xRRGGBB. Mapping chosen by Tim. Red and grey are NTR tokens, the others come from Rack's palette.
inline unsigned signalColor(SignalKind k) {
    switch (k) {
        case SignalKind::AUDIO:      return 0xd9291c;  // red
        case SignalKind::PITCH:      return 0xffb437;  // amber
        case SignalKind::GATE:       return 0x00b56e;  // green
        case SignalKind::MODULATION: return 0x3695ef;  // blue
        default:                     return 0xa3a29b;  // grey
    }
}
