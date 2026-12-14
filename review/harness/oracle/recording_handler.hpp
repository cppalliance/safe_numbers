// Recording handlers for basic_*<H> types (C.HANDLER.*, PLAN 6.2 item 6).
//
// sn::recording_handler: stateless, noexcept, returns the fallback unchanged (wrapping
// semantics) and records every call in thread_local state. Recording is skipped during
// constant evaluation, so the handler also works in constant expressions (L04).
// sn::recording_throw_handler: records, then throws sn::handler_exception.
//
//   using w8 = boost::safe_numbers::basic_u8<sn::recording_handler>;
//   sn::reset_record();
//   auto r {w8 {255} + w8 {1}};
//   // sn::record().calls == 1, kind == error_kind::overflow, sn::last_fallback<std::uint8_t>() == 0

#ifndef SN_HARNESS_RECORDING_HANDLER_HPP
#define SN_HARNESS_RECORDING_HANDLER_HPP

#include <boost/safe_numbers/overflow_policy.hpp>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace sn
{

struct handler_call
{
    boost::safe_numbers::error_kind kind {};
    unsigned char fallback[16] {}; // raw bytes of the BasisType value handed to on_error
    std::size_t fallback_size {0};
    const char* msg {nullptr};
};

struct handler_record
{
    int calls {0};
    handler_call last {};
    bool log_enabled {false}; // set to true to keep every call (SIMD lane order)
    std::vector<handler_call> log {};
};

inline thread_local handler_record g_handler_record {};

inline handler_record& record()
{
    return g_handler_record;
}

inline void reset_record(const bool log_enabled = false)
{
    g_handler_record.calls = 0;
    g_handler_record.last = handler_call {};
    g_handler_record.log_enabled = log_enabled;
    g_handler_record.log.clear();
}

// The fallback of the last call, reinterpreted as BasisType.
template <class BasisType>
inline BasisType last_fallback()
{
    static_assert(sizeof(BasisType) <= 16);
    BasisType v {};
    std::memcpy(&v, g_handler_record.last.fallback, sizeof(BasisType));
    return v;
}

namespace detail
{

template <class T>
inline void note_handler_call(const boost::safe_numbers::error_kind k, const T& value, const char* msg)
{
    static_assert(sizeof(T) <= 16 && std::is_trivially_copyable_v<T>);
    auto& r {g_handler_record};
    ++r.calls;
    r.last.kind = k;
    std::memcpy(r.last.fallback, &value, sizeof(T));
    r.last.fallback_size = sizeof(T);
    r.last.msg = msg;
    if (r.log_enabled)
    {
        r.log.push_back(r.last);
    }
}

} // namespace detail

struct recording_handler
{
    template <class T>
    constexpr auto on_error(const boost::safe_numbers::error_kind k, const T value, const char* msg) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            detail::note_handler_call(k, value, msg);
        }
        return value;
    }
};

#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)

struct handler_exception : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

struct recording_throw_handler
{
    template <class T>
    constexpr auto on_error(const boost::safe_numbers::error_kind k, const T value, const char* msg) const -> T
    {
        if (!std::is_constant_evaluated())
        {
            detail::note_handler_call(k, value, msg);
        }
        throw handler_exception {msg};
    }
};

#endif // exceptions

} // namespace sn

#endif // SN_HARNESS_RECORDING_HANDLER_HPP
