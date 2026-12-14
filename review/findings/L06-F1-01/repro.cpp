// L06-F1-01: the library's safe integer types as bounds of bounded_uint and bounded_int.
// C.BOUNDED.BOUNDTYPES.1 (b): the declarations must compile and have the domain given by the bound values.
// This TU is rejected today (the safe types are not structural), which run.sh reports as the violation.
// When it compiles, it checks the domain and returns 0 if the contract holds.
// With -DSN_L06_F1_01_CONTROL the same program uses builtin bounds: it must build and return 0.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

#ifdef SN_L06_F1_01_CONTROL

using percent = bounded_uint<std::uint8_t{0}, std::uint8_t{100}>;
using celsius = bounded_int<std::int8_t{-40}, std::int8_t{85}>;

#else

// doc/modules/ROOT/pages/random.adoc:113
using percent = bounded_uint<u8{0}, u8{100}>;

// doc/modules/ROOT/pages/bounded_int.adoc:14 ("including the library's i8, i16, etc.")
using celsius = bounded_int<i8{-40}, i8{85}>;

#endif

template <typename T, typename U>
auto rejects(const U value) -> bool
{
    try
    {
        const T x {value};
        static_cast<void>(x);
        return false;
    }
    catch (const std::domain_error&)
    {
        return true;
    }
}

int main()
{
    auto failures {0};

    if (!std::is_same_v<percent::basis_type, u8> || !std::is_same_v<celsius::basis_type, i8>)
    {
        std::printf("VIOLATION: wrong basis_type\n");
        ++failures;
    }

    const percent lo {std::uint8_t{0}};
    const percent hi {std::uint8_t{100}};
    if (static_cast<std::uint8_t>(lo) != 0 || static_cast<std::uint8_t>(hi) != 100 || !rejects<percent>(std::uint8_t{101}))
    {
        std::printf("VIOLATION: the bounded_uint with bounds 0 and 100 does not have the domain [0, 100]\n");
        ++failures;
    }

    const celsius cold {std::int8_t{-40}};
    const celsius hot {std::int8_t{85}};
    if (static_cast<std::int8_t>(cold) != -40 || static_cast<std::int8_t>(hot) != 85 ||
        !rejects<celsius>(std::int8_t{-41}) || !rejects<celsius>(std::int8_t{86}))
    {
        std::printf("VIOLATION: the bounded_int with bounds -40 and 85 does not have the domain [-40, 85]\n");
        ++failures;
    }

    if (std::numeric_limits<percent>::max() != hi || std::numeric_limits<celsius>::min() != cold)
    {
        std::printf("VIOLATION: numeric_limits does not report the bounds\n");
        ++failures;
    }

    return failures == 0 ? 0 : 1;
}
