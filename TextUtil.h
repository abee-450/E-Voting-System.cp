#pragma once
// Small text helpers shared by the window and the backend bridge.

#include <string>
#include <vector>

namespace Text {
    std::string Trim(const std::string& s);
    bool StartsWith(const std::string& s, const std::string& prefix);
    bool IsDigits(const std::string& s);
    std::vector<std::string> Lines(const std::string& s);
    std::string After(const std::string& s, const std::string& marker);   // text after marker, or s
    std::string ValueAfterColon(const std::string& line);                 // "Seal   : 123" -> "123"

    std::wstring Widen(const std::string& s);
    std::string Narrow(const std::wstring& s);
    std::wstring ForWindow(const std::string& s);                         // \n -> \r\n for edit boxes
}
