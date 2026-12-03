// Tests for Config round-trip and JSON parsing. No GUI, no mpv.
#include "config.h"
#include "json.hpp"

#include <cassert>
#include <cstdio>
#include <string>

using namespace winmap;

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)

static void TestJsonBasics() {
    Json j = Json::Parse(R"({"id":"abc","duration":212.5,"is_live":false,"formats":[{"vcodec":"none","acodec":"opus","url":"https://x/a.webm"}]})");
    CHECK(j.IsObject());
    CHECK(j.GetStr("id") == "abc");
    CHECK(j.GetNum("duration") == 212.5);
    const Json* fmts = j.Find("formats");
    CHECK(fmts && fmts->IsArray());
    CHECK(fmts->Items().size() == 1);
    CHECK(fmts->Items()[0].GetStr("url") == "https://x/a.webm");
}

static void TestJsonStringEscapes() {
    Json j = Json::Parse(R"({"t":"a\"b\\c\n"})");
    CHECK(j.GetStr("t") == "a\"b\\c\n");
}

static void TestJsonNestedArray() {
    Json j = Json::Parse(R"({"entries":[{"id":"1"},{"id":"2"}]})");
    const Json* e = j.Find("entries");
    CHECK(e && e->IsArray());
    CHECK(e->Items().size() == 2);
    CHECK(e->Items()[1].GetStr("id") == "2");
}

static void TestConfigRoundTrip() {
    const std::string path = "winmap_test_config.json";
    std::remove(path.c_str());

    Config a;
    a.skinPath = "skins\\foo.wsz";
    a.volume = 55.0;
    a.winX = 100; a.winY = 200; a.winPlaced = true;
    a.playlist = {"https://y/1", "https://y/2"};
    CHECK(a.Save(path));

    Config b = Config::Load(path);
    CHECK(b.skinPath == a.skinPath);
    CHECK(b.volume == 55.0);
    CHECK(b.winX == 100 && b.winY == 200);
    CHECK(b.winPlaced == true);
    CHECK(b.playlist.size() == 2);
    CHECK(b.playlist[1] == "https://y/2");

    std::remove(path.c_str());
}

static void TestConfigMissingFile() {
    Config c = Config::Load("does_not_exist_winmap.json");
    CHECK(c.volume == 70.0);
    CHECK(c.playlist.empty());
}

static void TestConfigCorrupt() {
    const std::string path = "winmap_corrupt.json";
    FILE* f = std::fopen(path.c_str(), "wb");
    std::fputs("{ this is not json ", f);
    std::fclose(f);
    Config c = Config::Load(path); // must not throw
    CHECK(c.volume == 70.0);
    std::remove(path.c_str());
}

int main() {
    TestJsonBasics();
    TestJsonStringEscapes();
    TestJsonNestedArray();
    TestConfigRoundTrip();
    TestConfigMissingFile();
    TestConfigCorrupt();

    if (g_fail == 0) {
        std::printf("All tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", g_fail);
    return 1;
}