// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_CONFIG_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_CONFIG_HPP

#include <boost/safe_numbers/detail/config.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

// The feature-test macros are only reliable after <version> (libstdc++ defines nothing earlier)
#if __has_include(<version>)
#  include <version>
#endif

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

// MSVC 14.5 Win32 /O2 access-violates inside the vectorized signed kernels.
// The array backend is the form those kernels special-case below.
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86) && !defined(BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND)
#  define BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND
#endif

// libstdc++ 16 ships <simd> but defines only __glibcxx_simd, never __cpp_lib_simd.
// Defining BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND selects the portable fallback.
#if (defined(__cpp_lib_simd) || defined(__glibcxx_simd)) && !defined(BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND)
#  define BOOST_SAFE_NUMBERS_HAS_STD_SIMD
#endif

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
#  include <simd>
#endif

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_CONFIG_HPP
