// astratest: AstraDepth3D's game list (src/AstraList) read and changed as text:
// what is added is found, what was there stays byte for byte -- Chinese names in
// GBK, whose second bytes look like JSON's own characters, included. Not part of
// the app; needs nothing of Windows:
//   cmake --build build/x64 --config Release --target astratest
//   g++ -std=c++17 -Isrc tools/astratest/astratest.cpp src/AstraList.cpp -o astratest
#include "AstraList.h"
#include <cstdio>
#include <string>

using namespace AstraList;

static int g_fails = 0;
static void Check(const char* what, bool ok) { if (!ok) ++g_fails; printf("%-72s %s\n", what, ok ? "ok" : "FAIL"); }

int main()
{
    const std::string us = "StereoLoom\\StereoLoom.exe";
    // As the real one is laid out: names in GBK (here characters ending in '\', '[', '{', ']', '}' and '"'-like bytes).
    const std::string gbk =
        "{\r\n  \"list\": {\r\n    \"name\": \"\x81\x5C\x82\x5B\x83\x7B\",\r\n    \"games\": [\r\n"
        "      {\r\n        \"title\": \"Doom.exe\",\r\n        \"name\": \"\x84\x5D\x85\x7D\xD6\xD0\",\r\n        \"path\": \"DOOM\\\\Doom.exe\",\r\n        \"type\": \"1\"\r\n      },\r\n"
        "      {\r\n        \"title\": \"Other.exe\",\r\n        \"name\": \"\x81\x5C\",\r\n        \"path\": \"Bin [x64]\\\\Other.exe\",\r\n        \"type\": \"0\"\r\n      }\r\n"
        "    ]\r\n  }\r\n}\r\n";
    {
        std::string t = gbk, type;
        Check("GBK list is read", Readable(t));
        Check("a listed program is found, with its type", Find(t, "doom\\DOOM.EXE", &type) && type == "1");
        Check("one of another type is found, with that type", Find(t, "Bin [x64]\\Other.exe", &type) && type == "0");
        Check("Stereo Loom is not in it yet", !Find(t, us));
        Check("added", Add(t, us) == Result::Done);
        Check("... and found, side by side", Find(t, us, &type) && type == "1");
        Check("... the others still there", Find(t, "DOOM\\Doom.exe") && Find(t, "Bin [x64]\\Other.exe"));
        Check("... laid out as the others are",
              t.find("      },\r\n      {\r\n        \"title\": \"StereoLoom.exe\",\r\n        \"path\": \"StereoLoom\\\\StereoLoom.exe\",\r\n        \"type\": \"1\"\r\n      }\r\n    ]\r\n") != std::string::npos);
        const std::string once = t;
        Check("added again: nothing changes", Add(t, us) == Result::Already && t == once);
        Check("removed", Remove(t, us) == Result::Done);
        Check("... and every byte is as it was", t == gbk);
        Check("removed again: nothing changes", Remove(t, us) == Result::Already && t == gbk);
        Check("the first entry removed leaves a list that reads", Remove(t, "DOOM\\Doom.exe") == Result::Done && Readable(t) &&
              !Find(t, "DOOM\\Doom.exe") && Find(t, "Bin [x64]\\Other.exe"));
        Check("... and the last one too", Remove(t, "Bin [x64]\\Other.exe") == Result::Done && Readable(t) && !Find(t, "Bin [x64]\\Other.exe"));
        Check("... and adding to the empty list", Add(t, us) == Result::Done && Readable(t) && Find(t, us));
    }
    {
        // UTF-8 (with its mark): the bytes after a lead byte are not paired as GBK's.
        std::string t = "\xEF\xBB\xBF{\"games\":[{\"title\":\"A.exe\",\"name\":\"\xE4\xB8\xAD\",\"path\":\"A\\\\A.exe\",\"type\":1}]}";
        const std::string was = t;
        std::string type;
        Check("UTF-8 on one line: read, a number for a type", Find(t, "A\\A.exe", &type) && type == "1");
        Check("... added", Add(t, us) == Result::Done && Readable(t) && Find(t, us) && Find(t, "A\\A.exe"));
        Check("... removed, the program before it untouched", Remove(t, us) == Result::Done && Readable(t) && t.compare(0, was.size() - 2, was, 0, was.size() - 2) == 0);
    }
    {
        std::string t = "{ \"games\": [] }";
        Check("empty list on one line: added", Add(t, us) == Result::Done && Readable(t) && Find(t, us));
        t = "{ \"games\": [ { \"path\": \"A\\\\A.exe\" }, ] }";
        Check("a comma too many: read, and not doubled", Add(t, us) == Result::Done && Readable(t) && Find(t, us) && t.find(",,") == std::string::npos);
        t = "{ \"note\": \"\\\"games\\\": [\", \"games\": [ { \"path\": \"A/A.exe\" } ] }";
        Check("\"games\": [ inside a text is not the list", Add(t, us) == Result::Done && Find(t, us) && Find(t, "A\\A.exe"));
        t = "[ { \"games\": [ { \"path\": \"A\\\\A.exe\" } ] }, { \"games\": [ { \"path\": \"B\\\\B.exe\" } ] } ]";
        Check("several lists: all looked in", Find(t, "B\\B.exe") && Add(t, "B\\B.exe") == Result::Already);
    }
    const char* bad[] = { "", "{", "{}", "[]", "{ \"games\": {} }", "{ \"games\": [ { \"path\": \"A", "{ \"games\": [ ] } x", "// a comment\n{ \"games\": [] }", "{ \"games\" [] }" };
    for (const char* b : bad)
    {
        std::string t = b;
        char what[128]; snprintf(what, sizeof(what), "not a list, left alone: %.40s", b);
        for (char* c = what; *c; ++c) if (*c == '\n') *c = ' ';
        Check(what, Add(t, us) == Result::NotAList && Remove(t, us) == Result::NotAList && t == b);
    }
    {
        // (A list cut off anywhere: never changed, never a crash.)
        bool ok = true;
        for (size_t n = 0; n + 3 < gbk.size(); ++n) { std::string t = gbk.substr(0, n); ok = ok && Add(t, us) == Result::NotAList && t == gbk.substr(0, n); }
        Check("cut off at any byte: left alone", ok);
        std::string deep(100000, '[');
        Check("nested without end: left alone", Add(deep, us) == Result::NotAList);
    }
    Check("entries: a folder and a program", ValidEntry(us) && ValidEntry("My Games (x86)\\Game 1.EXE"));
    const char* wrong[] = { "", "StereoLoom.exe", "\\StereoLoom.exe", "A\\", "C:\\A.exe", "A\\B\\C.exe", "..\\A.exe", "A\\.exe", "A\\A.dll", "A\\\"A.exe", "\xE4\xB8\xAD\\A.exe", "A\nB\\A.exe" };
    for (const char* w : wrong) { std::string t = gbk; Check((std::string("not an entry: ") + (w[0] ? "" : "(empty)") + w).c_str(), !ValidEntry(w) && Add(t, w) == Result::BadEntry && t == gbk); }
    printf("%d failed\n", g_fails);
    return g_fails ? 1 : 0;
}
