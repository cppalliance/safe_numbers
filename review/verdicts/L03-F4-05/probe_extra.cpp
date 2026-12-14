// Probe: constant evaluation, other policy forms, negative values and wider _BitInt targets.
#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

// Constant evaluation: these compile only if the conversion yields the truncated value.
static_assert(static_cast<unsigned _BitInt(7)>(u8 {200}) == 72);
static_assert(static_cast<_BitInt(7)>(i8 {100}) == -28);
static_assert(static_cast<unsigned _BitInt(7)>(u8 {100}) == 100);

namespace
{

volatile std::uint8_t in_u8 {200};
volatile std::int8_t in_i8 {-100};
volatile std::uint16_t in_u16 {600};
volatile std::uint64_t in_u64 {0x2'0000'0001ULL};

template <typename Target, typename Source>
void show(const char* what, const Source src)
{
    try
    {
        const auto got {static_cast<long long>(static_cast<Target>(src))};
        std::printf("%-55s returned %lld\n", what, got);
    }
    catch (const std::exception& e)
    {
        std::printf("%-55s threw: %s\n", what, e.what());
    }
}

} // namespace

int main()
{
    show<unsigned _BitInt(7)>("unsigned _BitInt(7) <- sat_u8 {200}", sat_u8 {in_u8});
    show<_BitInt(7)>("_BitInt(7) <- i8 {-100} (min -64)", i8 {in_i8});
    show<_BitInt(7)>("_BitInt(7) <- bounded_int<-128, 127> {-100}", bounded_int<-128, 127> {static_cast<std::int8_t>(in_i8)});
    show<unsigned _BitInt(9)>("unsigned _BitInt(9) <- u16 {600} (max 511)", u16 {in_u16});
    show<unsigned _BitInt(33)>("unsigned _BitInt(33) <- u64 {2^33 + 1}", u64 {in_u64});
    show<unsigned _BitInt(7)>("unsigned _BitInt(7) <- u64 {2^33 + 1} (smaller sizeof)", u64 {in_u64});
    show<unsigned _BitInt(8)>("unsigned _BitInt(8) <- u8 {200} (full width)", u8 {in_u8});
    return 0;
}
