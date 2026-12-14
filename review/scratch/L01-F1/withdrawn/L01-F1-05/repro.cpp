// L01-F1-05: operator>> declares "underlying_type temp;" without an initializer, runs
// "is >> temp" and then assigns "v = static_cast<LibType>(temp)" unconditionally. When the
// stream is already exhausted (or already failed) the standard extraction does not write temp,
// so the library reads an uninitialized variable: the target receives whatever the stack held,
// and a bounded target throws std::domain_error or not depending on that garbage.
// (PLAN 1 and 3: undefined behavior reachable from valid code; C.IO.IN.3; C.IO.IN.4 item 4)
//
// Method: read the only number in the stream, fill the dead stack below the current frame with
// a byte pattern, extract again, and repeat with a second pattern. The builtin control keeps
// its value. A stored value that changes with the pattern can only come from uninitialized memory.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

// Fills 16 KiB of stack below the caller's frame with pattern
[[gnu::noinline]] auto fill_dead_stack(const unsigned char pattern) -> void
{
    volatile unsigned char pad[16384];
    for (std::size_t i {0}; i < sizeof(pad); ++i)
    {
        pad[i] = pattern;
    }
}

template <class T>
[[gnu::noinline]] auto extract(std::istream& is, T& v, bool& threw) -> void
{
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }
}

struct result
{
    unsigned long long value;
    bool threw;
    bool failed;
};

// Reads "1", then extracts again from the exhausted stream after filling the dead stack
template <class T, class B>
auto second_read(const unsigned char pattern) -> result
{
    std::istringstream is {"1"};
    T v {B {1}};
    auto threw {false};
    extract(is, v, threw);
    fill_dead_stack(pattern);
    extract(is, v, threw);
    return {static_cast<unsigned long long>(static_cast<B>(v)), threw, is.fail()};
}

template <class T, class B>
auto check(const char* name) -> int
{
    const auto a {second_read<T, B>(0x0F)};
    const auto b {second_read<T, B>(0x33)};
    auto bad {0};

    if (a.value != b.value)
    {
        std::printf("VIOLATION: %s after extraction from an exhausted stream holds 0x%llx with stack fill 0x0F "
                    "and 0x%llx with stack fill 0x33 (it held 1 before): uninitialized read\n",
                    name, a.value, b.value);
        bad = 1;
    }

    if (a.threw || b.threw)
    {
        std::printf("VIOLATION: %s >> (exhausted stream) threw std::domain_error: stack fill 0x0F threw=%d, "
                    "stack fill 0x33 threw=%d\n",
                    name, static_cast<int>(a.threw), static_cast<int>(b.threw));
        bad = 1;
    }

    if (bad == 0)
    {
        std::printf("ok: %s holds 0x%llx after extraction from an exhausted stream with both stack fills, no exception\n",
                    name, a.value);
    }

    return bad;
}

int main()
{
    auto bad {0};

    // Control: the builtin extraction leaves its target alone when the stream is exhausted
    bad |= check<unsigned, unsigned>("unsigned (builtin control)");

    bad |= check<u8, std::uint8_t>("u8");
    bad |= check<u16, std::uint16_t>("u16");
    bad |= check<u32, std::uint32_t>("u32");
    bad |= check<u64, std::uint64_t>("u64");
    bad |= check<sat_u32, std::uint32_t>("sat_u32");

    // Bounded targets: the garbage is range checked, so the same read loop ends with or
    // without an exception depending on what the stack held
    bad |= check<bounded_uint<1U, 20U>, std::uint8_t>("bounded_uint<1U, 20U>");
    bad |= check<bounded_uint<1U, 1000U>, std::uint16_t>("bounded_uint<1U, 1000U>");

    return bad;
}
