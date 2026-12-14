// Utilities on strict_ types: an error inside ipow, abs_diff, next_multiple_of, div_ceil must end in
// std::exit(EXIT_FAILURE) with no output (C.UTIL.IPOW.1 "follows the overflow policy", C.POLICY.STRICT.1).
#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdlib>

using namespace boost::safe_numbers;

int main()
{
    int bad {0};
    const auto must_exit = [&](const char* what, auto&& f) {
        const auto res {sn::run_in_child(f)};
        if (res.how != sn::child_end::exited || res.code != EXIT_FAILURE || !res.out.empty())
        {
            std::printf("VIOLATION: %s: expected exit(EXIT_FAILURE) with no output, child %s\n", what, res.describe().c_str());
            ++bad;
        }
    };
    const auto u = [](unsigned v) { return strict_u8 {sn::opaque(static_cast<std::uint8_t>(v))}; };
    const auto s = [](int v) { return strict_i8 {sn::opaque(static_cast<std::int8_t>(v))}; };
    must_exit("ipow(strict_u8 2, 8)", [&] { const auto r {ipow(u(2), u(8))}; std::printf("returned %u", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    must_exit("ipow(strict_u8 16, 3)", [&] { const auto r {ipow(u(16), u(3))}; std::printf("returned %u", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    must_exit("next_multiple_of(strict_u8 255, 2)", [&] { const auto r {next_multiple_of(u(255), u(2))}; std::printf("returned %u", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    must_exit("div_ceil(strict_u8 10, 0)", [&] { const auto r {div_ceil(u(10), u(0))}; std::printf("returned %u", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    must_exit("abs_diff(strict_i8 127, -128)", [&] { const auto r {abs_diff(s(127), s(-128))}; std::printf("returned %d", static_cast<int>(static_cast<std::int8_t>(r))); });
    // success values in-process
    if (ipow(u(2), u(7)) != u(128) || ipow(u(3), u(5)) != u(243) || next_multiple_of(u(250), u(5)) != u(250) || div_ceil(u(255), u(2)) != u(128) ||
        abs_diff(s(100), s(-27)) != s(127))
    {
        std::printf("VIOLATION: a strict_ utility returned a wrong value on a valid input\n");
        ++bad;
    }
    std::printf("violations %d\n", bad);
    return bad == 0 ? 0 : 1;
}
