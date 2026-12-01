#include "../../core/win32_path.h"

#include <filesystem>
#include <fstream>
#include <set>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace {
std::set<std::wstring, std::less<>> ReadGroupEnds()
{
    const auto module = atrium::ModulePath(reinterpret_cast<HMODULE>(&__ImageBase));
    std::ifstream input(std::filesystem::path(module).parent_path() / L"GroupDividers.txt", std::ios::binary);
    std::set<std::wstring, std::less<>> ends;
    std::string line;
    while (std::getline(input, line)) {
        if (line.starts_with("\xEF\xBB\xBF"))
            line.erase(0, 3);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty() || line.size() > 4096)
            continue;
        const int bytes = static_cast<int>(line.size());
        std::wstring name(line.size(), L'\0');
        const int chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line.data(), bytes, name.data(), bytes);
        if (chars > 0) {
            name.resize(chars);
            ends.insert(std::move(name));
        }
    }
    return ends;
}
}

extern "C" __declspec(dllexport) BOOL WINAPI AtriumDividerAfterV1(LPCWSTR name) noexcept
{
    try {
        static const auto ends = ReadGroupEnds();
        return name && ends.contains(name);
    } catch (...) {
        return FALSE;
    }
}

// Per-user overrides follow the task key, even when two shortcuts have the same label.
// No value means to use the original name-based group file.
constexpr wchar_t kOverrides[] = L"Software\\Atrium\\GroupDividers";

extern "C" __declspec(dllexport) BOOL WINAPI AtriumDividerQueryV2(LPCWSTR key, LPCWSTR defaultName) noexcept
{
    DWORD value = 0, bytes = sizeof(value);
    if (key && *key && RegGetValueW(HKEY_CURRENT_USER, kOverrides, key, RRF_RT_REG_DWORD, nullptr, &value, &bytes) == ERROR_SUCCESS)
        return value != 0;
    return AtriumDividerAfterV1(defaultName);
}

extern "C" __declspec(dllexport) BOOL WINAPI AtriumDividerSetV2(LPCWSTR key, LPCWSTR defaultName, BOOL enabled) noexcept
{
    if (!key || !*key)
        return FALSE;
    if (!!enabled == !!AtriumDividerAfterV1(defaultName)) {
        const LSTATUS s = RegDeleteKeyValueW(HKEY_CURRENT_USER, kOverrides, key);
        return s == ERROR_SUCCESS || s == ERROR_FILE_NOT_FOUND || s == ERROR_PATH_NOT_FOUND;
    }
    const DWORD value = enabled ? 1 : 0;
    return RegSetKeyValueW(HKEY_CURRENT_USER, kOverrides, key, REG_DWORD, &value, sizeof(value)) == ERROR_SUCCESS;
}
