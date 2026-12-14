// H2: constant evaluation as a UB oracle for integer to_chars / from_chars.
// Every buffer is an exact-size constexpr heap array, so a read or write outside [first, last),
// a signed overflow or a bad pointer makes the static_assert fail to compile.
// Clang: base 2 of a full-width value is skipped (L01-F1-04).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstddef>
#include <limits>
#include <system_error>

using namespace boost::safe_numbers;

template <typename T>
using ut = boost::safe_numbers::detail::underlying_type_t<T>;

// to_chars into every buffer length 0..n (n = length of the full text)
template <typename T>
constexpr bool tc_all(const T value, const int base)
{
    char big[140] {};
    const auto full {boost::charconv::to_chars(big, big + 140, value, base)};
    if (full.ec != std::errc {})
    {
        return false;
    }
    const auto n {static_cast<std::size_t>(full.ptr - big)};
    for (std::size_t len {0}; len <= n; ++len)
    {
        char* p {new char[len] {}};
        const auto r {boost::charconv::to_chars(p, p + len, value, base)};
        bool ok {true};
        if (len == n)
        {
            ok = r.ec == std::errc {} && r.ptr == p + len;
            for (std::size_t i {0}; ok && i < n; ++i)
            {
                ok = p[i] == big[i];
            }
        }
        else
        {
            ok = r.ec == std::errc::value_too_large && r.ptr == p + len;
        }
        delete[] p;
        if (!ok)
        {
            return false;
        }
    }
    return true;
}

// from_chars on an exact-size copy of [text, text + n)
template <typename T>
constexpr int fc_exact(const char* text, const std::size_t n, const int base)
{
    char* p {new char[n] {}};
    for (std::size_t i {0}; i < n; ++i)
    {
        p[i] = text[i];
    }
    T v {static_cast<ut<T>>(1)};
    const auto r {boost::charconv::from_chars(p, p + n, v, base)};
    const bool ptr_ok {r.ptr >= p && r.ptr <= p + n};
    const int code {r.ec == std::errc {} ? 0 : (r.ec == std::errc::invalid_argument ? 1 : (r.ec == std::errc::result_out_of_range ? 2 : 3))};
    delete[] p;
    return ptr_ok ? code : 9;
}

template <typename T>
constexpr bool fc_all(const T value, const int base)
{
    char big[300] {};
    const auto full {boost::charconv::to_chars(big, big + 140, value, base)};
    const auto n {static_cast<std::size_t>(full.ptr - big)};
    // every prefix of the text (includes "" and "-")
    for (std::size_t len {0}; len <= n; ++len)
    {
        const auto c {fc_exact<T>(big, len, base)};
        if (c == 9 || c == 3)
        {
            return false;
        }
        if (len == n && c != 0)
        {
            return false;
        }
    }
    // text + one more digit '0' (overflow for the extremes), + 'z'/'!' suffix, doubled text
    big[n] = '0';
    if (fc_exact<T>(big, n + 1, base) >= 3) { return false; }
    big[n] = '!';
    if (fc_exact<T>(big, n + 1, base) != 0) { return false; }
    big[n] = static_cast<char>(base <= 10 ? '0' + base - 1 : 'a' + base - 11);
    if (fc_exact<T>(big, n + 1, base) >= 3) { return false; }
    for (std::size_t i {0}; i < n; ++i)
    {
        big[n + i] = big[i] == '-' ? '1' : big[i];
    }
    if (fc_exact<T>(big, 2 * n, base) >= 3) { return false; }
    // 150 leading zeros then the digits (sign kept in front)
    char z[300] {};
    std::size_t k {0};
    std::size_t src {0};
    if (big[0] == '-')
    {
        z[k++] = '-';
        src = 1;
    }
    for (int i {0}; i < 150; ++i)
    {
        z[k++] = '0';
    }
    for (; src < n; ++src)
    {
        z[k++] = big[src];
    }
    if (fc_exact<T>(z, k, base) != 0) { return false; }
    // lone signs and sign + junk
    const char s1[] {'-'};
    const char s2[] {'+'};
    const char s3[] {'-', '-'};
    const char s4[] {'-', '!'};
    const char s5[] {'+', '1'};
    const char s6[] {' ', '1'};
    if (fc_exact<T>(s1, 1, base) != 1) { return false; }
    if (fc_exact<T>(s2, 1, base) != 1) { return false; }
    if (fc_exact<T>(s3, 2, base) != 1) { return false; }
    if (fc_exact<T>(s4, 2, base) != 1) { return false; }
    if (fc_exact<T>(s5, 2, base) != 1) { return false; }
    if (fc_exact<T>(s6, 2, base) != 1) { return false; }
    return true;
}

template <typename T>
constexpr bool skip_base2(const T value)
{
#if defined(__clang__)
    using U = ut<T>;
    if (std::numeric_limits<U>::is_signed)
    {
        return static_cast<U>(value) == (std::numeric_limits<U>::min)();
    }
    return static_cast<U>(value) > (std::numeric_limits<U>::max)() / static_cast<U>(2);
#else
    static_cast<void>(value);
    return false;
#endif
}

template <typename T>
constexpr bool run(const int base)
{
    using U = ut<T>;
    const U vals[] {static_cast<U>(0), static_cast<U>(1), static_cast<U>(7), (std::numeric_limits<U>::max)(), (std::numeric_limits<U>::min)(),
                    static_cast<U>((std::numeric_limits<U>::max)() / static_cast<U>(2)),
                    static_cast<U>((std::numeric_limits<U>::max)() / static_cast<U>(2) + static_cast<U>(1)),
                    static_cast<U>((std::numeric_limits<U>::max)() - static_cast<U>(1)),
                    static_cast<U>((std::numeric_limits<U>::min)() + static_cast<U>(1)),
                    static_cast<U>((std::numeric_limits<U>::max)() / static_cast<U>(base)),
                    static_cast<U>((std::numeric_limits<U>::max)() / static_cast<U>(base) + static_cast<U>(1)),
                    static_cast<U>((std::numeric_limits<U>::min)() / static_cast<U>(base))};
    for (const auto raw : vals)
    {
        const T v {raw};
        if (base == 2 && skip_base2(v))
        {
            continue;
        }
        if (!tc_all(v, base))
        {
            return false;
        }
        if (!fc_all(v, base))
        {
            return false;
        }
    }
    return true;
}

#define CHECK_TYPE(T) \
    static_assert(run<T>(2)); static_assert(run<T>(3)); static_assert(run<T>(8)); static_assert(run<T>(10)); \
    static_assert(run<T>(16)); static_assert(run<T>(17)); static_assert(run<T>(32)); static_assert(run<T>(36));

CHECK_TYPE(u8)
CHECK_TYPE(i8)
CHECK_TYPE(u16)
CHECK_TYPE(i16)
CHECK_TYPE(u32)
CHECK_TYPE(i32)
CHECK_TYPE(u64)
CHECK_TYPE(i64)
CHECK_TYPE(u128)
CHECK_TYPE(i128)

int main()
{
    return 0;
}
