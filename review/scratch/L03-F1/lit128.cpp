// Probe: what do _u128 and _i128 return for tokens that are not plain decimal digit strings?
#include <boost/safe_numbers/literals.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;

template <class T>
std::string show(const T v)
{
    return so::to_z(v).str();
}

#define ROW(tok) \
    do { \
        std::string lit, rt; \
        try { lit = show(tok##_u128); } catch (const std::exception& e) { lit = std::string("throws ") + e.what(); } \
        try { rt = show(operator""_u128(sn::opaque(static_cast<const char*>(#tok)))); } catch (const std::exception& e) { rt = std::string("throws ") + e.what(); } \
        std::printf("%-28s _u128 literal: %-45s runtime call: %s\n", #tok, lit.c_str(), rt.c_str()); \
    } while (false)

#define ROWI(tok) \
    do { \
        std::string lit, rt; \
        try { lit = show(tok##_i128); } catch (const std::exception& e) { lit = std::string("throws ") + e.what(); } \
        try { rt = show(operator""_i128(sn::opaque(static_cast<const char*>(#tok)))); } catch (const std::exception& e) { rt = std::string("throws ") + e.what(); } \
        std::printf("%-28s _i128 literal: %-45s runtime call: %s\n", #tok, lit.c_str(), rt.c_str()); \
    } while (false)

int main()
{
    ROW(255);
    ROW(0xFF);
    ROW(0XFF);
    ROW(0b101);
    ROW(1'000);
    ROW(1'000'000);
    ROW(017);
    ROW(1.5);
    ROW(1e3);
    ROW(.5);
    ROW(9.99e2);
    ROW(0x1p4);
    ROW(123456789012345678901234567890.0);
    ROW(340282366920938463463374607431768211455);
    ROW(340282366920938463463374607431768211456);
    ROW(000000000000000000000000000000000000000000000000000000000000000000017);
    ROW(99999999999999999999999999999999999999999999999999999);
    ROWI(255);
    ROWI(0xFF);
    ROWI(0b101);
    ROWI(1'000);
    ROWI(1.5);
    ROWI(1e3);
    ROWI(.5);
    ROWI(170141183460469231731687303715884105727);
    ROWI(170141183460469231731687303715884105728);
    ROWI(340282366920938463463374607431768211455);
    return 0;
}
