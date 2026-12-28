// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// UNVALIDATED U-01: raised by review/critique/CRITIQUE.md; never filed by a hunter or checked by a
// validator. It asserts the opposite of the Q-04 answer (a) in C.UINT.CTOR.2 and C.BOUNDED.CTOR.1:
// a bounded type built from a wider builtin must range check the argument, not its truncation to
// the basis type. It passes once that constructor rejects or range checks such arguments.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/core/lightweight_test.hpp>

#if defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wconversion"
#  pragma clang diagnostic ignored "-Wsign-conversion"
#  pragma clang diagnostic ignored "-Wimplicit-int-conversion"
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wconversion"
#  pragma GCC diagnostic ignored "-Wsign-conversion"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4244)
#  pragma warning(disable : 4245)
#endif

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

// Returns its argument through a volatile so the conversion happens at run time
template <typename T>
T runtime_value(const T v)
{
    volatile T r {v};
    return r;
}

int main()
{
    // Documented usage keeps working: an in-range int argument
    const bounded_uint<0U, 100U> documented {100};
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(documented)), 100U);

    // 300 is outside [0, 100]; its low byte (44) is inside and must not be stored
    BOOST_TEST_THROWS(static_cast<void>(bounded_uint<0U, 100U>(runtime_value(300))), std::domain_error);

    // -1 is outside [0, 255]; its conversion to the u8 basis (255) must not be stored
    BOOST_TEST_THROWS(static_cast<void>(bounded_uint<0U, 255U>(runtime_value(-1))), std::domain_error);

    // 65636 is outside [0, 1000]; its low 16 bits (100) must not be stored
    BOOST_TEST_THROWS(static_cast<void>(bounded_uint<0U, 1000U>(runtime_value(65636))), std::domain_error);

    // Signed: 200 is outside [-100, 100]; its conversion to the i8 basis (-56) must not be stored
    BOOST_TEST_THROWS(static_cast<void>(bounded_int<-100, 100>(runtime_value(200))), std::domain_error);

    return boost::report_errors();
}

#if defined(__clang__)
#  pragma clang diagnostic pop
#elif defined(__GNUC__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
