// AstraTrack.cpp -- see AstraTrack.h.
#include "AstraTrack.h"
#include "AstraDepth.h"
#include "Common.h"
#include "../third_party/one_euro_filter.h"
#include <windows.h>
#include <oaidl.h>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#pragma comment(lib, "advapi32.lib")

namespace srw::AstraTrack
{
// As its type library has it, as far as it is used. ONLY GetPosition is to be called:
// Open, Close and those after it start and stop the camera under AstraDepth3D.
// (Not in the unnamed namespace below: what is there the compiler takes to be all there is,
// and with nothing here that implements it, it made a call to nowhere of it.)
struct ISimpleFaceTracking : IDispatch
{
    virtual HRESULT STDMETHODCALLTYPE Open() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEyeInfo(float*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetEyeInfo(float*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEyeInfo2(float, float, float, float, float) = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
    // Metres; seen: 1 a face, 0 none.
    virtual HRESULT STDMETHODCALLTYPE GetPosition(float* x, float* y, float* z, float* seen, float* one) = 0;
};

namespace
{
    const CLSID kClass = { 0xD98A272F, 0xDE1C, 0x4E73, { 0xA1, 0xD0, 0xA9, 0x3A, 0x8F, 0x06, 0x8B, 0x4B } };
    const IID   kIface = { 0xE26EE08A, 0xBCF1, 0x49F8, { 0xB0, 0x1F, 0x00, 0x44, 0xD2, 0x89, 0x7F, 0x28 } };

    std::mutex           s_mtx;
    ISimpleFaceTracking* s_from = nullptr;   // (kept till the program ends: nothing of its is ever let go of)
    ULONGLONG            s_tryAt = 0;

    // Where it is installed: as registered, which is what its camera program goes by (the
    // memory is shared by those who load the same file), or beside AstraDepth3D.
    std::wstring Library()
    {
        wchar_t p[MAX_PATH] = {};
        DWORD size = sizeof(p);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Classes\\CLSID\\{D98A272F-DE1C-4E73-A1D0-A93A8F068B4B}\\InprocServer32", nullptr,
                         RRF_RT_REG_SZ, nullptr, p, &size) == ERROR_SUCCESS && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) return p;
        const std::wstring dir = AstraDepth::Folder();
        const std::wstring lib = dir + L"\\eyetracking\\FaceTrackingManagerService.dll";
        return !dir.empty() && GetFileAttributesW(lib.c_str()) != INVALID_FILE_ATTRIBUTES ? lib : std::wstring();
    }

    bool Ready()   // (s_mtx held)
    {
        if (s_from) return true;
        const ULONGLONG now = GetTickCount64();
        if (s_tryAt && now < s_tryAt) return false;
        s_tryAt = now + 30000;
        const std::wstring lib = Library();
        if (lib.empty()) return false;
        const HMODULE m = LoadLibraryExW(lib.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        using Get = HRESULT(STDAPICALLTYPE*)(REFCLSID, REFIID, void**);
        const Get get = m ? (Get)GetProcAddress(m, "DllGetClassObject") : nullptr;
        // (Asked for its object directly: the rest of COM is not needed for it, on whichever thread.)
        IClassFactory* f = nullptr;
        HRESULT hr = get ? get(kClass, IID_IClassFactory, (void**)&f) : HRESULT_FROM_WIN32(GetLastError());
        if (SUCCEEDED(hr) && f) { hr = f->CreateInstance(nullptr, kIface, (void**)&s_from); f->Release(); }
        if (FAILED(hr)) s_from = nullptr;
        static bool s_said = false;
        if (s_from || !s_said) { s_said = true; Log("abxylute 3D One: AstraDepth3D's head tracking %s (0x%08X)", s_from ? "found" : "could not be loaded", (unsigned)hr); }
        return s_from != nullptr;
    }
}

bool Available()
{
    std::lock_guard<std::mutex> lk(s_mtx);
    return Ready();
}

bool GetHead(double mm[3])
{
    std::lock_guard<std::mutex> lk(s_mtx);
    if (!Ready()) return false;
    static float     s_raw[4] = {};
    static bool      s_any = false, s_seen = false;
    static ULONGLONG s_newAt = 0, s_logAt = 0, s_faceAt = 0;
    static int       s_logs = 0;
    static double    s_head[3] = {};
    // (Enough to take the trembling off while the head is still, and out of the way when it moves.)
    static OneEuroFilter s_steady[3] = { { 80.0f, 1.5f, 0.03f }, { 80.0f, 1.5f, 0.03f }, { 80.0f, 1.0f, 0.02f } };

    float v[4] = {}, one = 0.0f;
    if (FAILED(s_from->GetPosition(&v[0], &v[1], &v[2], &v[3], &one))) return false;
    const ULONGLONG now = GetTickCount64();
    const bool fresh = !s_any || memcmp(v, s_raw, sizeof(v)) != 0;
    if (fresh)
    {
        // (The first look may be at what was left there: it counts from the next change.)
        if (s_any) s_newAt = now;
        s_any = true;
        memcpy(s_raw, v, sizeof(v));
    }
    // What is there stays there when the camera stops: live numbers are never the same for long.
    const bool face = s_newAt && now - s_newAt < 500 && v[3] > 0.5f && v[2] > 0.05f && v[2] < 5.0f &&
                      std::isfinite(v[0]) && std::isfinite(v[1]);
    // (Just found, or found again, it can be far out for a few pictures: let it settle.)
    if (!face) s_faceAt = 0;
    else if (!s_faceAt) s_faceAt = now;
    const bool seen = face && now - s_faceAt >= 150;
    if (seen && !s_seen) for (OneEuroFilter& f : s_steady) f = OneEuroFilter(80.0f, 1.5f, 0.03f);
    if (seen && (fresh || !s_seen))
    {
        // (Its x grows to the viewer's left and its y downwards.)
        const float at[3] = { -v[0] * 1000.0f, -v[1] * 1000.0f, v[2] * 1000.0f };
        const float t = (float)((now % 86400000ull) / 1000.0);
        for (int k = 0; k < 3; ++k) s_head[k] = s_steady[k].filter(at[k], t);
    }
    // (Each time it is found or lost, and where now and then: to see from a log that it is right.)
    if ((seen != s_seen || (seen && now - s_logAt > 5000)) && s_logs < 40)
    {
        ++s_logs; s_logAt = now;
        if (seen) Log("abxylute 3D One: your head: %.0f mm %s, %.0f mm %s, %.0f mm away", std::fabs(s_head[0]), s_head[0] < 0 ? "left" : "right",
                      std::fabs(s_head[1]), s_head[1] < 0 ? "down" : "up", s_head[2]);
        else Log("abxylute 3D One: your head is not seen (%s)", now - s_newAt < 500 ? "no face" : "the camera is off");
    }
    s_seen = seen;
    if (seen) for (int k = 0; k < 3; ++k) mm[k] = s_head[k];
    return seen;
}
}
