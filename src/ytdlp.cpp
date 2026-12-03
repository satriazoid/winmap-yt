#include "ytdlp.h"
#include "json.hpp"

#include <windows.h>
#include <array>
#include <vector>

namespace winmap {

namespace {

std::wstring Widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

std::string Quoted(const std::string& s) { return "\"" + s + "\""; }

Track ParseEntry(const Json& j) {
    Track t;
    t.id = j.GetStr("id");
    t.title = j.GetStr("title");
    t.duration = j.GetNum("duration", 0);
    t.live = j.GetNum("is_live", 0) != 0 || j.GetStr("live_status") == "is_live";
    // formats is an array; pick best audio-only. yt-dlp orders worst->best,
    // so the last audio-only entry with a url is the highest quality.
    const Json* fmts = j.Find("formats");
    if (fmts && fmts->IsArray()) {
        for (const Json& f : fmts->Items()) {
            std::string vcodec = f.GetStr("vcodec");
            std::string acodec = f.GetStr("acodec");
            std::string url = f.GetStr("url");
            bool audioOnly = (vcodec == "none") && !url.empty() && acodec != "none";
            if (audioOnly) t.streamUrl = url;
        }
    }
    // Direct url (some flat/playlist results carry one).
    if (t.streamUrl.empty()) t.streamUrl = j.GetStr("url");
    return t;
}

} // namespace

Ytdlp::Ytdlp(std::string exePath) {
    if (exePath.empty()) {
        char buf[MAX_PATH];
        GetModuleFileNameA(nullptr, buf, MAX_PATH);
        std::string dir(buf);
        size_t slash = dir.find_last_of("\\/");
        dir = (slash == std::string::npos) ? "." : dir.substr(0, slash);
        exe_ = dir + "\\tools\\yt-dlp.exe";
    } else {
        exe_ = std::move(exePath);
    }
}

bool Ytdlp::Run(const std::vector<std::string>& args, std::string& out, std::string& err) {
    std::string cmd = Quoted(exe_);
    for (const auto& a : args) cmd += " " + Quoted(a);

    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE hRead = nullptr, hWrite = nullptr;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return false;
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    std::wstring wcmd = Widen(cmd);
    std::vector<wchar_t> cmdbuf(wcmd.begin(), wcmd.end());
    cmdbuf.push_back(L'\0');

    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, cmdbuf.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(hWrite);
    if (!ok) {
        CloseHandle(hRead);
        return false;
    }

    std::string captured;
    std::array<char, 4096> buf{};
    DWORD n = 0;
    while (ReadFile(hRead, buf.data(), (DWORD)buf.size(), &n, nullptr) && n > 0) {
        captured.append(buf.data(), n);
    }
    CloseHandle(hRead);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (code != 0) {
        err = captured;
        return false;
    }
    out = std::move(captured);
    return true;
}

bool Ytdlp::Resolve(const std::string& url, Track& out, std::string& err) {
    std::string json;
    if (!Run({"--dump-single-json", "--no-playlist", url}, json, err)) return false;
    try {
        Json root = Json::Parse(json);
        out = ParseEntry(root);
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
    return !out.streamUrl.empty();
}

bool Ytdlp::ListPlaylist(const std::string& url, std::vector<Track>& out, std::string& err) {
    std::string json;
    if (!Run({"--dump-single-json", "--flat-playlist", url}, json, err)) return false;
    try {
        Json root = Json::Parse(json);
        const Json* entries = root.Find("entries");
        if (entries && entries->IsArray()) {
            for (const Json& e : entries->Items()) out.push_back(ParseEntry(e));
        } else {
            out.push_back(ParseEntry(root));
        }
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
    return !out.empty();
}

std::string Ytdlp::Version() {
    std::string out, err;
    if (!Run({"--version"}, out, err)) return "";
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out;
}

} // namespace winmap