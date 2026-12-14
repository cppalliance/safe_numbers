// L06-F3-01: operator>> declares its temporary without an initializer and assigns it to the target
// unconditionally. When the standard extraction's sentry fails (the stream is exhausted or already
// failed), the temporary is never written, so the library reads an indeterminate value: undefined
// behavior. The target then holds whatever an unrelated earlier call left on the stack, and a
// bounded target throws std::domain_error or not depending on those bytes (C.IO.IN.3, C.IO.IN.4).
//
// Oracle: the same extraction from the same exhausted stream into the same target is run twice.
// Between the runs only the content of dead stack memory differs. A defined operation gives the
// same outcome both times.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace boost::safe_numbers;

// Fills a block of stack memory with one byte value and returns. This is defined behavior:
// it only writes its own local array.
[[gnu::noinline]] void prime_stack(const unsigned char byte)
{
    volatile unsigned char buf[32768];
    for (std::size_t i {}; i < sizeof(buf); ++i)
    {
        buf[i] = byte;
    }
}

struct outcome
{
    bool threw {};
    bool fail {};
    unsigned long long value {};
};

// Extracts once from is into a target that starts as init.
template <class T, class U>
[[gnu::noinline]] auto extract(std::istringstream& is, const U init) -> outcome
{
    outcome o {};
    T v {init};
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        o.threw = true;
    }
    o.fail = is.fail();
    const auto raw {static_cast<U>(v)};
    if constexpr (std::is_floating_point_v<U>)
    {
        // Floating targets are reported as their bit pattern.
        static_assert(sizeof(U) == sizeof(o.value));
        std::memcpy(&o.value, &raw, sizeof(raw));
    }
    else
    {
        o.value = static_cast<unsigned long long>(raw);
    }
    return o;
}

// Runs the extraction twice on equal streams and equal targets; returns 1 when the outcomes differ.
template <class T, class U>
auto differs(const char* name, const char* text, const U init, const unsigned char byte1, const unsigned char byte2) -> int
{
    std::istringstream is1 {text};
    prime_stack(byte1);
    const auto o1 {extract<T, U>(is1, init)};

    std::istringstream is2 {text};
    prime_stack(byte2);
    const auto o2 {extract<T, U>(is2, init)};

    const auto bad {o1.threw != o2.threw || o1.value != o2.value || o1.fail != o2.fail};

    std::printf("%s: %s >> \"%s\", target starts as %s:\n"
                "    run 1 (dead stack bytes 0x%02X): threw=%d fail=%d target=%llu (0x%llX)\n"
                "    run 2 (dead stack bytes 0x%02X): threw=%d fail=%d target=%llu (0x%llX)\n",
                bad ? "VIOLATION" : "ok", name, text, std::to_string(init).c_str(),
                static_cast<unsigned>(byte1), static_cast<int>(o1.threw), static_cast<int>(o1.fail), o1.value, o1.value,
                static_cast<unsigned>(byte2), static_cast<int>(o2.threw), static_cast<int>(o2.fail), o2.value, o2.value);

    return bad ? 1 : 0;
}

int main()
{
    auto bad {0};

    // Control: a successful extraction does not depend on dead stack memory.
    if (differs<u32, std::uint32_t>("u32", "41", 7U, 0x11, 0x22) != 0)
    {
        std::printf("setup problem: the control extraction is not deterministic\n");
        return 2;
    }

    // An exhausted stream: the target must not receive an indeterminate value.
    bad |= differs<u32, std::uint32_t>("u32", "", 7U, 0x11, 0x22);
    bad |= differs<u8, std::uint8_t>("u8", "", std::uint8_t {7}, 0x11, 0x22);

    // Bounded target: the failed extraction must set the fail bit and never throw (C.IO.IN.4 item 4).
    // With dead bytes 0x11 the "extracted" value is 17 (inside [10, 20]); with 0x00 it is 0 (outside).
    bad |= differs<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10, 20>", "", std::uint8_t {12}, 0x11, 0x00);
    bad |= differs<bounded_uint<1000U, 5000U>, std::uint16_t>("bounded_uint<1000, 5000>", "", std::uint16_t {1500}, 0x11, 0x00);

    // Floating targets (values shown as bit patterns). Bytes 0x11 form a tiny positive double,
    // bytes 0xFF form a NaN, which bounded_float must never store and which makes it throw.
    bad |= differs<f64, double>("f64", "", 0.5, 0x11, 0xFF);
    bad |= differs<bounded_float<0.0, 1.0>, double>("bounded_float<0.0, 1.0>", "", 0.5, 0x11, 0xFF);

    return bad;
}
