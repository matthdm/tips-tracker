#include "ToolboxVersion.h"

#include <vector>

#include <Windows.h>

namespace tips {

std::string running_toolbox_version()
{
    const HMODULE toolbox = GetModuleHandleW(L"GWToolboxdll.dll");
    if (!toolbox) return {};
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(toolbox, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    return product_version_of(path);
}

std::string product_version_of(const wchar_t* path)
{
    DWORD unused = 0;
    const DWORD size = GetFileVersionInfoSizeW(path, &unused);
    if (size == 0) return {};
    std::vector<unsigned char> info(size);
    if (!GetFileVersionInfoW(path, 0, size, info.data())) return {};

    // The string table is looked up by language and code page. Toolbox's file declares one pair ("Translation") and
    // files its strings under another, so the declared pair is tried first and then the usual ones.
    struct Translation {
        WORD language;
        WORD codepage;
    };
    std::vector<Translation> tables;
    Translation* declared = nullptr;
    UINT bytes = 0;
    if (VerQueryValueW(info.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&declared), &bytes) && declared) {
        for (UINT i = 0; i < bytes / sizeof(Translation); ++i) tables.push_back(declared[i]);
    }
    for (const Translation usual : {Translation{0x0409, 0x04E4}, Translation{0x0409, 0x04B0}, Translation{0x0409, 0x0000}, Translation{0x0000, 0x04B0}}) {
        tables.push_back(usual);
    }

    for (const auto& table : tables) {
        wchar_t key[64];
        swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\ProductVersion", table.language, table.codepage);
        wchar_t* value = nullptr;
        UINT chars = 0;
        if (!VerQueryValueW(info.data(), key, reinterpret_cast<void**>(&value), &chars) || !value) continue;
        std::string version;
        for (UINT i = 0; i < chars && value[i]; ++i) {
            if (value[i] > 0x7E) return {}; // a version is plain text; anything else is not one we can compare
            version += static_cast<char>(value[i]);
        }
        return version;
    }
    return {};
}

} // namespace tips
