#pragma once

// Keep the fork's per-user resources separate even when no data directory
// has been selected yet or the configured drive is temporarily unavailable.
namespace lume::custom_profile {
inline constexpr wchar_t Name[] = L"LumeCustom";
inline constexpr wchar_t DisplayName[] = L"Lume Custom";
inline constexpr wchar_t RegistryKey[] = L"Software\\LumeCustom";
inline constexpr wchar_t ShellMutex[] = L"Local\\LumeCustomNativeShell";
}
