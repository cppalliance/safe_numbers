// H12: C.CA.NOCHANGE.1 downstream of bounded conversions. Prints a digest of every outcome;
// the digest must be the same with and without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT and at -O0.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

static std::uint64_t digest {1469598103934665603ULL};
static long long cases {0};

void mix(std::uint64_t v)
{
    digest ^= v;
    digest *= 1099511628211ULL;
    ++cases;
}

template <typename F>
void obs(F f)
{
    try
    {
        mix(static_cast<std::uint64_t>(f()));
    }
    catch (const std::overflow_error&) { mix(0xF0000001ULL); }
    catch (const std::underflow_error&) { mix(0xF0000002ULL); }
    catch (const std::domain_error&) { mix(0xF0000003ULL); }
}

// B: bounded type, S: safe target, U: its builtin type
template <typename B, typename S, typename U, typename R>
void sweep_unsigned(R lo, R hi)
{
    for (auto av {static_cast<std::uint64_t>(lo)}; av <= static_cast<std::uint64_t>(hi); av += (hi - lo > 300 ? (hi - lo) / 61 : (hi - lo > 100 ? 3 : 1)))
    {
        for (auto bv {static_cast<std::uint64_t>(lo)}; bv <= static_cast<std::uint64_t>(hi); bv += (hi - lo > 300 ? (hi - lo) / 67 : (hi - lo > 100 ? 5 : 1)))
        {
            const B a {sn::opaque(static_cast<R>(av))};
            const B b {sn::opaque(static_cast<R>(bv))};
            obs([&] { return static_cast<U>(static_cast<S>(a) + static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) - static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) * static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) / static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) % static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) << static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) >> static_cast<S>(b)); });
            obs([&] { return static_cast<U>((static_cast<S>(a) * static_cast<S>(b) + static_cast<S>(a)) * static_cast<S>(b)); });
        }
    }
}

template <typename B, typename S, typename U, typename R>
void sweep_signed(R lo, R hi)
{
    for (auto av {static_cast<std::int64_t>(lo)}; av <= static_cast<std::int64_t>(hi); av += (hi - lo > 300 ? (hi - lo) / 61 : (hi - lo > 100 ? 3 : 1)))
    {
        for (auto bv {static_cast<std::int64_t>(lo)}; bv <= static_cast<std::int64_t>(hi); bv += (hi - lo > 300 ? (hi - lo) / 67 : (hi - lo > 100 ? 5 : 1)))
        {
            const B a {sn::opaque(static_cast<R>(av))};
            const B b {sn::opaque(static_cast<R>(bv))};
            obs([&] { return static_cast<U>(static_cast<S>(a) + static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) - static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) * static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) / static_cast<S>(b)); });
            obs([&] { return static_cast<U>(static_cast<S>(a) % static_cast<S>(b)); });
            obs([&] { return static_cast<U>(-static_cast<S>(a)); });
            obs([&] { return static_cast<U>((static_cast<S>(a) * static_cast<S>(b) + static_cast<S>(a)) * static_cast<S>(b)); });
        }
    }
}

int main()
{
    sweep_unsigned<bounded_uint<1U, 31U>, u32, std::uint32_t, std::uint8_t>(1, 31);
    sweep_unsigned<bounded_uint<0U, 15U>, u8, std::uint8_t, std::uint8_t>(0, 15);
    sweep_unsigned<bounded_uint<0U, 40U>, u32, std::uint32_t, std::uint8_t>(0, 40);
    sweep_unsigned<bounded_uint<0U, 255U>, u8, std::uint8_t, std::uint8_t>(0, 255);
#ifndef SN_STRADDLE_ONLY
    sweep_unsigned<bounded_uint<200U, 255U>, u16, std::uint16_t, std::uint8_t>(200, 255);
#endif
#ifndef SN_STRADDLE_ONLY
    sweep_unsigned<bounded_uint<250U, 300U>, u16, std::uint16_t, std::uint16_t>(250, 300);
#endif
    sweep_unsigned<bounded_uint<0U, 70U>, u64, std::uint64_t, std::uint8_t>(0, 70);
#ifndef SN_STRADDLE_ONLY
    sweep_unsigned<bounded_uint<65000U, 70000U>, u32, std::uint32_t, std::uint32_t>(65000, 70000);
#endif
    sweep_signed<bounded_int<-8, 7>, i8, std::int8_t, std::int8_t>(-8, 7);
    sweep_signed<bounded_int<-128, 127>, i8, std::int8_t, std::int8_t>(-128, 127);
    sweep_signed<bounded_int<-100, -1>, i16, std::int16_t, std::int8_t>(-100, -1);
#ifndef SN_STRADDLE_ONLY
    sweep_signed<bounded_int<120, 140>, i16, std::int16_t, std::int16_t>(120, 140);
#endif
    sweep_signed<bounded_int<-46400, 46400>, i32, std::int32_t, std::int32_t>(-46400, 46400);
    std::printf("cases=%lld digest=%016llx\n", cases, static_cast<unsigned long long>(digest));
    return 0;
}
