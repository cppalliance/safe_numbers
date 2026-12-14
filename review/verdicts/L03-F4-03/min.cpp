// L03-F4-03 validator minimization. No harness headers.
// Default build: prints which argument forms from_be_bytes<u32> accepts, checks the accepted
// forms against literal values, and returns 1 if a form named by the finding is rejected.
// -DFORM=<n>: whole-TU check of one form (the build itself is the test). 1..6 are the forms
// of the finding, 10..13 are the spellings that the docs, examples and tests use.

#include <boost/safe_numbers/byte_conversions.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;

namespace
{

using byte_array = std::array<std::byte, 4>;

// Overload resolution fails by deduction, so a requires expression reports it faithfully.
template <typename Arg>
concept accepted = requires(Arg arg) { from_be_bytes<u32>(static_cast<Arg>(arg)); };

template <typename Arg>
concept accepted_le = requires(Arg arg) { from_le_bytes<u32>(static_cast<Arg>(arg)); };

template <typename Arg>
concept accepted_ne = requires(Arg arg) { from_ne_bytes<u32>(static_cast<Arg>(arg)); };

} // namespace

#ifdef FORM

int main()
{
    const u32 x {UINT32_C(0x01020304)};
    byte_array buffer {std::byte {0x01}, std::byte {0x02}, std::byte {0x03}, std::byte {0x04}};
    static_cast<void>(buffer);
#if FORM == 1
    return from_be_bytes<u32>(to_be_bytes(x)) == x ? 0 : 1;
#elif FORM == 2
    return from_le_bytes<u32>(to_le_bytes(x)) == x ? 0 : 1;
#elif FORM == 3
    return from_ne_bytes<u32>(to_ne_bytes(x)) == x ? 0 : 1;
#elif FORM == 4
    return from_be_bytes<u32>(buffer) == x ? 0 : 1;
#elif FORM == 5
    return from_be_bytes<u32>(std::span<std::byte, 4> {buffer}) == x ? 0 : 1;
#elif FORM == 6
    return from_be_bytes<u32>(std::span<std::byte> {buffer}) == x ? 0 : 1;
#elif FORM == 10
    return from_be_bytes<u32>(std::span<const std::byte, 4> {to_be_bytes(x)}) == x ? 0 : 1;
#elif FORM == 11
    return from_be_bytes<u32, 4>(to_be_bytes(x)) == x ? 0 : 1;
#elif FORM == 12
    return from_be_bytes<u32>(std::span<const std::byte> {buffer}) == x ? 0 : 1;
#elif FORM == 13
    return from_be_bytes<u32>(std::as_bytes(std::span {buffer})) == x ? 0 : 1;
#else
#error "FORM must be 1..6 or 10..13"
#endif
}

#else

int main()
{
    auto rejected {0};
    auto wrong {0};

    const auto row = [&rejected](const char* what, const bool ok, const bool claimed)
    {
        std::printf("%-58s %s\n", what, ok ? "accepted" : "REJECTED");
        if (claimed && !ok)
        {
            ++rejected;
        }
    };

    // Forms of the finding.
    row("from_be_bytes<u32>(std::array<std::byte, 4> rvalue)", accepted<byte_array>, true);
    row("from_le_bytes<u32>(std::array<std::byte, 4> rvalue)", accepted_le<byte_array>, true);
    row("from_ne_bytes<u32>(std::array<std::byte, 4> rvalue)", accepted_ne<byte_array>, true);
    row("from_be_bytes<u32>(std::span<std::byte, 4>)", accepted<std::span<std::byte, 4>>, true);
    row("from_be_bytes<u32>(std::span<std::byte>)", accepted<std::span<std::byte>>, true);
    row("from_le_bytes<u32>(std::span<std::byte, 4>)", accepted_le<std::span<std::byte, 4>>, true);
    row("from_ne_bytes<u32>(std::span<std::byte>)", accepted_ne<std::span<std::byte>>, true);
    // Further forms listed by the finding.
    row("from_be_bytes<u32>(std::array<std::byte, 4>&)", accepted<byte_array&>, true);
    row("from_be_bytes<u32>(const std::array<std::byte, 4>&)", accepted<const byte_array&>, true);
    row("from_be_bytes<u32>(std::vector<std::byte>&)", accepted<std::vector<std::byte>&>, true);
    row("from_be_bytes<u32>(std::byte (&)[4])", accepted<std::byte (&)[4]>, true);
    // The declared parameter type (docs synopsis, examples, tests).
    row("from_be_bytes<u32>(std::span<const std::byte, 4>)", accepted<std::span<const std::byte, 4>>, false);
    row("from_be_bytes<u32>(std::span<const std::byte>)", accepted<std::span<const std::byte>>, false);

    // The round trip as value identity, in the spelling of examples/byte_conversions.cpp:113.
    const u32 x {UINT32_C(0x01020304)};
    const byte_array be_bytes {std::byte {0x01}, std::byte {0x02}, std::byte {0x03}, std::byte {0x04}};
    if (to_be_bytes(x) != be_bytes)
    {
        std::printf("to_be_bytes(0x01020304) is not {01,02,03,04}\n");
        ++wrong;
    }
    if (from_be_bytes<u32>(std::span<const std::byte, 4> {to_be_bytes(x)}) != x ||
        from_le_bytes<u32>(std::span<const std::byte, 4> {to_le_bytes(x)}) != x ||
        from_ne_bytes<u32>(std::span<const std::byte, 4> {to_ne_bytes(x)}) != x)
    {
        std::printf("round trip through std::span<const std::byte, 4> lost the value\n");
        ++wrong;
    }
    // Both template arguments given: the array converts implicitly.
    if (from_be_bytes<u32, 4>(to_be_bytes(x)) != x || from_be_bytes<u32, 4>(be_bytes) != u32 {UINT32_C(0x01020304)} ||
        from_le_bytes<u32, 4>(be_bytes) != u32 {UINT32_C(0x04030201)})
    {
        std::printf("call with explicit N gave a wrong value\n");
        ++wrong;
    }
    // Dynamic extent: 4 bytes give the value, 3 bytes throw std::domain_error.
    const std::span<const std::byte> dynamic {be_bytes};
    auto threw {false};
    try
    {
        static_cast<void>(from_be_bytes<u32>(dynamic.first(3)));
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }
    if (from_be_bytes<u32>(dynamic) != x || !threw)
    {
        std::printf("dynamic extent gave a wrong value or did not throw for 3 bytes\n");
        ++wrong;
    }

    std::printf("forms of the finding rejected: %d; wrong values in accepted forms: %d\n", rejected, wrong);
    if (wrong != 0)
    {
        return 3;
    }
    return rejected != 0 ? 1 : 0;
}

#endif // FORM
