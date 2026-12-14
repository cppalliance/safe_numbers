// L03-F4-04 validator minimization. No harness oracle headers.
// Property under test (C.LIMITS.INT.1, C.LIMITS.FLOAT.1, C.LIMITS.BOUNDED.1, limits.adoc:68-70):
// every static constant of std::numeric_limits<basis_type> exists in the specialization of the
// safe type. has_denorm and has_denorm_loss are deprecated in C++23 but still members of
// std::numeric_limits, so the expected answer for every row below is the literal `true`.
// Build with -std=c++20 (expected: exit 0) and with -std=c++23 or -std=c++26 (observed: exit 1).

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <limits>

template <typename T>
concept has_denorm_members = requires
{
    std::numeric_limits<T>::has_denorm;
    std::numeric_limits<T>::has_denorm_loss;
};

// Positive control for the probe: a member every specialization has in every mode
template <typename T>
concept has_round_style_member = requires { std::numeric_limits<T>::round_style; };

// Negative control for the probe: a member no specialization has
template <typename T>
concept has_bogus_member = requires { std::numeric_limits<T>::no_such_member; };

using namespace boost::safe_numbers;

namespace
{

int check(const char* name, const bool basis_has, const bool safe_has)
{
    // Literal expectation: the basis type has the members, so the safe type must too
    const auto ok {basis_has && safe_has};
    std::printf("%-28s basis:%d safe:%d %s\n", name, basis_has, safe_has, ok ? "ok" : "VIOLATION: member missing on the safe type");
    return ok ? 0 : 1;
}

} // namespace

int main()
{
    std::printf("__cplusplus=%ld\n", static_cast<long>(__cplusplus));

    // The probe itself must work: present member seen, absent member not seen
    static_assert(has_round_style_member<u8> && has_round_style_member<std::uint8_t>);
    static_assert(!has_bogus_member<u8> && !has_bogus_member<std::uint8_t>);

    auto bad {0};
    bad += check("u8", has_denorm_members<std::uint8_t>, has_denorm_members<u8>);
    bad += check("i32", has_denorm_members<std::int32_t>, has_denorm_members<i32>);
    bad += check("f64", has_denorm_members<double>, has_denorm_members<f64>);
    bad += check("sat_u128", has_denorm_members<boost::int128::uint128>, has_denorm_members<sat_u128>);
    bad += check("bounded_uint<0U, 100U>", has_denorm_members<std::uint8_t>, has_denorm_members<bounded_uint<0U, 100U>>);
    bad += check("bounded_int<-5, 5>", has_denorm_members<std::int8_t>, has_denorm_members<bounded_int<-5, 5>>);
#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    bad += check("bounded_float<0.0, 1.0>", has_denorm_members<double>, has_denorm_members<bounded_float<0.0, 1.0>>);
#endif

    return bad == 0 ? 0 : 1;
}
