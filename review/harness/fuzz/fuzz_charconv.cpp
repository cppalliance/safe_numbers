// Fuzz target: integer to_chars / from_chars for all ten integer types and bases 2..36
// (C.CHARCONV.TO.1, C.CHARCONV.FROM.1, C.CHARCONV.FROM.2, C.CHARCONV.FROM.3).
// The reference is a cpp_int formatter and a parser of the std::from_chars pattern; for widths up
// to 64 bits the parser is itself cross-checked against std::from_chars (tag "harness").
// Known lead D-07 (value overwritten on failure) trips C.CHARCONV.FROM.3: skip it with
// SN_FUZZ_SKIP=C.CHARCONV.FROM.3 to fuzz the rest.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include "fuzz/fuzz_common.hpp"
#include "oracle/adapt.hpp"
#include <charconv>
#include <system_error>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

namespace
{

std::string ref_to_chars(big v, const int base)
{
    if (v == 0)
    {
        return "0";
    }
    const auto neg {v < 0};
    if (neg)
    {
        v = -v;
    }
    std::string s {};
    while (v > 0)
    {
        const auto d {static_cast<int>(v % base)};
        s.insert(s.begin(), "0123456789abcdefghijklmnopqrstuvwxyz"[d]);
        v /= base;
    }
    return neg ? "-" + s : s;
}

int digit_of(const char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'z')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'Z')
    {
        return c - 'A' + 10;
    }
    return 99;
}

struct ref_parse
{
    std::errc ec;
    std::size_t consumed;
    big value;
};

// The std::from_chars integer pattern: optional '-' (signed types only), then one or more digits
// of the base; no whitespace, no '+', no prefix.
ref_parse ref_from_chars(const std::string& s, const so::int_type t, const int base)
{
    std::size_t i {0};
    auto neg {false};
    if (t.is_signed && i < s.size() && s[i] == '-')
    {
        neg = true;
        ++i;
    }
    const auto start {i};
    big v {0};
    while (i < s.size() && digit_of(s[i]) < base)
    {
        v = v * base + digit_of(s[i]);
        ++i;
    }
    if (i == start)
    {
        return {std::errc::invalid_argument, 0, 0};
    }
    if (neg)
    {
        v = -v;
    }
    const big lo {t.is_signed ? big {-(big {1} << (t.bits - 1))} : big {0}};
    const big hi {(big {1} << (t.is_signed ? t.bits - 1 : t.bits)) - 1};
    if (v < lo || v > hi)
    {
        return {std::errc::result_out_of_range, i, 0};
    }
    return {std::errc {}, i, v};
}

const char* errc_name(const std::errc e)
{
    return e == std::errc {}                     ? "ok"
           : e == std::errc::invalid_argument    ? "invalid_argument"
           : e == std::errc::result_out_of_range ? "result_out_of_range"
           : e == std::errc::value_too_large     ? "value_too_large"
                                                 : "other";
}

std::string text_from(sn::fuzz::reader& r, const so::int_type t, const int base)
{
    const auto mode {r.u8() % 4};
    if (mode < 2)
    {
        // An edge value written in the base, optionally mutated.
        auto s {ref_to_chars(sn::fuzz::pick_int(r, t.bits, t.is_signed), base)};
        switch (r.u8() % 6)
        {
            case 0:
                s += "0123456789abcdefghijklmnopqrstuvwxyz"[r.u8() % 36];
                break;
            case 1:
                s.insert(s.begin(), '-');
                break;
            case 2:
                s.insert(s.begin(), "+ 0x"[r.u8() % 4]);
                break;
            case 3:
                if (!s.empty())
                {
                    s.pop_back();
                }
                break;
            default:
                break;
        }
        return s;
    }
    std::string s {};
    const auto n {r.u8() % 48};
    for (unsigned i {0}; i < n; ++i)
    {
        s += "0123456789abcdefABCDEFzZ-+ .x\t0011"[r.u8() % 34];
    }
    return s;
}

template <class T>
void run(sn::fuzz::reader& r, const char* tn)
{
    using B = typename T::basis_type;
    constexpr auto t {so::int_type_of<T>()};
    const int base {2 + r.u8() % 35};
    const auto where = [&](const char* what, const std::string& text)
    { return std::string {tn} + " " + what + " base " + std::to_string(base) + " \"" + text + "\": "; };
    if ((r.u8() & 1) == 0)
    {
        // to_chars into an exact buffer, then one byte short; canaries after the end.
        const big v {sn::fuzz::pick_int(r, t.bits, t.is_signed)};
        const auto want {ref_to_chars(v, base)};
        const auto x {so::from_z<T>(v)};
        char buf[160];
        std::memset(buf, '#', sizeof(buf));
        const auto res {boost::charconv::to_chars(buf, buf + want.size(), x, base)};
        const std::string wrote {buf, static_cast<std::size_t>(res.ptr - buf)};
        if (res.ec != std::errc {} || wrote != want || buf[want.size()] != '#')
        {
            sn::fuzz::expect_ok("C.CHARCONV.TO.1",
                                where("to_chars", want) + "wrote \"" + wrote + "\" ec " + errc_name(res.ec));
        }
        std::memset(buf, '#', sizeof(buf));
        const auto res2 {boost::charconv::to_chars(buf, buf + want.size() - 1, x, base)};
        if (res2.ec != std::errc::value_too_large || res2.ptr != buf + want.size() - 1 || buf[want.size() - 1] != '#')
        {
            sn::fuzz::expect_ok("C.CHARCONV.TO.1", where("to_chars short buffer", want) + "ec " + errc_name(res2.ec) +
                                                       ", ptr offset " + std::to_string(res2.ptr - buf));
        }
        return;
    }
    const auto text {text_from(r, t, base)};
    const auto ref {ref_from_chars(text, t, base)};
    if constexpr (std::is_integral_v<B>)
    {
        B s {};
        const auto sr {std::from_chars(text.data(), text.data() + text.size(), s, base)};
        if (sr.ec != ref.ec ||
            static_cast<std::size_t>(sr.ptr - text.data()) !=
                (ref.ec == std::errc::invalid_argument ? 0 : ref.consumed) ||
            (sr.ec == std::errc {} && big {s} != ref.value))
        {
            sn::fuzz::violation("harness", where("reference parser disagrees with std::from_chars", text));
        }
    }
    const big sentinel {t.is_signed ? big {-7} : big {7}};
    auto value {so::from_z<T>(sentinel)};
    const auto res {boost::charconv::from_chars(text.data(), text.data() + text.size(), value, base)};
    const auto consumed {static_cast<std::size_t>(res.ptr - text.data())};
    const auto want_ptr {ref.ec == std::errc::invalid_argument ? std::size_t {0} : ref.consumed};
    if (res.ec != ref.ec || consumed != want_ptr || (ref.ec == std::errc {} && so::to_z(value) != ref.value))
    {
        sn::fuzz::expect_ok(ref.ec == std::errc {} ? "C.CHARCONV.FROM.1" : "C.CHARCONV.FROM.2",
                            where("from_chars", text) + "ec " + errc_name(res.ec) + " ptr " + std::to_string(consumed) +
                                " value " + so::to_z(value).str() + "; expected ec " + errc_name(ref.ec) + " ptr " +
                                std::to_string(want_ptr) + (ref.ec == std::errc {} ? " value " + ref.value.str() : ""));
    }
    if (ref.ec != std::errc {} && so::to_z(value) != sentinel)
    {
        sn::fuzz::expect_ok("C.CHARCONV.FROM.3", where("from_chars", text) + "failed parse (" + errc_name(ref.ec) +
                                                     ") changed value from " + sentinel.str() + " to " +
                                                     so::to_z(value).str());
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, const std::size_t size)
{
    sn::fuzz::reader r {data, size};
    switch (r.u8() % 10)
    {
        case 0:
            run<u8>(r, "u8");
            break;
        case 1:
            run<u16>(r, "u16");
            break;
        case 2:
            run<u32>(r, "u32");
            break;
        case 3:
            run<u64>(r, "u64");
            break;
        case 4:
            run<u128>(r, "u128");
            break;
        case 5:
            run<i8>(r, "i8");
            break;
        case 6:
            run<i16>(r, "i16");
            break;
        case 7:
            run<i32>(r, "i32");
            break;
        case 8:
            run<i64>(r, "i64");
            break;
        default:
            run<i128>(r, "i128");
            break;
    }
    return 0;
}
