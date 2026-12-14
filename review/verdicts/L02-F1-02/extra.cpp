// L02-F1-02 validator: side claims (Boost engine, bounded type, shifted ranges).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/random/mersenne_twister.hpp>

#include <cstdint>
#include <exception>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    // boost::random::mt19937, i128 in [INT64_MIN, INT64_MAX].
    {
        boost::random::mt19937 eng {42};
        boost::random::uniform_int_distribution<i128> dist {i128 {INT64_MIN}, i128 {INT64_MAX}};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (!(dist.a() <= v && v <= dist.b()))
            {
                ++out;
            }
        }
        std::cout << "i128 [INT64_MIN, INT64_MAX] boost::mt19937: out=" << out << "\n";
    }
    // std::mt19937_64 on the same range: control.
    {
        std::mt19937_64 eng {42};
        boost::random::uniform_int_distribution<i128> dist {i128 {INT64_MIN}, i128 {INT64_MAX}};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            if (!(dist.a() <= v && v <= dist.b()))
            {
                ++out;
            }
        }
        std::cout << "i128 [INT64_MIN, INT64_MAX] std::mt19937_64: out=" << out << "\n";
    }
    // One value fewer and one value more than 2^64: controls with std::mt19937.
    {
        std::mt19937 eng {42};
        boost::random::uniform_int_distribution<i128> d1 {i128 {INT64_MIN + 1}, i128 {INT64_MAX}};
        boost::random::uniform_int_distribution<i128> d2 {i128 {INT64_MIN}, i128 {INT64_MAX} + i128 {1}};
        auto out {0};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v1 {d1(eng)};
            const auto v2 {d2(eng)};
            if (!(d1.a() <= v1 && v1 <= d1.b()) || !(d2.a() <= v2 && v2 <= d2.b()))
            {
                ++out;
            }
        }
        std::cout << "i128 2^64-1 values and 2^64+1 values, std::mt19937: out=" << out << "\n";
    }
    // u64 and i64 full range with std::mt19937 (2^64 values, the whole type).
    {
        std::mt19937 eng {42};
        boost::random::uniform_int_distribution<i64> dist;
        auto neg {0};
        for (int i {0}; i < 1000; ++i)
        {
            if (dist(eng) < i64 {0})
            {
                ++neg;
            }
        }
        std::cout << "i64 full range std::mt19937: negatives=" << neg << " of 1000\n";
    }
    // bounded_uint<65536, 131071> with an 8-bit engine.
    {
        using b_t = bounded_uint<65536U, 131071U>;
        std::independent_bits_engine<std::mt19937, 8, std::uint8_t> eng {42};
        boost::random::uniform_int_distribution<b_t> dist;
        auto threw {0};
        auto ok {0};
        const char* what {""};
        for (int i {0}; i < 1000; ++i)
        {
            try
            {
                const auto v {dist(eng)};
                static_cast<void>(v);
                ++ok;
            }
            catch (const std::domain_error& e)
            {
                ++threw;
                what = "std::domain_error";
            }
            catch (const std::exception& e)
            {
                ++threw;
                what = "other std::exception";
            }
        }
        std::cout << "bounded_uint<65536, 131071> 8-bit engine: ok=" << ok << " threw=" << threw << " (" << what << ")\n";
    }
    return 0;
}
