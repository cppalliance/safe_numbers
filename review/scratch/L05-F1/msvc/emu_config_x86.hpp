// Scratch only. Stands in for boost/safe_numbers/detail/config.hpp with the macro values the
// header computes under MSVC x64: no __has_builtin, so BOOST_SAFE_NUMBERS_HAS_BUILTIN(x) is 0,
// and BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN is defined. The library sources are unchanged.
#ifndef BOOST_SAFENUMBERS_CONFIG_HPP
#define BOOST_SAFENUMBERS_CONFIG_HPP

#define BOOST_SAFE_NUMBERS_EXPORT
#define BOOST_SAFE_NUMBERS_HAS_BUILTIN(x) 0
#define BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN
#define BOOST_SAFE_NUMBERS_UNREACHABLE __builtin_unreachable()
#define BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT 1

namespace boost::safe_numbers::detail {
template <typename...>
inline constexpr auto dependent_false {false};
}

#define BOOST_SAFE_NUMBERS_HOST_DEVICE
#define BOOST_SAFE_NUMBERS_ASSUME(cond) static_cast<void>(sizeof((cond)))
#define BOOST_SAFE_NUMBERS_NOINLINE __attribute__((__noinline__))
#define BOOST_SAFE_NUMBERS_COLD __attribute__((__cold__))

// Stand-ins for the <intrin.h> functions the Windows branches call (documented semantics:
// out = a + b + c_in, return the carry; out = a - b - b_in, return the borrow).
#include <cstdint>
inline unsigned char _addcarry_u8(unsigned char c, std::uint8_t a, std::uint8_t b, std::uint8_t* out)
{
    const unsigned s {static_cast<unsigned>(a) + b + c};
    *out = static_cast<std::uint8_t>(s);
    return static_cast<unsigned char>(s >> 8);
}
inline unsigned char _addcarry_u16(unsigned char c, std::uint16_t a, std::uint16_t b, std::uint16_t* out)
{
    const unsigned s {static_cast<unsigned>(a) + b + c};
    *out = static_cast<std::uint16_t>(s);
    return static_cast<unsigned char>(s >> 16);
}
inline unsigned char _addcarry_u32(unsigned char c, std::uint32_t a, std::uint32_t b, std::uint32_t* out)
{
    const std::uint64_t s {static_cast<std::uint64_t>(a) + b + c};
    *out = static_cast<std::uint32_t>(s);
    return static_cast<unsigned char>(s >> 32);
}
inline unsigned char _addcarry_u64(unsigned char c, std::uint64_t a, std::uint64_t b, std::uint64_t* out)
{
    const unsigned __int128 s {static_cast<unsigned __int128>(a) + b + c};
    *out = static_cast<std::uint64_t>(s);
    return static_cast<unsigned char>(s >> 64);
}
inline unsigned char _subborrow_u8(unsigned char c, std::uint8_t a, std::uint8_t b, std::uint8_t* out)
{
    const int s {static_cast<int>(a) - b - c};
    *out = static_cast<std::uint8_t>(s);
    return s < 0 ? 1 : 0;
}
inline unsigned char _subborrow_u16(unsigned char c, std::uint16_t a, std::uint16_t b, std::uint16_t* out)
{
    const int s {static_cast<int>(a) - b - c};
    *out = static_cast<std::uint16_t>(s);
    return s < 0 ? 1 : 0;
}
inline unsigned char _subborrow_u32(unsigned char c, std::uint32_t a, std::uint32_t b, std::uint32_t* out)
{
    const std::int64_t s {static_cast<std::int64_t>(a) - b - c};
    *out = static_cast<std::uint32_t>(s);
    return s < 0 ? 1 : 0;
}
inline unsigned char _subborrow_u64(unsigned char c, std::uint64_t a, std::uint64_t b, std::uint64_t* out)
{
    const __int128 s {static_cast<__int128>(a) - b - c};
    *out = static_cast<std::uint64_t>(s);
    return s < 0 ? 1 : 0;
}
inline std::uint64_t _umul128(std::uint64_t a, std::uint64_t b, std::uint64_t* hi)
{
    const unsigned __int128 p {static_cast<unsigned __int128>(a) * b};
    *hi = static_cast<std::uint64_t>(p >> 64);
    return static_cast<std::uint64_t>(p);
}

#endif
