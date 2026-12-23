// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-28 (S2): Boost.Charconv hex to_chars keeps the sign bit in the exponent field, so
// every negative subnormal prints as another number. Finding L01-F3-02 (upstream charconv);
// reproducer review/verdicts/L01-F3-02/min.cpp.
// Contract C.CHARCONV.FLOAT.1: the text names the value; the text of -x is "-" followed by the
// text of +x.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/core/lightweight_test.hpp>
#include <string>
#include <system_error>

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

// Hex text of v, or "error" on failure
template <typename T>
auto hex_text(const T v) -> std::string
{
    char buf[128] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), v, chars_format::hex)};
    return r.ec == std::errc{} ? std::string(buf, r.ptr) : std::string{"error"};
}

int main()
{
    // Control: normal values are symmetric
    BOOST_TEST_EQ(hex_text(f64{-1.5}), "-" + hex_text(f64{1.5}));
    BOOST_TEST_EQ(hex_text(f64{-0x1p-1022}), "-" + hex_text(f64{0x1p-1022}));

    // Subnormals
    BOOST_TEST_EQ(hex_text(f64{-0x0.0000000000001p-1022}), "-" + hex_text(f64{0x0.0000000000001p-1022}));
    BOOST_TEST_EQ(hex_text(f64{-0x0.8p-1022}), "-" + hex_text(f64{0x0.8p-1022}));
    BOOST_TEST_EQ(hex_text(f32{-0x0.000002p-126F}), "-" + hex_text(f32{0x0.000002p-126F}));

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    BOOST_TEST_EQ(hex_text(bounded_float<-1.0, 1.0>{-0x0.8p-1022}), "-" + hex_text(bounded_float<-1.0, 1.0>{0x0.8p-1022}));
#endif

    return boost::report_errors();
}
