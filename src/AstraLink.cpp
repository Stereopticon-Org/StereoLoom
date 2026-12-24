// AstraLink.cpp -- see AstraLink.h.
#include "AstraLink.h"
#include "Common.h"
#include <windows.h>
#include <winhttp.h>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#pragma comment(lib, "winhttp.lib")

namespace srw::AstraLink
{
namespace
{
    constexpr INTERNET_PORT kPort = 20650;
    const wchar_t* const    kPath = L"/?ClientId=StereoLoom";

    std::atomic<bool>  s_want{ false };
    std::atomic<Weave> s_state{ Weave::Unknown };
    std::mutex         s_lock;               // (s_socket, and s_ask)
    HINTERNET          s_socket = nullptr;
    int                s_ask = -1;           // (to be sent: 1 on, 0 off, -1 nothing)
    HANDLE             s_wake = nullptr;     // (something to connect or send)
    HANDLE             s_retry = nullptr;    // (wanted again: don't wait out the 2 s)

    bool Send(HINTERNET socket, const char* text)
    {
        return WinHttpWebSocketSend(socket, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, (void*)text, (DWORD)strlen(text)) == NO_ERROR;
    }

    // The number a message gives for a key ("Cmd": 1002); none where it has no such key.
    int Number(const std::string& msg, const char* key, int none)
    {
        const std::string quoted = std::string("\"") + key + "\"";
        size_t at = msg.find(quoted);
        if (at == std::string::npos) return none;
        at = msg.find_first_not_of(" \t\r\n", at + quoted.size());
        if (at == std::string::npos || msg[at] != ':') return none;
        at = msg.find_first_not_of(" \t\r\n\"", at + 1);
        if (at == std::string::npos || (msg[at] != '-' && (msg[at] < '0' || msg[at] > '9'))) return none;
        return atoi(msg.c_str() + at);
    }

    void Take(const std::string& msg)
    {
        const int cmd = Number(msg, "Cmd", 0);
        const int on = cmd == 1001 ? Number(msg, "InterWaveRet", -1) : cmd == 1002 ? Number(msg, "Status", -1) : -1;
        if (on != 0 && on != 1) return;
        const Weave now = on ? Weave::On : Weave::Off;
        if (s_state.exchange(now) != now) Log("AstraDepth3D: its 3D is %s", on ? "on" : "off");
    }

    // Connects, then reads until the connection ends (or is let go: Want).
    void Session()
    {
        const HINTERNET session = WinHttpOpen(L"StereoLoom", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) return;
        WinHttpSetTimeouts(session, 1000, 1000, 2000, 2000);
        const HINTERNET server = WinHttpConnect(session, L"127.0.0.1", kPort, 0);
        const HINTERNET request = server ? WinHttpOpenRequest(server, L"GET", kPath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0) : nullptr;
        HINTERNET socket = nullptr;
        if (request && WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0) &&
            WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(request, nullptr))
            socket = WinHttpWebSocketCompleteUpgrade(request, 0);
        if (request) WinHttpCloseHandle(request);
        if (socket)
        {
            // (Nothing said for hours is as it should be: no time limit on the reading.)
            DWORD forever = 0;
            WinHttpSetOption(socket, WINHTTP_OPTION_RECEIVE_TIMEOUT, &forever, sizeof(forever));
            bool ok = false;
            {
                std::lock_guard<std::mutex> hold(s_lock);
                if (s_want.load()) { s_socket = socket; ok = Send(socket, "{\"Query3DStatus\":1}"); }
            }
            if (ok) Log("AstraDepth3D: connected to its local interface");
            if (s_wake) SetEvent(s_wake);   // (anything asked for before)
            std::string msg;
            char buf[2048];
            while (ok)
            {
                DWORD got = 0;
                WINHTTP_WEB_SOCKET_BUFFER_TYPE type{};
                if (WinHttpWebSocketReceive(socket, buf, sizeof(buf), &got, &type) != NO_ERROR || type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
                msg.append(buf, got);
                const bool whole = type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE || type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE;
                if (whole) { Take(msg); msg.clear(); }
                else if (msg.size() > 65536) break;
            }
            std::lock_guard<std::mutex> hold(s_lock);
            if (s_socket == socket || !ok) WinHttpCloseHandle(socket);   // (else Want closed it)
            s_socket = nullptr;
            s_state = Weave::Unknown;
            if (ok) Log("AstraDepth3D: its local interface is closed");
        }
        if (server) WinHttpCloseHandle(server);
        WinHttpCloseHandle(session);
    }

    void Start()
    {
        static std::once_flag once;
        std::call_once(once, [] {
            s_wake  = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            s_retry = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            std::thread([] {
                for (;;)
                {
                    if (s_want.load()) Session();
                    WaitForSingleObject(s_retry, s_want.load() ? 2000 : INFINITE);
                }
            }).detach();
            // (Sending has a thread too: the ones that ask must not wait for it.)
            std::thread([] {
                for (;;)
                {
                    WaitForSingleObject(s_wake, INFINITE);
                    std::lock_guard<std::mutex> hold(s_lock);
                    if (!s_socket || s_ask < 0) continue;
                    const bool sent = Send(s_socket, s_ask ? "{\"GlobalOpen\":1}" : "{\"GlobalOpen\":0}");
                    Log("AstraDepth3D: asked for its 3D %s%s", s_ask ? "on" : "off", sent ? "" : ": NOT sent");
                    s_ask = -1;
                }
            }).detach();
        });
    }
}

void Want(bool on)
{
    if (s_want.exchange(on) == on) return;
    if (on) { Start(); SetEvent(s_retry); return; }
    HINTERNET let = nullptr;
    {
        std::lock_guard<std::mutex> hold(s_lock);
        let = s_socket;
        s_socket = nullptr;
        s_ask = -1;
    }
    if (let) WinHttpCloseHandle(let);   // (ends the reading)
}

Weave State() { return s_state.load(); }

void Switch(bool on)
{
    {
        std::lock_guard<std::mutex> hold(s_lock);
        s_ask = on ? 1 : 0;
    }
    if (s_wake) SetEvent(s_wake);
}
}
