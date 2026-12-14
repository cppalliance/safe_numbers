// HX-01 minimized. No harness headers.
// A bounded -> bounded conversion whose source value lies outside the target bounds must throw
// std::domain_error (C.BOUNDED.CONV.2). Returns 0 when it does, 1 when a value comes back.

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>

using namespace boost::safe_numbers;

// Outcome of one conversion: 0 threw std::domain_error, 1 returned a value, 2 threw something else.
template <class To, class From>
int convert_outcome(const From from, long long& returned)
{
    try
    {
        const auto to {static_cast<To>(from)};
        using target_basis = typename To::basis_type;
        using target_raw = typename target_basis::basis_type;
        returned = static_cast<long long>(static_cast<target_raw>(static_cast<target_basis>(to)));
        return 1;
    }
    catch (const std::domain_error&)
    {
        return 0;
    }
    catch (const std::exception& e)
    {
        std::printf("unexpected exception type: %s\n", e.what());
        return 2;
    }
}

int main()
{
    auto bad {0};

    // Volatile reads keep the inputs out of constant folding.
    volatile std::uint32_t vu {65580U}; // 65536 + 44, inside [0, 100000], outside [0, 255]
    volatile std::int32_t vi {65541};   // 65536 + 5, inside [-100000, 100000], outside [-100, 100]
    volatile std::uint32_t vok {200U};  // inside both [0, 100000] and [0, 255]
    const std::uint32_t raw_u {vu};
    const std::int32_t raw_i {vi};
    const std::uint32_t raw_ok {vok};

    const bounded_uint<0U, 100000U> a {u32 {raw_u}};
    const bounded_int<-100000, 100000> c {i32 {raw_i}};
    const bounded_uint<0U, 100000U> ok {u32 {raw_ok}};

    // The sources hold what was stored.
    if (static_cast<std::uint32_t>(a) != 65580U || static_cast<std::int32_t>(c) != 65541)
    {
        std::printf("setup problem: the source objects do not hold the stored values\n");
        return 2;
    }

    auto returned {0LL};

    // Control 1: an in-range value converts and is preserved.
    if (convert_outcome<bounded_uint<0U, 255U>>(ok, returned) != 1 || returned != 200)
    {
        std::printf("control failed: in-range 200 was not preserved\n");
        return 2;
    }

    // Control 2: the sibling operator (bounded -> u8) rejects the same value.
    auto sibling_threw {false};
    try
    {
        const auto narrow {static_cast<u8>(a)};
        std::printf("control: static_cast<u8>(a) returned %u\n",
                    static_cast<unsigned>(static_cast<std::uint8_t>(narrow)));
    }
    catch (const std::domain_error&)
    {
        sibling_threw = true;
    }
    std::printf("control: static_cast<u8>(bounded_uint<0, 100000>{65580}) %s\n",
                sibling_threw ? "threw std::domain_error" : "did not throw");

    // Case 1: bounded_uint, u32 basis -> u8 basis.
    auto rc {convert_outcome<bounded_uint<0U, 255U>>(a, returned)};
    if (rc == 1)
    {
        std::printf("VIOLATION: bounded_uint<0, 100000>{65580} -> bounded_uint<0, 255> returned %lld, "
                    "expected std::domain_error\n", returned);
        bad = 1;
    }
    else if (rc == 2)
    {
        bad = 1;
    }

    // Case 2: bounded_int, i32 basis -> i8 basis.
    rc = convert_outcome<bounded_int<-100, 100>>(c, returned);
    if (rc == 1)
    {
        std::printf("VIOLATION: bounded_int<-100000, 100000>{65541} -> bounded_int<-100, 100> returned %lld, "
                    "expected std::domain_error\n", returned);
        bad = 1;
    }
    else if (rc == 2)
    {
        bad = 1;
    }

    if (bad == 0)
    {
        std::printf("ok: both out-of-range conversions threw std::domain_error\n");
    }

    return bad;
}
