// L01-F1-06 validator control: what std::from_chars (the oracle C.CHARCONV.FROM.3 names) leaves in
// a double preset to 1.5 on failure. Standard library only. Prints a table. Exit 0 when the value
// is unmodified in every failing row, 1 otherwise.

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <system_error>

int main()
{
    auto bad {0};
    for (const auto* text : {"xyz", "", "+1.0", "1e400", "-1e400", "1e-400", "-1e-400"})
    {
        auto d {1.5};
        const auto r {std::from_chars(text, text + std::strlen(text), d)};
        std::printf("std::from_chars(double) %-9s ec=%-19s ptr=+%d after=%g signbit=%d\n", text,
                    r.ec == std::errc {} ? "ok" :
                    r.ec == std::errc::invalid_argument ? "invalid_argument" :
                    r.ec == std::errc::result_out_of_range ? "result_out_of_range" : "other",
                    static_cast<int>(r.ptr - text), d, static_cast<int>(std::signbit(d)));
        if (r.ec == std::errc {} || d != 1.5)
        {
            bad = 1;
        }
    }
    for (const auto* text : {"xyz", "1e39", "1e-50"})
    {
        auto f {1.5F};
        const auto r {std::from_chars(text, text + std::strlen(text), f)};
        std::printf("std::from_chars(float)  %-9s ec=%-19s ptr=+%d after=%g signbit=%d\n", text,
                    r.ec == std::errc {} ? "ok" :
                    r.ec == std::errc::invalid_argument ? "invalid_argument" :
                    r.ec == std::errc::result_out_of_range ? "result_out_of_range" : "other",
                    static_cast<int>(r.ptr - text), static_cast<double>(f), static_cast<int>(std::signbit(f)));
        if (r.ec == std::errc {} || f != 1.5F)
        {
            bad = 1;
        }
    }
    return bad;
}
