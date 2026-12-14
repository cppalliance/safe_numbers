// L06-F3-03 minimized (validator). No harness headers. One case per process: min <case>.
// Exit 0: contract holds. Exit 1: silent wrong value. Exit 3: std::terminate was called.
//
// Expected values by hand:
//   bit_ceil(150) = 256 (128 < 150 <= 256); 256 > 200 and 256 does not fit std::uint8_t
//   bit_ceil(200) = 256; 256 does not fit std::uint8_t
//   bit_ceil(40)  = 64 (32 < 40 <= 64); 64 > 50
//   bit_floor(12) = 8 (8 <= 12 < 16); 8 < 10
//   bit_ceil(100) = 128, inside [0, 255] (control)

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

using namespace boost::safe_numbers;

// Returns v through a volatile so the optimizer cannot fold the input.
[[gnu::noinline]] static auto hide(const std::uint8_t v) -> std::uint8_t
{
    volatile std::uint8_t t {v};
    return t;
}

static void on_terminate()
{
    std::printf("TERMINATE: std::terminate was called\n");
    std::fflush(nullptr);
    std::_Exit(3);
}

// The exact result is outside what B can hold, so an exception must reach this catch.
template <class B, class F>
static auto must_report(const char* what, const std::uint8_t x, F f) -> int
{
    try
    {
        const B b {hide(x)};
        const B r {f(b)};
        const auto raw {static_cast<unsigned>(static_cast<std::uint8_t>(r))};
        std::printf("VIOLATION: %s returned %u and reported nothing\n", what, raw);
        return 1;
    }
    catch (const std::exception& e)
    {
        std::printf("ok: %s reported: %s\n", what, e.what());
        return 0;
    }
}

int main(int argc, char** argv)
{
    std::set_terminate(on_terminate);
    const std::string c {argc > 1 ? argv[1] : ""};

    if (c == "ceil150")
    {
        using B = bounded_uint<0U, 200U>;
        return must_report<B>("bit_ceil(bounded_uint<0U, 200U>{150}), exact 256,", 150, [](const B b) { return bit_ceil(b); });
    }
    if (c == "ceil200")
    {
        using B = bounded_uint<0U, 255U>;
        return must_report<B>("bit_ceil(bounded_uint<0U, 255U>{200}), exact 256,", 200, [](const B b) { return bit_ceil(b); });
    }
    if (c == "ceil40")
    {
        using B = bounded_uint<0U, 50U>;
        return must_report<B>("bit_ceil(bounded_uint<0U, 50U>{40}), exact 64,", 40, [](const B b) { return bit_ceil(b); });
    }
    if (c == "floor12")
    {
        using B = bounded_uint<10U, 20U>;
        return must_report<B>("bit_floor(bounded_uint<10U, 20U>{12}), exact 8,", 12, [](const B b) { return bit_floor(b); });
    }
    if (c == "ctor64")
    {
        // Control: the same out-of-domain value given to the constructor is catchable.
        using B = bounded_uint<0U, 50U>;
        return must_report<B>("bounded_uint<0U, 50U>{64} (control)", 64, [](const B b) { return b; });
    }
    if (c == "ceil100")
    {
        // Control: a result inside the domain.
        const bounded_uint<0U, 255U> b {hide(100)};
        const auto raw {static_cast<unsigned>(static_cast<std::uint8_t>(bit_ceil(b)))};
        std::printf("%s: bit_ceil(bounded_uint<0U, 255U>{100}) returned %u (control, want 128)\n", raw == 128U ? "ok" : "VIOLATION", raw);
        return raw == 128U ? 0 : 1;
    }

    std::printf("usage: min ceil150|ceil200|ceil40|floor12|ctor64|ceil100\n");
    return 2;
}
