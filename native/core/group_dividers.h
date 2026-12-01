#pragma once

#include "win32_path.h"
#include <filesystem>

namespace atrium {
struct GroupDividers {
    using Query = BOOL(WINAPI*)(LPCWSTR key, LPCWSTR defaultName);
    using Set = BOOL(WINAPI*)(LPCWSTR key, LPCWSTR defaultName, BOOL enabled);
    Query query = nullptr;
    Set set = nullptr;
    static const GroupDividers& Get()
    {
        static const GroupDividers plugin = [] {
            GroupDividers api;
            const auto exe = ModulePath();
            if (exe.empty())
                return api;
            const auto dll = std::filesystem::path(exe).parent_path() / L"Plugins" / L"Atrium.GroupDividers.dll";
            if (HMODULE module = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
                api.query = reinterpret_cast<Query>(GetProcAddress(module, "AtriumDividerQueryV2"));
                api.set = reinterpret_cast<Set>(GetProcAddress(module, "AtriumDividerSetV2"));
                if (!api.query || !api.set) {
                    FreeLibrary(module);
                    return GroupDividers{};
                }
            }
            return api;
        }();
        return plugin;
    }
};
} // namespace atrium
