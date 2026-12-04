// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_SIMD_HPP
#define BOOST_SAFE_NUMBERS_SIMD_HPP

// boost::safe_numbers::simd::vec<T, N>: N safe numbers of type T checked a whole
// vector at a time. Built on C++26 <simd> when the standard library provides it,
// and on a portable std::array backend otherwise, with the same interface.

#include <boost/safe_numbers/detail/simd/config.hpp>
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/detail/simd/vec.hpp>
#include <boost/safe_numbers/detail/simd/unsigned_ops.hpp>
#include <boost/safe_numbers/detail/simd/signed_ops.hpp>
#include <boost/safe_numbers/detail/simd/float_ops.hpp>

#endif // BOOST_SAFE_NUMBERS_SIMD_HPP
