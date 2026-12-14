// L09-F1 H4: utilities on handler types. How many on_error calls, which kinds, which result?
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

struct one_handler
{
    template <class T>
    constexpr auto on_error(error_kind, T, const char*) const noexcept -> T { return T {1}; }
};

struct max_handler
{
    template <class T>
    constexpr auto on_error(error_kind, T, const char*) const noexcept -> T { return std::numeric_limits<T>::max(); }
};

struct zero_handler
{
    template <class T>
    constexpr auto on_error(error_kind, T, const char*) const noexcept -> T { return T {0}; }
};

template <class H>
void show(const char* name)
{
    using T = basic_u8<H>;
    const auto mk = [](unsigned v) { return T {sn::opaque(static_cast<std::uint8_t>(v))}; };
    std::printf("%s: div_ceil(10,0)=%u div_ceil(0,0)=%u div_ceil(255,0)=%u next_multiple_of(10,0)=%u next_multiple_of(255,2)=%u "
                "ipow(16,3)=%u ipow(2,8)=%u ipow(3,6)=%u abs_diff(3,5)=%u\n",
                name, static_cast<unsigned>(static_cast<std::uint8_t>(div_ceil(mk(10), mk(0)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(div_ceil(mk(0), mk(0)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(div_ceil(mk(255), mk(0)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(next_multiple_of(mk(10), mk(0)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(next_multiple_of(mk(255), mk(2)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(ipow(mk(16), mk(3)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(ipow(mk(2), mk(8)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(ipow(mk(3), mk(6)))),
                static_cast<unsigned>(static_cast<std::uint8_t>(abs_diff(mk(3), mk(5)))));
}

int main()
{
    using T = basic_u8<sn::recording_handler>;
    const auto mk = [](unsigned v) { return T {sn::opaque(static_cast<std::uint8_t>(v))}; };
    const auto rec = [&](const char* what, auto&& f) {
        sn::reset_record(true);
        const auto r {f()};
        std::printf("recording: %s = %u, calls %d:", what, static_cast<unsigned>(static_cast<std::uint8_t>(r)), sn::record().calls);
        for (const auto& c : sn::record().log)
        {
            std::printf(" (kind %d, fallback %u, \"%s\")", static_cast<int>(c.kind), static_cast<unsigned>(c.fallback[0]), c.msg);
        }
        std::printf("\n");
    };
    rec("10 / 0", [&] { return mk(10) / mk(0); });
    rec("10 % 0", [&] { return mk(10) % mk(0); });
    rec("div_ceil(10, 0)", [&] { return div_ceil(mk(10), mk(0)); });
    rec("div_ceil(0, 0)", [&] { return div_ceil(mk(0), mk(0)); });
    rec("div_ceil(255, 0)", [&] { return div_ceil(mk(255), mk(0)); });
    rec("next_multiple_of(10, 0)", [&] { return next_multiple_of(mk(10), mk(0)); });
    rec("next_multiple_of(255, 2)", [&] { return next_multiple_of(mk(255), mk(2)); });
    rec("ipow(16, 3)", [&] { return ipow(mk(16), mk(3)); });
    rec("ipow(2, 8)", [&] { return ipow(mk(2), mk(8)); });
    rec("ipow(3, 6)", [&] { return ipow(mk(3), mk(6)); });
    rec("ipow(2, 200)", [&] { return ipow(mk(2), mk(200)); });
    show<one_handler>("one_handler");
    show<max_handler>("max_handler");
    show<zero_handler>("zero_handler");
    std::printf("noexcept(div_ceil) on recording handler: %d\n", static_cast<int>(noexcept(div_ceil(mk(1), mk(1)))));
    return 0;
}
