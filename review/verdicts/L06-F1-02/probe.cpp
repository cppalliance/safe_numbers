// Validator probe for L06-F1-02: engine facts and the first draws, to fix literal values for min.cpp.
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

int main()
{
    std::printf("ranlux24_base min=%" PRIu64 " max=%" PRIu64 "\n",
                static_cast<std::uint64_t>(std::ranlux24_base::min()),
                static_cast<std::uint64_t>(std::ranlux24_base::max()));

    std::ranlux24_base ref {42};
    const std::uint64_t e1 {ref()};
    const std::uint64_t e2 {ref()};
    std::printf("e1=%" PRIu64 " e2=%" PRIu64 " e1+e2*2^24=%" PRIu64 "\n", e1, e2, e1 + (e2 << 24));

    using wide = bounded_uint<0ULL, 1125899906842624ULL>;
    using band = bounded_uint<281474976710656ULL, 562949953421311ULL>;
    static_assert(std::is_same_v<wide::basis_type, u64>);
    static_assert(std::is_same_v<band::basis_type, u64>);

    std::printf("limits<band> min=%" PRIu64 " max=%" PRIu64 "\n",
                static_cast<std::uint64_t>((std::numeric_limits<band>::min)()),
                static_cast<std::uint64_t>((std::numeric_limits<band>::max)()));

    std::ranlux24_base eng {42};
    const boost::random::uniform_int_distribution<wide> dist {wide{281474976710656ULL}, wide{562949953421311ULL}};
    std::printf("a=%" PRIu64 " b=%" PRIu64 "\n", static_cast<std::uint64_t>(dist.a()), static_cast<std::uint64_t>(dist.b()));
    const auto v {static_cast<std::uint64_t>(dist(eng))};
    std::printf("v=%" PRIu64 "\n", v);
    return 0;
}
