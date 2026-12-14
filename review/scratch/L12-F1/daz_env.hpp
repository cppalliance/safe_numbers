// Sets and clears "denormal inputs are zero" (DAZ) without touching flush-to-zero of results.
// aarch64: FPCR.FIZ (bit 0, FEAT_AFP). x86 SSE: MXCSR.DAZ (bit 6).
#ifndef L12_DAZ_ENV_HPP
#define L12_DAZ_ENV_HPP

#include <cstdint>

namespace daz
{

#if defined(__aarch64__)

inline std::uint64_t get_ctl()
{
    std::uint64_t v {};
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}

inline void set_ctl(const std::uint64_t v)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(v));
}

constexpr std::uint64_t daz_bit {std::uint64_t {1} << 0};  // FIZ
constexpr std::uint64_t ftz_bit {std::uint64_t {1} << 24}; // FZ
constexpr const char* name {"aarch64 FPCR.FIZ"};
constexpr bool available {true};

#elif defined(__x86_64__) || defined(__SSE2__)

inline std::uint64_t get_ctl()
{
    std::uint32_t v {};
    __asm__ volatile("stmxcsr %0" : "=m"(v));
    return v;
}

inline void set_ctl(const std::uint64_t v)
{
    const std::uint32_t w {static_cast<std::uint32_t>(v)};
    __asm__ volatile("ldmxcsr %0" : : "m"(w));
}

constexpr std::uint64_t daz_bit {std::uint64_t {1} << 6};  // DAZ
constexpr std::uint64_t ftz_bit {std::uint64_t {1} << 15}; // FTZ
constexpr const char* name {"x86 MXCSR.DAZ"};
constexpr bool available {true};

#else

inline std::uint64_t get_ctl() { return 0; }
inline void set_ctl(std::uint64_t) {}
constexpr std::uint64_t daz_bit {0};
constexpr std::uint64_t ftz_bit {0};
constexpr const char* name {"none"};
constexpr bool available {false};

#endif

} // namespace daz

#endif
