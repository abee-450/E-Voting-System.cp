#pragma once
// Small pop-up window that asks for the Admin PIN.

#include <windows.h>
#include <string>

// Returns false when the admin presses Cancel or closes the pop-up.
bool AskAdminPin(HWND owner, const std::wstring& title, const std::wstring& prompt, std::wstring& pin);
