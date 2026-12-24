// AstraList.cpp -- see AstraList.h.
#include "AstraList.h"
#include <vector>

namespace
{
    struct Item { size_t begin = 0, end = 0; std::string path, type; bool hasPath = false; };   // (one { } of a list: its bytes, [begin, end))
    struct List { size_t open = 0, close = 0; std::vector<Item> items; };                        // (just after '[', and at ']')

    unsigned char At(const std::string& s, size_t i) { return i < s.size() ? (unsigned char)s[i] : 0; }
    bool Space(unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
    char Lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

    bool SamePath(const std::string& a, const std::string& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i)
        {
            const char x = a[i] == '/' ? '\\' : a[i], y = b[i] == '/' ? '\\' : b[i];
            if (Lower(x) != Lower(y)) return false;
        }
        return true;
    }

    bool IsUtf8(const std::string& s)
    {
        for (size_t i = 0; i < s.size();)
        {
            const unsigned char c = At(s, i);
            const int more = c < 0x80 ? 0 : (c >= 0xC2 && c <= 0xDF) ? 1 : (c >= 0xE0 && c <= 0xEF) ? 2 : (c >= 0xF0 && c <= 0xF4) ? 3 : -1;
            if (more < 0) return false;
            for (int k = 1; k <= more; ++k) if ((At(s, i + k) & 0xC0) != 0x80) return false;
            i += (size_t)more + 1;
        }
        return true;
    }

    // Reads through the JSON once, noting every "games" list. No tree is built: only
    // where things are is wanted. A comma too many is let pass; anything else that is
    // not JSON ends it (false), and the file is then not touched.
    class Reader
    {
    public:
        explicit Reader(const std::string& text) : t(text), gbk(!IsUtf8(text)) {}
        std::vector<List> lists;

        bool Run()
        {
            if (At(t, 0) == 0xEF && At(t, 1) == 0xBB && At(t, 2) == 0xBF) i = 3;
            if (!Value(0, nullptr, nullptr)) return false;
            Skip();
            while (i < t.size() && t[i] == '\0') ++i;   // (some programs leave a closing zero)
            return i == t.size();
        }

    private:
        const std::string& t;
        const bool gbk;
        size_t i = 0;

        void Skip() { while (i < t.size() && Space(At(t, i))) ++i; }

        bool String(std::string& out)
        {
            out.clear();
            if (At(t, i) != '"') return false;
            for (++i; i < t.size();)
            {
                const unsigned char c = At(t, i);
                if (c == '"') { ++i; return true; }
                if (c == '\\')
                {
                    const unsigned char e = At(t, i + 1);
                    if (e == 'u')
                    {
                        unsigned v = 0;
                        for (int k = 2; k < 6; ++k)
                        {
                            const char h = Lower((char)At(t, i + k));
                            const int d = h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : -1;
                            if (d < 0) return false;
                            v = v * 16 + (unsigned)d;
                        }
                        out += v < 0x80 ? (char)v : '?';   // (only ASCII is looked for)
                        i += 6;
                        continue;
                    }
                    if (i + 1 >= t.size()) return false;
                    out += e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e == 'b' ? '\b' : e == 'f' ? '\f' : (char)e;
                    i += 2;
                    continue;
                }
                // (GBK: a lead byte and the byte after it are one character, whatever that byte looks like.)
                if (gbk && c >= 0x81 && c <= 0xFE && At(t, i + 1) >= 0x40) { out.append(t, i, 2); i += 2; continue; }
                out += (char)c;
                ++i;
            }
            return false;
        }

        // One value. item: filled where it is an entry of a list; text: a string's or number's own.
        bool Value(int depth, Item* item, std::string* text, List* list = nullptr)
        {
            if (depth > 64) return false;
            Skip();
            const unsigned char c = At(t, i);
            if (c == '{')
            {
                if (item) item->begin = i;
                ++i;
                for (;;)
                {
                    Skip();
                    if (At(t, i) == ',') { ++i; continue; }
                    if (At(t, i) == '}') { ++i; break; }
                    std::string key, val;
                    if (!String(key)) return false;
                    Skip();
                    if (At(t, i) != ':') return false;
                    ++i;
                    Skip();
                    if (key == "games" && At(t, i) == '[')
                    {
                        List l;
                        if (!Value(depth + 1, nullptr, nullptr, &l)) return false;
                        lists.push_back(l);
                        continue;
                    }
                    if (!Value(depth + 1, nullptr, &val)) return false;
                    if (item && key == "path") { item->path = val; item->hasPath = true; }
                    if (item && key == "type") item->type = val;
                }
                if (item) item->end = i;
                return true;
            }
            if (c == '[')
            {
                ++i;
                if (list) list->open = i;
                for (;;)
                {
                    Skip();
                    if (At(t, i) == ',') { ++i; continue; }
                    if (At(t, i) == ']') { if (list) list->close = i; ++i; return true; }
                    Item it;
                    if (!Value(depth + 1, &it, nullptr)) return false;
                    if (list && it.end > it.begin) list->items.push_back(it);
                }
            }
            if (c == '"') { std::string s; if (!String(s)) return false; if (text) *text = s; return true; }
            const size_t from = i;   // (a number, true, false, null)
            while (i < t.size() && ((At(t, i) >= '0' && At(t, i) <= '9') || (At(t, i) >= 'a' && At(t, i) <= 'z') ||
                                    At(t, i) == '-' || At(t, i) == '+' || At(t, i) == '.' || At(t, i) == 'E')) ++i;
            if (i == from) return false;
            if (text) *text = t.substr(from, i - from);
            return true;
        }
    };

    bool ReadLists(const std::string& text, std::vector<List>& out)
    {
        Reader r(text);
        if (!r.Run() || r.lists.empty()) return false;
        out = r.lists;
        return true;
    }

    const Item* FindItem(const std::vector<List>& lists, const std::string& entry, const List** in = nullptr)
    {
        for (const List& l : lists)
            for (const Item& it : l.items)
                if (it.hasPath && SamePath(it.path, entry)) { if (in) *in = &l; return &it; }
        return nullptr;
    }

    // The white space a line starts with, where `at` is the first thing on it ("" when it is not).
    std::string Indent(const std::string& t, size_t at)
    {
        size_t b = at;
        while (b > 0 && (t[b - 1] == ' ' || t[b - 1] == '\t')) --b;
        return b > 0 && t[b - 1] == '\n' ? t.substr(b, at - b) : std::string();
    }

    std::string Quoted(const std::string& s)
    {
        std::string o = "\"";
        for (char c : s) { if (c == '\\' || c == '"') o += '\\'; o += c; }
        return o + "\"";
    }
}

namespace AstraList
{
    bool ValidEntry(const std::string& e)
    {
        const size_t cut = e.find('\\');
        if (cut == std::string::npos || cut == 0 || cut + 1 >= e.size() || e.size() > 400 || e.find('\\', cut + 1) != std::string::npos) return false;
        for (char c : e)
            if ((unsigned char)c < 0x20 || (unsigned char)c > 0x7E || c == '"' || c == '/' || c == ':' || c == '*' || c == '?' || c == '<' || c == '>' || c == '|')
                return false;
        const std::string dir = e.substr(0, cut), exe = e.substr(cut + 1);
        if (dir == "." || dir == ".." || exe.size() < 5) return false;
        return SamePath(exe.substr(exe.size() - 4), ".exe");
    }

    bool Readable(const std::string& text)
    {
        std::vector<List> lists;
        return ReadLists(text, lists);
    }

    bool Find(const std::string& text, const std::string& entry, std::string* type)
    {
        std::vector<List> lists;
        if (!ReadLists(text, lists)) return false;
        const Item* it = FindItem(lists, entry);
        if (it && type) *type = it->type;
        return it != nullptr;
    }

    Result Add(std::string& text, const std::string& entry)
    {
        if (!ValidEntry(entry)) return Result::BadEntry;
        std::vector<List> lists;
        if (!ReadLists(text, lists)) return Result::NotAList;
        if (FindItem(lists, entry)) return Result::Already;
        const List& l = lists.front();
        const std::string nl = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
        // (Laid out as the entries before it are; each on its own line where the list is.)
        const size_t bracket = l.close;
        const std::string closeIndent = Indent(text, bracket);
        std::string pad = l.items.empty() ? closeIndent + "  " : Indent(text, l.items.back().begin);
        if (pad.empty()) pad = closeIndent + "  ";
        size_t end = bracket;
        while (end > l.open && Space(At(text, end - 1))) --end;
        const bool comma = end > l.open && text[end - 1] != ',';
        const std::string title = entry.substr(entry.find('\\') + 1);
        const std::string add = std::string(comma ? "," : "") + nl + pad + "{" + nl +
                                pad + "  \"title\": " + Quoted(title) + "," + nl +
                                pad + "  \"path\": " + Quoted(entry) + "," + nl +
                                pad + "  \"type\": \"1\"" + nl + pad + "}" + nl + closeIndent;
        text = text.substr(0, end) + add + text.substr(bracket);
        return Result::Done;
    }

    Result Remove(std::string& text, const std::string& entry)
    {
        std::vector<List> lists;
        if (!ReadLists(text, lists)) return Result::NotAList;
        const List* l = nullptr;
        const Item* it = FindItem(lists, entry, &l);
        if (!it) return Result::Already;
        // With the comma that joined it: the one before, or for the first entry the one after.
        size_t b = it->begin, e = it->end;
        size_t before = b;
        while (before > l->open && Space(At(text, before - 1))) --before;
        if (before > l->open && text[before - 1] == ',') b = before - 1;
        else
        {
            size_t after = e;
            while (after < l->close && Space(At(text, after))) ++after;
            if (after < l->close && text[after] == ',')
            {
                e = after + 1;
                while (e < l->close && Space(At(text, e))) ++e;   // (the next entry takes its place)
            }
        }
        text = text.substr(0, b) + text.substr(e);
        return Result::Done;
    }
}
