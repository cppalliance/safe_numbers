// L03-F1-05 validator minimization. No harness headers.
//
// Each CASE is one construction. check.sh builds every case as its own TU.
// CASE 1 to 8 are the claimed holes: each must fail to compile if the contract holds.
// CASE 20 to 24 are controls that the library does reject.
// A build that succeeds prints what the object holds and returns 1.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

#ifndef CASE
#define CASE 1
#endif

int main(int argc, char**)
{
    const bool flag {argc > 0};
    static_cast<void>(flag);

#if CASE == 1
    const bounded_uint<0U, 100U> a(true);
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {1};
#elif CASE == 2
    const bounded_uint<0U, 100U> a {true};
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {1};
#elif CASE == 3
    const bounded_int<-100, 100> a(true);
    const auto held {static_cast<long long>(static_cast<std::int8_t>(a))};
    const long long expected {1};
#elif CASE == 4
    const bounded_int<-100, 100> a {false};
    const auto held {static_cast<long long>(static_cast<std::int8_t>(a))};
    const long long expected {0};
#elif CASE == 5
    // A runtime bool, not a constant
    const bounded_uint<0U, 100U> a(flag);
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {1};
#elif CASE == 6
    // The conflation the design names: a comparison result used as a number
    const bounded_uint<0U, 100U> a(u8{3} < u8{4});
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {1};
#elif CASE == 7
    // Wider underlying type (std::uint32_t)
    const bounded_uint<0U, 100000U> a(true);
    const auto held {static_cast<long long>(static_cast<std::uint32_t>(a))};
    const long long expected {1};
#elif CASE == 8
    // Wider underlying type (std::int64_t)
    const bounded_int<-5000000000LL, 5000000000LL> a {flag};
    const auto held {static_cast<long long>(static_cast<std::int64_t>(a))};
    const long long expected {1};
#elif CASE == 20
    const u8 a(true);
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {-1};
#elif CASE == 21
    const i8 a(true);
    const auto held {static_cast<long long>(static_cast<std::int8_t>(a))};
    const long long expected {-1};
#elif CASE == 22
    const sat_u8 a {true};
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {-1};
#elif CASE == 23
    // The documented bounded_uint constructor takes basis_type, and u8 rejects bool
    const bounded_uint<0U, 100U> a(u8(true));
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {-1};
#elif CASE == 24
    // bool bounds are rejected
    const bounded_uint<false, true> a {u8{0}};
    const auto held {static_cast<long long>(static_cast<std::uint8_t>(a))};
    const long long expected {-1};
#else
#error "unknown CASE"
#endif

    std::printf("VIOLATION: case %d compiles; object holds %lld (builtin conversion gives %lld)\n",
                CASE, held, expected);
    return 1;
}
