// L08-F1-03 minimized, validator's own reproducer (no harness headers).
//
// Documented (doc/modules/ROOT/pages/simd.adoc:213): partial_load reads min(size, N) elements
// and zero fills the remaining lanes; partial_store writes min(size, N) lanes.
// Here size() == 3 and N == 256, so min(size, N) == 3.
// The storage holds 256 elements, so every access the library makes is in bounds.
// Returns 1 and prints "VIOLATION: ..." when the documented behavior does not hold.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

// A contiguous range of u8 whose size() returns Size. Every element starts as 0x55.
template <typename Size>
struct small_range
{
    std::array<u8, 256U> storage {};
    Size count {};

    explicit small_range(const Size n) : count {n}
    {
        storage.fill(u8{std::uint8_t{0x55}});
    }

    auto data() noexcept -> u8* { return storage.data(); }
    auto data() const noexcept -> const u8* { return storage.data(); }
    auto size() const noexcept -> Size { return count; }
};

template <typename Size>
auto run(const char* const name) -> int
{
    using V = simd::vec<u8, 256>;
    auto bad {0};

    // Load: lanes 0, 1, 2 are 0x55 and lane 3 is zero filled
    {
        const small_range<Size> src {Size{3}};
        const auto v {simd::partial_load<V>(src)};
        const auto lane2 {static_cast<unsigned>(static_cast<std::uint8_t>(v[2]))};
        const auto lane3 {static_cast<unsigned>(static_cast<std::uint8_t>(v[3]))};
        const auto lane255 {static_cast<unsigned>(static_cast<std::uint8_t>(v[255]))};
        if (lane2 != 0x55U || lane3 != 0U || lane255 != 0U)
        {
            std::printf("VIOLATION: %s: partial_load lanes 2, 3, 255 are %u, %u, %u; documented 85, 0, 0\n",
                        name, lane2, lane3, lane255);
            bad = 1;
        }
    }

    // Store: elements 0, 1, 2 become 7 and element 3 keeps 0x55
    {
        small_range<Size> dst {Size{3}};
        const V v {u8{std::uint8_t{7}}};
        simd::partial_store(v, dst);
        const auto elem2 {static_cast<unsigned>(static_cast<std::uint8_t>(dst.storage[2]))};
        const auto elem3 {static_cast<unsigned>(static_cast<std::uint8_t>(dst.storage[3]))};
        const auto elem255 {static_cast<unsigned>(static_cast<std::uint8_t>(dst.storage[255]))};
        if (elem2 != 7U || elem3 != 0x55U || elem255 != 0x55U)
        {
            std::printf("VIOLATION: %s: partial_store elements 2, 3, 255 are %u, %u, %u; documented 7, 85, 85\n",
                        name, elem2, elem3, elem255);
            bad = 1;
        }
    }

    return bad;
}

int main()
{
    auto rc {0};

    // Control: identical range, std::size_t size type
    const auto control {run<std::size_t>("size_t size type")};
    if (control != 0)
    {
        std::printf("control failed: the test itself is wrong\n");
        return 2;
    }

    rc |= run<std::uint8_t>("uint8_t size type");

    if (rc == 0)
    {
        std::printf("ok: min(size, N) elements used\n");
    }

    return rc;
}
