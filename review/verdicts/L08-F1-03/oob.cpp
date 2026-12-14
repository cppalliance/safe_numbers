// L08-F1-03, consequence check: a range whose storage ends at its capacity.
//
// The container owns exactly 200 heap elements and reports size() == 200 through an 8-bit
// size type. Documented: partial_store writes min(200, 256) == 200 lanes and partial_load
// reads 200 elements. Build with clang-asan: any access past element 199 is reported.
// Argument "load" checks partial_load, anything else checks partial_store.
// Control: build with -DSIZE_TYPE=std::size_t; both calls are then clean under ASan.

#include <boost/safe_numbers/simd.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#ifndef SIZE_TYPE
#  define SIZE_TYPE std::uint8_t
#endif

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

class heap_range
{
    std::unique_ptr<u8[]> p_ {std::make_unique<u8[]>(200U)};

public:

    auto data() noexcept -> u8* { return p_.get(); }
    auto data() const noexcept -> const u8* { return p_.get(); }
    auto size() const noexcept -> SIZE_TYPE { return SIZE_TYPE{200}; }
};

int main(const int argc, char** argv)
{
    using V = simd::vec<u8, 256>;
    heap_range r {};

    if (argc > 1 && std::strcmp(argv[1], "load") == 0)
    {
        const auto v {simd::partial_load<V>(r)};
        std::printf("load done, lane 255 is %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(v[255])));
    }
    else
    {
        const V v {u8{std::uint8_t{7}}};
        simd::partial_store(v, r);
        std::printf("store done\n");
    }

    return 0;
}
