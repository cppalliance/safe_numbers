// Copyright 2023 - 2026 Jonathan Grant <jg@jguk.org>
// Copyright 2025 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_HPP

/**
 * @file compile_assert.h
 * @brief Header file providing a macro for compile-time assertions builds.
 */

// Utilize GCC attribute error as part of an optimized build to stop when conditions
// are not met. This is at build time, by the compiler, when it does redundant code
// removal, aka dead code removal.
//
// Implemented in C, it can be used in C++ projects as well.
//
// compile_assert() is kept as a macro so GCC shows the line it's invoked as in
// any asserts that fire. (If changed to inline, GCC shows the inline function code instead)
//
// Note this relies upon an optimized compiler build, in -O0 builds, it "compiles out". It also
// compiles out when AddressSanitizer or HWAddressSanitizer is active.


/**
 * @brief Utilize GCC attribute error to stop when conditions
 * are not met. This is at build time, by the compiler, when it does redundant code
 * removal, aka dead code removal.
 *
 * Implemented in C, it can be used in C++ projects as well.
 *
 * @note compile_assert() is kept as a macro so GCC shows the line it's invoked as in
 * any asserts that fire. (If changed to inline, GCC shows the inline function code instead)
 *
 * @note This only works in an Optimized build; in -O0 builds, and under AddressSanitizer
 * or HWAddressSanitizer, it "compiles out".
 *
 * @note Future work: The description isn't logged yet - never will be, just note
 * to the programmer to refer to when they look up the file and line number of the compiler
 * output.
 */

// BOOST_SAFE_NUMBERS_COMPILE_ASSERT() takes an optional message: (expr) or (expr, "why").
#define BOOST_SAFE_NUMBERS_CA_FIRST(first, ...) first
#define BOOST_SAFE_NUMBERS_CA_MSG(...) BOOST_SAFE_NUMBERS_CA_MSG_(__VA_ARGS__, "")
#define BOOST_SAFE_NUMBERS_CA_MSG_(expression, message, ...) message

// Every macro below is inactive where the mechanism can not work.
// Under AddressSanitizer or HWAddressSanitizer, GCC 15 and 16 keep in memory a value they would
// otherwise fold, so a check in code that never runs stops the build.
// Device code can not call an undefined function, and GCC can not declare one in a named module.
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_HWADDRESS__) || defined(__CUDA_ARCH__) || defined(__SYCL_DEVICE_ONLY__)
#define BOOST_SAFE_NUMBERS_CA_INACTIVE
#elif defined(BOOST_SAFE_NUMBERS_BUILD_MODULE) && defined(__GNUC__) && !defined(__clang__)
#define BOOST_SAFE_NUMBERS_CA_INACTIVE
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(hwaddress_sanitizer)
#define BOOST_SAFE_NUMBERS_CA_INACTIVE
#endif
#endif

#ifdef __GNUC__

// The compile-time-error mechanism relies on the GCC/Clang function 'error' attribute.
// GCC has always supported it; Clang only supports it from version 14. If the feature is
// requested on a compiler that lacks it (for example Clang 13), fail with a clear message
// instead of the confusing -Wunknown-attributes diagnostic that -Werror turns into an error.
// The request is an error there under AddressSanitizer too.
#if defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !(defined(__has_attribute) && __has_attribute(error))
#error "BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT requires the 'error' function attribute, available on GCC and on Clang 14 or later."
#endif

#if defined(__OPTIMIZE__) && defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !defined(BOOST_SAFE_NUMBERS_CA_INACTIVE)
#define BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE
#endif
#endif // __GNUC__

#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT

/**
 * @brief Function to stop compilation with an error message if a compile_assert condition is not satisfied.
 * There is no implementation as it is only used to stop the compiler.
 * @see compile_assert
 */

// The failure function carries the error message via the error attribute. Its name is
// made unique per expansion with __COUNTER__ so that two assertions with different
// messages in one translation unit do not redeclare the same symbol with conflicting
// attributes (clang -Wignored-attributes).
// __nothrow__: Clang cannot report the attribute on the invoke that a try block or a live destructor
// would need, and the call then survives to the link, which a shared library accepts.
#define BOOST_SAFE_NUMBERS_CA_CAT2(a, b) a##b
#define BOOST_SAFE_NUMBERS_CA_CAT(a, b) BOOST_SAFE_NUMBERS_CA_CAT2(a, b)

/**
 * @def compile_assert
 * @brief Macro for compile-time assertions.
 * @param expression The compile-time condition to be checked.
 * @param message Optional description of the assertion; defaults to "" when omitted.
 */
#define BOOST_SAFE_NUMBERS_CA_ASSERT_IMPL(expression, message, fn) \
    do { \
        void fn() __attribute__ ((error(message), __nothrow__)); \
        if (!(expression)) { \
            fn(); \
        } \
    } while (0)
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT(...) \
    BOOST_SAFE_NUMBERS_CA_ASSERT_IMPL(BOOST_SAFE_NUMBERS_CA_FIRST(__VA_ARGS__), BOOST_SAFE_NUMBERS_CA_MSG(__VA_ARGS__), BOOST_SAFE_NUMBERS_CA_CAT(_compile_assert_fail_, __COUNTER__))


// CONST_P turns a provably-constant precondition violation into a build error. The optional
// trailing arguments name the operands that must be compile-time constants for the check to
// fire; with none given, the condition itself is the guarded operand:
//
//   CONST_P(condition, message)             guard on the condition
//   CONST_P(condition, message, a)          guard on operand a
//   CONST_P(condition, message, a, b, ...)  guard on every listed operand (ANDed)
//
// GCC 13 and earlier do not always fold __builtin_constant_p of a value derived from an overflow
// builtin, or of a comparison in a deep constexpr call chain, so the operator checks name the raw
// operands. They name the stored condition too (compile_assert_operands.hpp): a condition that the
// compiler does not fold then reports nothing instead of a false violation.

// __builtin_constant_p of every listed operand, ANDed together. The levels chain through
// distinct names so each re-expands cleanly; up to eight operands are supported.
#define BOOST_SAFE_NUMBERS_CA_G1(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G2(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G2(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G3(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G3(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G4(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G4(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G5(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G5(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G6(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G6(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G7(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G7(a, ...) __builtin_constant_p(a) __VA_OPT__(&& BOOST_SAFE_NUMBERS_CA_G8(__VA_ARGS__))
#define BOOST_SAFE_NUMBERS_CA_G8(a) __builtin_constant_p(a)
#define BOOST_SAFE_NUMBERS_CA_GUARD(...) BOOST_SAFE_NUMBERS_CA_G1(__VA_ARGS__)

// Pick the guard expression: the condition when no operands were given, else the ANDed operands.
#define BOOST_SAFE_NUMBERS_CA_CONST_P_GUARD_(condition, ...)  __builtin_constant_p(condition)
#define BOOST_SAFE_NUMBERS_CA_CONST_P_GUARD_1(condition, ...) BOOST_SAFE_NUMBERS_CA_GUARD(__VA_ARGS__)
#define BOOST_SAFE_NUMBERS_CA_CONST_P_GUARD(condition, ...) \
    BOOST_SAFE_NUMBERS_CA_CAT(BOOST_SAFE_NUMBERS_CA_CONST_P_GUARD_, __VA_OPT__(1))(condition, __VA_ARGS__)

#define BOOST_SAFE_NUMBERS_CA_CONST_P_IMPL(condition, message, guard, fn) \
    do { \
        if (guard) { \
            if (!(condition)) { \
                void fn() __attribute__ ((error(message), __nothrow__)); \
                fn(); \
            } \
        } \
    } while (0)
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, ...) \
    BOOST_SAFE_NUMBERS_CA_CONST_P_IMPL( \
        condition, message, \
        BOOST_SAFE_NUMBERS_CA_CONST_P_GUARD(condition, __VA_ARGS__), \
        BOOST_SAFE_NUMBERS_CA_CAT(_compile_assert_fail_, __COUNTER__))

#else
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT(...)
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(condition, message, ...)
#endif


// PTR and SCALAR: the comma after each stop call keeps the type of the expression that of its operand
#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT
namespace boost::safe_numbers::detail {
void * stop_compile2() __attribute__ ((error("'compile_assert pointer error detected'"), __nothrow__));
} // namespace boost::safe_numbers::detail
/**
 * @def compile_assert_never_null
 * @brief Macro to ensure a pointer is never NULL.
 * @param ptr The pointer to be checked for NULL.
 * @return The pointer ptr if not NULL.
 */
// Both forms evaluate ptr once: the second (ptr) of the GNU "a ?: b" never runs in a program that
// builds. GCC 11 and 12 destroy a class temporary twice there, so they call a lambda instead.
#if defined(__clang__) || __GNUC__ >= 13
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(ptr) \
    (__extension__ ((ptr) ?: (boost::safe_numbers::detail::stop_compile2(), (ptr))))
#else
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(ptr) \
    ([]<typename CaType>(CaType&& ca_ptr) __attribute__((always_inline)) -> CaType \
    { \
        _Pragma("GCC diagnostic push") \
        _Pragma("GCC diagnostic ignored \"-Waddress\"") \
        _Pragma("GCC diagnostic ignored \"-Wnonnull-compare\"") \
        if (!ca_ptr) \
        { \
            boost::safe_numbers::detail::stop_compile2(); \
        } \
        _Pragma("GCC diagnostic pop") \
        return static_cast<CaType&&>(ca_ptr); \
    }(ptr))
#endif

#else
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(ptr) (ptr)
#endif


#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT
/**
 * @def compile_assert_ptr
 * @brief Macro to check a condition and show the pointer, or stop the
 * compiler by calling the error function in optimized builds.
 * @param condition
 * @param ptr The pointer.
 * @return The pointer.
 */
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(condition, ptr) ((condition) ? (ptr) : (boost::safe_numbers::detail::stop_compile2(), (ptr)))

#else
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(condition, ptr) (ptr)
#endif


#ifdef BOOST_SAFE_NUMBERS_GCC_COMPILE_ASSERT
namespace boost::safe_numbers::detail {
int stop_compile3() __attribute__ ((error("'compile_assert_scalar error detected'"), __nothrow__));
} // namespace boost::safe_numbers::detail
/**
 * @def compile_assert_scalar
 * @brief Macro to check a condition and substitute with the scalar in an optimized build.
 * @param condition
 * @param scalar The value.
 * @return The scalar value.
 */
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_SCALAR(condition, scalar) ((condition) ? (scalar) : (boost::safe_numbers::detail::stop_compile3(), (scalar)))

#else
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_SCALAR(condition, scalar) (scalar)
#endif

// make lack of COMPILE_FILE a hard error
//#if defined(_MSC_VER)
//#ifndef COMPILE_FILE
//#error MSVC compile_assert requires COMPILE_FILE to be passed from makefile
//#endif // COMPILE_FILE
//#endif // _MSC_VER

#if defined(_MSC_VER)
#ifndef BOOST_SAFE_NUMBERS_COMPILE_FILE
#define BOOST_SAFE_NUMBERS_COMPILE_FILE filename_not_set
#endif // COMPILE_FILE
#endif // _MSC_VER


#if defined(_MSC_VER)
#if defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !defined(BOOST_SAFE_NUMBERS_CA_INACTIVE)
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE
#define BOOST_SAFE_NUMBERS_MSVC_COMPILE_ASSERT
/* Requires makefile to pass the filename as a macro: cl /DCOMPILE_FILE=__FILE_msvc18_cpp_
 * The preprocessor merges the three macros as a missing function call.
 * the failure shows as eg _compile_assert__FILE_msvc18_cpp_23(void)
 */
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE
#define BOOST_SAFE_NUMBERS_MERGE2(a,b) a##b
#define BOOST_SAFE_NUMBERS_MERGE1(a,b) BOOST_SAFE_NUMBERS_MERGE2(a,b)
#define BOOST_SAFE_NUMBERS_MERGE3(a,b,c) BOOST_SAFE_NUMBERS_MERGE1(a, BOOST_SAFE_NUMBERS_MERGE1(b,c))

// The non-active fallback above already defined this as empty
#undef BOOST_SAFE_NUMBERS_COMPILE_ASSERT
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT(...) \
do { \
    if (!(BOOST_SAFE_NUMBERS_CA_FIRST(__VA_ARGS__))) { \
      extern void BOOST_SAFE_NUMBERS_MERGE3(_compile_assert, BOOST_SAFE_NUMBERS_COMPILE_FILE, __LINE__)(); \
      BOOST_SAFE_NUMBERS_MERGE3(_compile_assert, BOOST_SAFE_NUMBERS_COMPILE_FILE, __LINE__)(); \
    } \
} while (0)
#endif // defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !defined(BOOST_SAFE_NUMBERS_CA_INACTIVE)
#endif // defined(_MSC_VER)

// PTR / NEVER_NULL / SCALAR are already defined for every non-GCC-active configuration
// (including MSVC) by the #else branches above, so they are not redefined here. Redefining
// them for MSVC caused a C4005 macro-redefinition error under /WX (the PTR fallback differed).

// Generic compiler support, via a missing symbol
#if defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !defined(BOOST_SAFE_NUMBERS_CA_INACTIVE)
#if !defined(BOOST_SAFE_NUMBERS_COMPILE_ASSERT)
#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE

#define BOOST_SAFE_NUMBERS_COMPILE_ASSERT(...) \
    do { \
        void _compile_assert_fail(); \
        if (!(BOOST_SAFE_NUMBERS_CA_FIRST(__VA_ARGS__))) { \
            _compile_assert_fail(); \
        } \
    } while (0)
#endif // !defined(compile_assert)
#endif // defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && !defined(BOOST_SAFE_NUMBERS_CA_INACTIVE)


#ifndef BOOST_SAFE_NUMBERS_COMPILE_ASSERT
#error "BOOST_SAFE_NUMBERS_COMPILE_ASSERT not defined"
#endif

#ifndef BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P
#error "BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P not defined"
#endif

#endif // BOOST_SAFE_NUMBERS_DETAIL_COMPILE_ASSERT_HPP
