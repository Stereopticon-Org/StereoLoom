// AstraDepth.cpp -- see AstraDepth.h. The list itself, as text: AstraList.
#include "AstraDepth.h"
#include "AstraList.h"
#include "Common.h"
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")

namespace srw::AstraDepth
{
namespace
{
    const wchar_t* const kExe = L"AstraDepth3D.exe";

    // What the administrator run answers with: one of these, and flags.
    enum : int { kOk = 0, kNotHere = 1, kNotAList = 2, kNotWritten = 3, kBadCommand = 4, kOtherType = 5,
                 kResult = 0x0F,
                 kStartIt = 0x10,       // AstraDepth3D is closed: whoever asked is to start it
                 kStillOpen = 0x20 };   // ... or could not be closed

    bool Exists(const std::wstring& p) { const DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

    // Its folder, without the closing '\' ("": not installed).
    std::wstring Dir()
    {
        const KNOWNFOLDERID* const roots[] = { &FOLDERID_ProgramFilesX86, &FOLDERID_ProgramFiles };
        for (const KNOWNFOLDERID* id : roots)
        {
            wchar_t* p = nullptr;
            std::wstring d;
            if (SUCCEEDED(SHGetKnownFolderPath(*id, 0, nullptr, &p)) && p) d = std::wstring(p) + L"\\AstraDepth3D";
            CoTaskMemFree(p);
            if (!d.empty() && Exists(d + L"\\" + kExe)) return d;
        }
        return std::wstring();
    }

    bool ReadAll(const std::wstring& path, std::string& out)
    {
        out.clear();
        FILE* f = nullptr;
        if (_wfopen_s(&f, path.c_str(), L"rb") || !f) return false;
        std::vector<char> buf(65536);
        size_t n;
        while ((n = fread(buf.data(), 1, buf.size(), f)) > 0 && out.size() < 32u * 1024 * 1024) out.append(buf.data(), n);
        const bool ok = !ferror(f);
        fclose(f);
        return ok;
    }

    // (Written beside it whole, then put in its place: never half a list.)
    bool WriteAll(const std::wstring& path, const std::string& text)
    {
        const std::wstring tmp = path + L".stereoloom-new";
        FILE* f = nullptr;
        if (_wfopen_s(&f, tmp.c_str(), L"wb") || !f) return false;
        bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
        ok = (fclose(f) == 0) && ok;
        if (ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(tmp.c_str());
        return false;
    }

    // A program as the list names it: "<folder>\<program>.exe". False: it can't be named there.
    bool EntryOf(const std::wstring& exe, std::string& entry, std::string& why)
    {
        entry.clear();
        const size_t cut = exe.find_last_of(L'\\');
        const size_t up = cut == std::wstring::npos || cut == 0 ? std::wstring::npos : exe.find_last_of(L'\\', cut - 1);
        const std::wstring name = cut == std::wstring::npos ? exe : exe.substr(cut + 1);
        if (up == std::wstring::npos) { why = "AstraDepth3D's list needs the program to be in a folder. Move " + FileName(exe) + " into one and try again."; return false; }
        for (wchar_t c : exe.substr(up + 1)) entry += c >= 0x20 && c < 0x7F ? (char)c : '?';
        if (AstraList::ValidEntry(entry)) return true;
        why = FileName(exe) + "'s folder has letters AstraDepth3D's list can't be given. Put it in a folder with a plain English name and try again.";
        return false;
    }

    std::wstring PathOf(HANDLE process)
    {
        std::vector<wchar_t> p(32768);
        DWORD n = (DWORD)p.size();
        return QueryFullProcessImageNameW(process, 0, p.data(), &n) ? std::wstring(p.data(), n) : std::wstring();
    }

    bool IsAdministrator(HANDLE process)
    {
        HANDLE tok = nullptr;
        if (!OpenProcessToken(process, TOKEN_QUERY, &tok)) return false;
        TOKEN_ELEVATION e{};
        DWORD n = 0;
        const bool on = GetTokenInformation(tok, TokenElevation, &e, sizeof(e), &n) && e.TokenIsElevated;
        CloseHandle(tok);
        return on;
    }

    // The processes there are of it, by name.
    std::vector<DWORD> Processes()
    {
        std::vector<DWORD> out;
        const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return out;
        PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
        for (BOOL more = Process32FirstW(snap, &pe); more; more = Process32NextW(snap, &pe))
            if (_wcsicmp(pe.szExeFile, kExe) == 0) out.push_back(pe.th32ProcessID);
        CloseHandle(snap);
        return out;
    }

    // Closes it. (It has no command to read its list again; ending it is what
    // Flato3D does too.) Only the one in `dir`. asAdmin: it was running as administrator.
    bool Close(const std::wstring& dir, bool& asAdmin)
    {
        bool ok = true;
        const std::wstring own = dir + L"\\" + kExe;
        for (DWORD pid : Processes())
        {
            const HANDLE p = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (!p) { ok = false; continue; }
            if (_wcsicmp(PathOf(p).c_str(), own.c_str()) == 0)
            {
                asAdmin = asAdmin || IsAdministrator(p);
                if (!TerminateProcess(p, 0) || WaitForSingleObject(p, 10000) != WAIT_OBJECT_0) ok = false;
            }
            CloseHandle(p);
        }
        return ok;
    }

    bool Launch(const std::wstring& dir)
    {
        const std::wstring exe = dir + L"\\" + kExe;
        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
        sei.lpVerb = L"open"; sei.lpFile = exe.c_str(); sei.lpDirectory = dir.c_str(); sei.nShow = SW_SHOWNORMAL;
        return ShellExecuteExW(&sei) != 0;
    }

    // --- Its log (FollowLog) ---
    std::wstring s_log;          // (the day's, when it was last looked at)
    LONGLONG     s_logAt = 0;    // (read up to here)

    std::wstring LogPath()
    {
        const std::wstring dir = Dir();
        SYSTEMTIME t{};
        GetLocalTime(&t);
        wchar_t name[64];
        swprintf(name, 64, L"\\logs\\Interwave-%04d-%02d-%02d.log", t.wYear, t.wMonth, t.wDay);
        return dir.empty() ? dir : dir + name;
    }
    HANDLE OpenLog(const std::wstring& path)   // (being written to all the while)
    {
        return path.empty() ? INVALID_HANDLE_VALUE
                            : CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    }

    // --- The eye tracking light (HideLight) ---
    const wchar_t* const kLight = L"yl_3d_FaceTrackingNotification";   // (the window's title)
    std::vector<HWND>    s_lights;   // (the ones hidden; the watching thread's own)

    bool IsLight(HWND h)
    {
        wchar_t title[64] = {};
        if (!GetWindowTextW(h, title, 64) || wcscmp(title, kLight) != 0) return false;
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        const HANDLE p = pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
        const std::wstring path = p ? PathOf(p) : std::wstring();
        if (p) CloseHandle(p);
        const size_t cut = path.find_last_of(L'\\');
        return cut != std::wstring::npos && _wcsicmp(path.c_str() + cut + 1, kExe) == 0;
    }
    void PutOut(HWND h)
    {
        if (!IsWindowVisible(h) || !IsLight(h)) return;
        if (!ShowWindowAsync(h, SW_HIDE) && GetLastError() == ERROR_ACCESS_DENIED) return;
        for (HWND had : s_lights) if (had == h) return;
        s_lights.push_back(h);
        Log("AstraDepth3D: its eye tracking light hidden");
    }
    void CALLBACK OnShow(HWINEVENTHOOK, DWORD, HWND h, LONG object, LONG, DWORD, DWORD)
    {
        if (h && object == OBJID_WINDOW) PutOut(h);
    }
    // Hides it whenever it comes up, until one of these is signalled; then it is shown again.
    void Watch(const HANDLE* until, DWORD n)
    {
        const HWINEVENTHOOK hook = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, OnShow, 0, 0, WINEVENT_OUTOFCONTEXT);
        for (;;)
        {
            // (Now and then without being told, too: the one that is up already, or one missed.)
            for (HWND h = nullptr; (h = FindWindowExW(nullptr, h, nullptr, kLight)) != nullptr;) PutOut(h);
            const DWORD w = MsgWaitForMultipleObjects(n, until, FALSE, 1000, QS_ALLINPUT);
            if (w < WAIT_OBJECT_0 + n || w == WAIT_FAILED) break;
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        }
        if (hook) UnhookWinEvent(hook);
        for (HWND h : s_lights) if (IsWindow(h) && IsLight(h)) ShowWindowAsync(h, SW_SHOWNOACTIVATE);
        s_lights.clear();
    }
    std::wstring StopName(DWORD pid) { return L"Local\\StereoLoomAstraLight" + std::to_wstring(pid); }

    // The administrator run: for the Stereo Loom that asked, and only for that.
    int NoLight(DWORD asker)
    {
        const HANDLE p = asker ? OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, asker) : nullptr;
        if (!p) return kBadCommand;
        const HANDLE stop = _wcsicmp(PathOf(p).c_str(), OwnExe().c_str()) == 0 ? OpenEventW(SYNCHRONIZE, FALSE, StopName(asker).c_str()) : nullptr;
        if (stop)
        {
            const HANDLE until[] = { stop, p };
            Watch(until, 2);
            CloseHandle(stop);
        }
        CloseHandle(p);
        return stop ? kOk : kBadCommand;
    }

    // The change itself, as administrator.
    int Apply(const std::vector<std::string>& entries, bool on)
    {
        if (entries.empty()) return kBadCommand;
        for (const std::string& e : entries) if (!AstraList::ValidEntry(e)) return kBadCommand;
        const std::wstring dir = Dir();
        if (dir.empty()) return kNotHere;
        const std::wstring list = dir + L"\\gamelist.json";
        std::string text;
        if (!ReadAll(list, text) || !AstraList::Readable(text)) return kNotAList;
        int out = kOk;
        bool changed = false;
        for (const std::string& entry : entries)
        {
            // (Stereo Loom itself has to be side by side, whatever it was put down as.)
            std::string type;
            if (on && AstraList::Find(text, entry, &type) && type != "1")
            {
                if (_stricmp(entry.c_str() + entry.find('\\') + 1, FileName(OwnExe()).c_str()) != 0) { out = kOtherType; continue; }
                AstraList::Remove(text, entry);
            }
            const AstraList::Result r = on ? AstraList::Add(text, entry) : AstraList::Remove(text, entry);
            if (r == AstraList::Result::NotAList) return kNotAList;
            changed = changed || r == AstraList::Result::Done;
        }
        if (!changed) return out;
        // (Closed first, so that it can't write the list over ours.)
        const bool wasRunning = !Processes().empty();
        bool wasAdmin = false;
        if (!Close(dir, wasAdmin)) out |= kStillOpen;
        CopyFileW(list.c_str(), (list + L".stereoloom-backup").c_str(), TRUE);   // (TRUE: only where there is none)
        if (!WriteAll(list, text)) out = (out & ~kResult) | kNotWritten;
        // Started again with the rights it had. (As the user: this process can't do
        // that, the one that asked can.)
        if (!(out & kStillOpen) && (on || wasRunning) && !(wasAdmin && Launch(dir))) out |= kStartIt;
        return out;
    }
}

std::wstring Folder() { return Dir(); }
bool Installed() { return !Dir().empty(); }
bool Running() { return !Processes().empty(); }

std::wstring OwnExe()
{
    std::vector<wchar_t> p(32768);
    const DWORD n = GetModuleFileNameW(nullptr, p.data(), (DWORD)p.size());
    return std::wstring(p.data(), n);
}

std::string FileName(const std::wstring& exe)
{
    const size_t cut = exe.find_last_of(L'\\');
    std::string o;
    for (wchar_t c : cut == std::wstring::npos ? exe : exe.substr(cut + 1)) o += c < 0x80 ? (char)c : '?';
    return o;
}

Listing ListingOf(const std::wstring& exe)
{
    const std::wstring dir = Dir();
    std::string text, entry, why, type;
    if (dir.empty() || !ReadAll(dir + L"\\gamelist.json", text) || !AstraList::Readable(text)) return Listing::NoList;
    if (!EntryOf(exe, entry, why) || !AstraList::Find(text, entry, &type)) return Listing::NotListed;
    return type == "1" ? Listing::SideBySide : Listing::Other;
}

bool Start(std::string& msg)
{
    const std::wstring dir = Dir();
    if (dir.empty()) { msg = "AstraDepth3D is not installed on this PC. It is on abxylute's download page for the 3D One."; return false; }
    if (Running()) { msg = "AstraDepth3D is running."; return true; }
    const bool ok = Launch(dir);
    msg = ok ? "AstraDepth3D is started." : "AstraDepth3D could not be started. Start it from the Start menu.";
    Log("AstraDepth3D: %s", msg.c_str());
    return ok;
}

bool SetListed(const std::vector<std::wstring>& exes, bool on, std::string& msg)
{
    const std::wstring dir = Dir();
    if (dir.empty()) { msg = "AstraDepth3D is not installed on this PC. It is on abxylute's download page for the 3D One."; return false; }
    if (ListingOf(OwnExe()) == Listing::NoList) { msg = "AstraDepth3D's list (gamelist.json) is missing, or in a form Stereo Loom does not know."; return false; }
    // What there is to change, and its names for the user.
    std::vector<std::wstring> todo;
    std::string names, args;
    std::vector<std::string> entries;
    for (const std::wstring& exe : exes)
    {
        const std::string name = FileName(exe);
        std::string entry;
        if (!EntryOf(exe, entry, msg)) { if (on) return false; continue; }   // (never put on it, so nothing to take off)
        const Listing is = ListingOf(exe);
        if (on && is == Listing::Other && _wcsicmp(exe.c_str(), OwnExe().c_str()) != 0)
        {
            msg = "AstraDepth3D's list already has " + name + " as something other than side by side; it was left as it is.";
            return false;
        }
        names += (names.empty() ? "" : ", ") + name;
        if (is == (on ? Listing::SideBySide : Listing::NotListed)) continue;
        todo.push_back(exe); entries.push_back(entry);
        args += " \"" + entry + "\"";
    }
    const std::string said = names.empty() ? std::string("There was nothing on AstraDepth3D's list to take off.")
                                           : (on ? "On AstraDepth3D's list as side by side: " : "Off AstraDepth3D's list: ") + names + ".";
    if (todo.empty())   // (as wanted already: only running is needed)
    {
        if (on && !Start(msg)) return false;
        msg = said;
        return true;
    }

    DWORD code = 0;
    if (IsAdministrator(GetCurrentProcess())) code = (DWORD)Apply(entries, on);
    else
    {
        const std::wstring self = OwnExe();
        const std::wstring line = std::wstring(L"--astradepth ") + (on ? L"add" : L"remove") + std::wstring(args.begin(), args.end());
        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
        sei.lpVerb = L"runas"; sei.lpFile = self.c_str(); sei.lpParameters = line.c_str(); sei.nShow = SW_HIDE;
        if (!ShellExecuteExW(&sei) || !sei.hProcess)
        {
            msg = GetLastError() == ERROR_CANCELLED ? "Administrator approval was cancelled; nothing was changed." : "Could not start the administrator step.";
            Log("AstraDepth3D: %s", msg.c_str());
            return false;
        }
        const bool ended = WaitForSingleObject(sei.hProcess, 60000) == WAIT_OBJECT_0;
        if (!ended || !GetExitCodeProcess(sei.hProcess, &code)) code = kNotWritten;
        CloseHandle(sei.hProcess);
    }
    // (What the list says now is what counts.)
    bool done = true;
    for (const std::wstring& exe : todo) done = done && ListingOf(exe) == (on ? Listing::SideBySide : Listing::NotListed);
    Log("AstraDepth3D: %s%s: answer 0x%X, %s", on ? "add" : "remove", args.c_str(), (unsigned)code, done ? "done" : "NOT done");
    if (code & kStartIt) Launch(dir);
    if (!done)
    {
        msg = (code & kResult) == kNotAList ? "AstraDepth3D's list (gamelist.json) is in a form Stereo Loom does not know; it was left as it is."
                                            : "AstraDepth3D's list could not be changed.";
        return false;
    }
    msg = (code & kStillOpen) ? "AstraDepth3D's list is changed, but AstraDepth3D could not be closed. Close it and start it again." : said;
    return true;
}

bool PressCtrlUp()
{
    // (With Alt held as well it would be Ctrl+Alt+Up: that turns the screen round on Intel graphics.)
    for (int vk : { VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN }) if (GetAsyncKeyState(vk) & 0x8000) return false;
    INPUT in[4]{};
    for (INPUT& i : in) i.type = INPUT_KEYBOARD;
    in[0].ki.wVk = in[3].ki.wVk = VK_CONTROL;
    in[1].ki.wVk = in[2].ki.wVk = VK_UP;
    in[1].ki.dwFlags = KEYEVENTF_EXTENDEDKEY;
    in[2].ki.dwFlags = KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP;
    in[3].ki.dwFlags = KEYEVENTF_KEYUP;
    const UINT sent = SendInput(4, in, sizeof(INPUT));
    Log("AstraDepth3D: Ctrl+Up pressed for its 3D%s", sent == 4 ? "" : ": NOT let through");
    return true;
}

bool FollowLog()
{
    s_log = LogPath();
    s_logAt = 0;
    const HANDLE f = OpenLog(s_log);
    if (f == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;   // (none yet today: all of it, then)
    LARGE_INTEGER size{};
    if (GetFileSizeEx(f, &size)) s_logAt = size.QuadPart;
    CloseHandle(f);
    return true;
}

Verdict Took()
{
    const std::wstring path = LogPath();
    if (path != s_log) { s_log = path; s_logAt = 0; }   // (past midnight: a new one)
    const HANDLE f = OpenLog(path);
    if (f == INVALID_HANDLE_VALUE) return Verdict::NotYet;
    LARGE_INTEGER size{};
    std::string text;
    if (GetFileSizeEx(f, &size))
    {
        if (size.QuadPart < s_logAt) s_logAt = 0;   // (begun again: it is put away at 10 MB)
        LARGE_INTEGER from{};
        from.QuadPart = (std::max)(s_logAt, size.QuadPart - 256 * 1024);
        if (SetFilePointerEx(f, from, nullptr, FILE_BEGIN))
        {
            text.resize((size_t)(size.QuadPart - from.QuadPart));
            DWORD got = 0;
            if (text.empty() || !ReadFile(f, &text[0], (DWORD)text.size(), &got, nullptr)) got = 0;
            text.resize(got);
        }
    }
    CloseHandle(f);
    static const char kLine[] = "check stereo format:";
    const size_t at = text.rfind(kLine);
    if (at == std::string::npos) return Verdict::NotYet;
    const char* what = text.c_str() + at + sizeof(kLine) - 1;
    return strncmp(what, "True", 4) == 0 ? Verdict::SideBySide : strncmp(what, "False", 5) == 0 ? Verdict::Flat : Verdict::NotYet;
}

bool HideLight(bool hide, std::string& msg)
{
    static std::mutex s_one;
    static HANDLE s_stop = nullptr, s_run = nullptr;   // (s_run: the administrator run, or this one's own thread)
    std::lock_guard<std::mutex> hold(s_one);
    msg.clear();
    if (s_run && WaitForSingleObject(s_run, 0) != WAIT_TIMEOUT) { CloseHandle(s_run); s_run = nullptr; }   // (ended by itself)
    if (!hide)
    {
        if (s_run) { SetEvent(s_stop); WaitForSingleObject(s_run, 3000); CloseHandle(s_run); s_run = nullptr; }
        return true;
    }
    if (s_run) return true;
    if (!s_stop) s_stop = CreateEventW(nullptr, TRUE, FALSE, StopName(GetCurrentProcessId()).c_str());
    if (!s_stop) { msg = "Could not start hiding the eye tracking light."; return false; }
    ResetEvent(s_stop);
    if (IsAdministrator(GetCurrentProcess()))
    {
        s_run = CreateThread(nullptr, 0, [](void* stop) -> DWORD { Watch(&stop, 1); return 0; }, s_stop, 0, nullptr);
        return s_run != nullptr;
    }
    const std::wstring self = OwnExe(), line = L"--astradepth nolight " + std::to_wstring(GetCurrentProcessId());
    SHELLEXECUTEINFOW sei{ sizeof(sei) };
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.lpVerb = L"runas"; sei.lpFile = self.c_str(); sei.lpParameters = line.c_str(); sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei) || !sei.hProcess)
    {
        msg = GetLastError() == ERROR_CANCELLED ? "Administrator approval was cancelled: the eye tracking light stays." : "Could not start hiding the eye tracking light.";
        Log("AstraDepth3D: %s", msg.c_str());
        return false;
    }
    s_run = sei.hProcess;
    Log("AstraDepth3D: its eye tracking light is kept hidden");
    return true;
}

bool FindDisplay(RECT& out)
{
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS || np == 0) return false;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(np);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(nm);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths.data(), &nm, modes.data(), nullptr) != ERROR_SUCCESS) return false;
    std::wstring dev;
    int hits = 0;
    for (UINT32 k = 0; k < np; ++k)
    {
        const DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY t = paths[k].targetInfo.outputTechnology;
        if (t != DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL && t != DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED &&
            t != DISPLAYCONFIG_OUTPUT_TECHNOLOGY_UDI_EMBEDDED && t != DISPLAYCONFIG_OUTPUT_TECHNOLOGY_LVDS) continue;
        DISPLAYCONFIG_SOURCE_DEVICE_NAME sn{};
        sn.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME; sn.header.size = sizeof(sn);
        sn.header.adapterId = paths[k].sourceInfo.adapterId; sn.header.id = paths[k].sourceInfo.id;
        if (DisplayConfigGetDeviceInfo(&sn.header) != ERROR_SUCCESS) continue;
        dev = sn.viewGdiDeviceName;
        ++hits;
    }
    DEVMODEW dm{}; dm.dmSize = sizeof(dm);
    if (hits != 1 || !EnumDisplaySettingsExW(dev.c_str(), ENUM_CURRENT_SETTINGS, &dm, 0)) return false;
    // (Windows' own rectangle for it, from a point inside.)
    const POINT mid{ dm.dmPosition.x + (LONG)dm.dmPelsWidth / 2, dm.dmPosition.y + (LONG)dm.dmPelsHeight / 2 };
    MONITORINFO mi{ sizeof(mi) };
    const HMONITOR m = MonitorFromPoint(mid, MONITOR_DEFAULTTONULL);
    if (!m || !GetMonitorInfoW(m, &mi)) return false;
    out = mi.rcMonitor;
    return true;
}

int RunElevatedPart(const char* cmdLine)
{
    if (!cmdLine || strncmp(cmdLine, "--astradepth ", 13) != 0) return -1;
    std::string rest = cmdLine + 13;
    if (rest.compare(0, 8, "nolight ") == 0)
        return rest.find_first_not_of("0123456789", 8) == std::string::npos ? NoLight((DWORD)strtoul(rest.c_str() + 8, nullptr, 10)) : kBadCommand;
    bool on = false;
    if (rest.compare(0, 4, "add ") == 0) { on = true; rest.erase(0, 4); }
    else if (rest.compare(0, 7, "remove ") == 0) rest.erase(0, 7);
    else return kBadCommand;
    // (Then the programs, each in quotes, and nothing else.)
    std::vector<std::string> entries;
    for (size_t at = rest.find_first_not_of(" \t"); at != std::string::npos; at = rest.find_first_not_of(" \t", at))
    {
        const size_t end = rest[at] == '"' ? rest.find('"', at + 1) : std::string::npos;
        if (end == std::string::npos) return kBadCommand;
        entries.push_back(rest.substr(at + 1, end - at - 1));
        at = end + 1;
    }
    return Apply(entries, on);
}
}
