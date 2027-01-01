// Wrapper for <clocale> include
module;
#include <clocale>

export module locale;
import std.compat;

namespace std
{
export using ::lconv;
export using ::setlocale;
export using ::localeconv;
};

// Modules cannot export the <clocale> macros, so LC_ALL is re-exported as a
// constant. Its numeric value is platform-dependent (glibc: 6; mingw-w64/UCRT:
// 0) and setlocale() rejects unknown category values, so capture the
// platform's own value instead of hardcoding one - hardcoding glibc's 6 made
// every setlocale() call fail on MSYS2.
constexpr uint8_t platformLCAll{ static_cast<uint8_t> (LC_ALL) };
#undef LC_ALL
export constexpr uint8_t LC_ALL{ platformLCAll };