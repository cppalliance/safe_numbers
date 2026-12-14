// H7: empty ranges given as (nullptr, nullptr), as a default-constructed string_view or an empty vector gives.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <string_view>
#include <system_error>
#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;
using boost::charconv::chars_format;

template <typename T>
void ints(const char* name)
{
    const char* cn {sn::opaque(static_cast<const char*>(nullptr))};
    char* n {sn::opaque(static_cast<char*>(nullptr))};
    T v {};
    for (const int base : {2, 10, 16, 36})
    {
        const auto r {boost::charconv::from_chars(cn, cn, v, base)};
        const auto t {boost::charconv::to_chars(n, n, v, base)};
        if (r.ec != std::errc::invalid_argument || r.ptr != cn || t.ec != std::errc::value_too_large || t.ptr != n)
        {
            std::printf("HIT %s base %d: from ec %d, to ec %d\n", name, base, static_cast<int>(r.ec), static_cast<int>(t.ec));
        }
    }
}

template <typename T>
void floats(const char* name)
{
    const char* cn {sn::opaque(static_cast<const char*>(nullptr))};
    char* n {sn::opaque(static_cast<char*>(nullptr))};
    T v {};
    for (const auto fmt : {chars_format::general, chars_format::scientific, chars_format::fixed, chars_format::hex})
    {
        const auto r {boost::charconv::from_chars(cn, cn, v, fmt)};
        if (r.ec != std::errc::invalid_argument || r.ptr != cn)
        {
            std::printf("HIT %s from ec %d\n", name, static_cast<int>(r.ec));
        }
        using U = boost::safe_numbers::detail::underlying_type_t<T>;
        for (const T x : {T {static_cast<U>(1.5)}, T {static_cast<U>(0.0)}, T {static_cast<U>(1e30)}})
        {
            const auto t {boost::charconv::to_chars(n, n, x, fmt)};
            const auto t2 {boost::charconv::to_chars(n, n, x, fmt, 3)};
            if (t.ec != std::errc::value_too_large || t.ptr != n || t2.ec != std::errc::value_too_large || t2.ptr != n)
            {
                std::printf("HIT %s fmt %d: to ec %d ptr-null %d, prec ec %d ptr-null %d\n", name, static_cast<int>(fmt), static_cast<int>(t.ec),
                            static_cast<int>(t.ptr == n), static_cast<int>(t2.ec), static_cast<int>(t2.ptr == n));
            }
        }
    }
}

int main()
{
    ints<u8>("u8"); ints<i8>("i8"); ints<u16>("u16"); ints<i16>("i16"); ints<u32>("u32"); ints<i32>("i32");
    ints<u64>("u64"); ints<i64>("i64"); ints<u128>("u128"); ints<i128>("i128");
    floats<f32>("f32"); floats<f64>("f64");
    std::printf("done\n");
    return 0;
}
