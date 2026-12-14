// HX-01 reach probe (validator). Counts how many out-of-range source values a narrowing
// bounded -> bounded conversion lets through, and checks a few other width pairs.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

// Sweeps every value of bounded_uint<0, 100000> into To; prints silent and thrown counts.
template <class To>
void sweep(const char* name, const std::uint32_t target_max)
{
    auto silent {0L};
    auto threw {0L};
    auto wrong_in_range {0L};

    for (std::uint32_t v {0U}; v <= 100000U; ++v)
    {
        const bounded_uint<0U, 100000U> src {u32 {v}};
        try
        {
            const auto to {static_cast<To>(src)};
            const auto got {static_cast<std::uint32_t>(
                static_cast<typename To::basis_type::basis_type>(static_cast<typename To::basis_type>(to)))};
            if (v > target_max)
            {
                ++silent;
            }
            else if (got != v)
            {
                ++wrong_in_range;
            }
        }
        catch (const std::domain_error&)
        {
            if (v > target_max)
            {
                ++threw;
            }
            else
            {
                ++wrong_in_range;
            }
        }
    }

    std::printf("%s: out-of-range inputs: %ld returned silently, %ld threw; in-range inputs mishandled: %ld\n",
                name, silent, threw, wrong_in_range);
}

int main()
{
    sweep<bounded_uint<0U, 255U>>("bounded_uint<0,100000> -> bounded_uint<0,255>", 255U);
    sweep<bounded_uint<0U, 100U>>("bounded_uint<0,100000> -> bounded_uint<0,100>", 100U);

    // i16 basis -> i8 basis with a sign flip: 200 becomes -56.
    volatile std::int16_t v16 {200};
    const std::int16_t r16 {v16};
    const bounded_int<-1000, 1000> s16 {i16 {r16}};
    try
    {
        const auto t {static_cast<bounded_int<-100, 100>>(s16)};
        std::printf("bounded_int<-1000,1000>{200} -> bounded_int<-100,100> returned %d\n",
                    static_cast<int>(static_cast<std::int8_t>(static_cast<i8>(t))));
    }
    catch (const std::domain_error&)
    {
        std::printf("bounded_int<-1000,1000>{200} -> bounded_int<-100,100> threw std::domain_error\n");
    }

    // u64 basis -> u32 basis: 2^32 + 7.
    volatile std::uint64_t v64 {4294967303ULL};
    const std::uint64_t r64 {v64};
    const bounded_uint<0ULL, 1099511627776ULL> s64 {u64 {r64}};
    try
    {
        const auto t {static_cast<bounded_uint<0U, 4294967295U>>(s64)};
        std::printf("bounded_uint<0,2^40>{2^32+7} -> bounded_uint<0,2^32-1> returned %u\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(static_cast<u32>(t))));
    }
    catch (const std::domain_error&)
    {
        std::printf("bounded_uint<0,2^40>{2^32+7} -> bounded_uint<0,2^32-1> threw std::domain_error\n");
    }

    return 0;
}
