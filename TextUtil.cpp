#include "TextUtil.h"

#include <windows.h>

namespace Text {

    std::string Trim(const std::string& s) {
        const char* space = " \t\r\n";
        size_t first = s.find_first_not_of(space);
        if (first == std::string::npos)
            return "";
        size_t last = s.find_last_not_of(space);
        return s.substr(first, last - first + 1);
    }

    bool StartsWith(const std::string& s, const std::string& prefix) {
        return s.compare(0, prefix.size(), prefix) == 0;
    }

    bool IsDigits(const std::string& s) {
        if (s.empty())
            return false;
        for (char c : s)
            if (c < '0' || c > '9')
                return false;
        return true;
    }

    std::vector<std::string> Lines(const std::string& s) {
        std::vector<std::string> lines;
        std::string line;
        for (char c : s) {
            if (c == '\n') {
                lines.push_back(line);
                line.clear();
            }
            else if (c != '\r') {
                line += c;
            }
        }
        if (!line.empty())
            lines.push_back(line);
        return lines;
    }

    std::string After(const std::string& s, const std::string& marker) {
        size_t pos = s.find(marker);
        if (pos == std::string::npos)
            return s;
        return s.substr(pos + marker.size());
    }

    std::string ValueAfterColon(const std::string& line) {
        size_t pos = line.find(':');
        if (pos == std::string::npos)
            return "";
        return Trim(line.substr(pos + 1));
    }

    std::wstring Widen(const std::string& s) {
        if (s.empty())
            return L"";
        int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
        std::wstring w(n, L'\0');
        MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n);
        return w;
    }

    std::string Narrow(const std::wstring& w) {
        if (w.empty())
            return "";
        int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string s(n, '\0');
        WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
        return s;
    }

    std::wstring ForWindow(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (c == '\r')
                continue;
            if (c == '\n')
                out += '\r';
            out += c;
        }
        return Widen(out);
    }
}
