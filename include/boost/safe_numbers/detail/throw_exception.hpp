// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// BOOST_THROW_EXCEPTION fits our needs for CPU tasks
// We need to define our own version of thrown exception so that we can also handle the device environment
// This is the only file in the lib that should attempt inclusion of boost/throw_exception.hpp

#ifndef BOOST_SAFE_NUMBERS_THROW_EXCEPTION_HPP
#define BOOST_SAFE_NUMBERS_THROW_EXCEPTION_HPP

#include <boost/safe_numbers/device_error_reporting.hpp>

#ifndef BOOST_SAFE_NUMBERS_BUILD_MODULE

#include <boost/throw_exception.hpp>
#include <boost/config.hpp>
#include <cstdlib>

#endif // BOOST_SAFE_NUMBERS_BUILD_MODULE

// Two-argument form: (exception_type, message)
// On host: constructs and throws the exception with the message.
// On a GPU device backend (CUDA or SYCL): forwards to the device error reporter,
// which itself branches host/device internally.
#ifdef BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT

#define BOOST_SAFE_NUMBERS_THROW_EXCEPTION(exc_type, msg) boost::safe_numbers::detail::report_device_error(boost::safe_numbers::detail::to_exception_enum<exc_type>(), __FILE__, __LINE__, msg)

#else

namespace boost::safe_numbers::detail {

template <typename Exception>
[[noreturn]] BOOST_SAFE_NUMBERS_NOINLINE BOOST_SAFE_NUMBERS_COLD
void throw_exception_outlined(const char* const msg, const boost::source_location& loc)
{
    boost::throw_exception(Exception(msg), loc);
}

} // namespace boost::safe_numbers::detail

#define BOOST_SAFE_NUMBERS_THROW_EXCEPTION(exc_type, msg) boost::safe_numbers::detail::throw_exception_outlined<exc_type>(msg, BOOST_CURRENT_LOCATION)

#endif // BOOST_SAFE_NUMBERS_HAS_GPU_SUPPORT

// Wraps the whole throw expression of a constant-evaluated branch, where a throw stops the build.
// Without exceptions a throw does not compile, so a call to a function that is not constexpr stops
// the build instead. Variadic, so that a comma can not split the argument. Clang 14 with -std=c++2b and
// libstdc++ 12 takes these branches at run time as well, so the function stops the program.
#ifdef BOOST_NO_EXCEPTIONS

namespace boost::safe_numbers::detail {

[[noreturn]] BOOST_SAFE_NUMBERS_HOST_DEVICE inline void constant_evaluation_violation() noexcept
{
    #if defined(__CUDA_ARCH__) || defined(__SYCL_DEVICE_ONLY__)
    BOOST_SAFE_NUMBERS_UNREACHABLE;
    #else
    std::abort();
    #endif
}

} // namespace boost::safe_numbers::detail

#define BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(...) boost::safe_numbers::detail::constant_evaluation_violation()

#else

#define BOOST_SAFE_NUMBERS_CONSTEXPR_THROW(...) __VA_ARGS__

#endif // BOOST_NO_EXCEPTIONS

#endif // BOOST_SAFE_NUMBERS_THROW_EXCEPTION_HPP
