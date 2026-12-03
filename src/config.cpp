#include "config.h"
#include "json.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace winmap {

namespace {

std::string EnvOrEmpty(const char* name) {
    char* v = nullptr;
    size_t len = 0;
#if defined(_WIN32)
    if (_dupenv_s(&v, &len, name) == 0 && v) {
        std::string s(v);
        std::free(v);
        return s;
    }
#else
    const char* e = std::getenv(name);
    if (e) return e;
#endif
    return "";
}

} // namespace

std::string Config::DefaultPath() {
    std::string appdata = EnvOrEmpty("APPDATA");
    if (!appdata.empty()) {
        return appdata + "\\winmap\\config.json";
    }
    return "winmap.json";
}

Config Config::Load(const std::string& path) {
    Config cfg;
    std::string p = path.empty() ? DefaultPath() : path;
    std::ifstream in(p, std::ios::binary);
    if (!in) return cfg;

    std::ostringstream ss;
    ss << in.rdbuf();
    std::string text = ss.str();
    if (text.empty()) return cfg;

    Json root;
    try {
        root = Json::Parse(text);
    } catch (const std::exception&) {
        return cfg; // corrupt config -> defaults, never crash
    }
    if (!root.IsObject()) return cfg;

    cfg.skinPath = root.GetStr("skinPath");
    cfg.volume = root.GetNum("volume", 70.0);
    if (cfg.volume < 0) cfg.volume = 0;
    if (cfg.volume > 100) cfg.volume = 100;
    cfg.winX = static_cast<int>(root.GetNum("winX", 0));
    cfg.winY = static_cast<int>(root.GetNum("winY", 0));
    cfg.winPlaced = root.GetNum("winPlaced", 0) != 0;
    cfg.skipOnError = root.GetNum("skipOnError", 0) != 0;

    const Json* pl = root.Find("playlist");
    if (pl && pl->IsArray()) {
        for (const Json& item : pl->Items()) {
            if (item.IsString()) cfg.playlist.push_back(item.AsStr());
        }
    }
    return cfg;
}

bool Config::Save(const std::string& path) const {
    std::string p = path.empty() ? DefaultPath() : path;

    std::ostringstream os;
    os << "{\n";
    os << "  \"skinPath\": \"" << skinPath << "\",\n";
    os << "  \"volume\": " << volume << ",\n";
    os << "  \"winX\": " << winX << ",\n";
    os << "  \"winY\": " << winY << ",\n";
    os << "  \"winPlaced\": " << (winPlaced ? "true" : "false") << ",\n";
    os << "  \"skipOnError\": " << (skipOnError ? "true" : "false") << ",\n";
    os << "  \"playlist\": [";
    for (size_t i = 0; i < playlist.size(); ++i) {
        if (i) os << ", ";
        os << "\"" << playlist[i] << "\"";
    }
    os << "]\n}\n";

    // Ensure parent directory exists (best effort).
    std::string dir = p.substr(0, p.find_last_of("\\/"));
    if (!dir.empty()) {
        std::string mk = "if not exist \"" + dir + "\" mkdir \"" + dir + "\"";
        std::system(mk.c_str());
    }

    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << os.str();
    return static_cast<bool>(out);
}

} // namespace winmap