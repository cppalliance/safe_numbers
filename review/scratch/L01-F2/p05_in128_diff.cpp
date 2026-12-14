// Probe: u128/i128 extraction against u64/i64 extraction on the same text (values fit 64 bits).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace boost::safe_numbers;

struct res
{
    int kind;            // 0 ok, 1 fail, 3 exception
    std::string value;
    std::string rest;
    bool eof;
};

template <typename T>
res run(const std::string& text, int base, std::string (*show)(const T&))
{
    std::istringstream is {text};
    if (base == 16) { is >> std::hex; }
    else if (base == 8) { is >> std::oct; }
    else if (base == 0) { is.unsetf(std::ios_base::basefield); }
    T v {};
    res r {};
    try
    {
        is >> v;
    }
    catch (...)
    {
        r.kind = 3;
        return r;
    }
    r.kind = is.fail() ? 1 : 0;
    r.eof = is.eof();
    r.value = show(v);
    if (!is.fail())
    {
        is.clear();
        std::string rest;
        std::getline(is, rest, '\0');
        r.rest = rest;
    }
    return r;
}

std::string show_u64(const std::uint64_t& v) { return std::to_string(v); }
std::string show_i64(const std::int64_t& v) { return std::to_string(v); }
std::string show_u128(const u128& v)
{
    const auto raw {static_cast<boost::int128::uint128>(v)};
    if (raw.high != 0) { return "big"; }
    return std::to_string(static_cast<std::uint64_t>(raw.low));
}
std::string show_i128(const i128& v)
{
    const auto raw {static_cast<boost::int128::int128>(v)};
    if (raw > boost::int128::int128 {INT64_MAX} || raw < boost::int128::int128 {INT64_MIN}) { return "big"; }
    return std::to_string(static_cast<std::int64_t>(raw));
}

std::map<std::string, std::pair<long, std::string>> hits;

void note(const std::string& key, const std::string& ex)
{
    auto& h {hits[key]};
    if (h.first == 0) { h.second = ex; }
    ++h.first;
}

std::string esc(const std::string& s)
{
    std::string o;
    for (char c : s)
    {
        if (c == '\n') { o += "\\n"; }
        else if (c == '\t') { o += "\\t"; }
        else { o += c; }
    }
    return o;
}

int main()
{
    const std::vector<std::string> ws {"", " ", "\t\n "};
    const std::vector<std::string> sign {"", "+", "-"};
    const std::vector<std::string> prefix {"", "0x", "0X", "0", "00"};
    const std::vector<std::string> digits {"0", "5", "7", "8", "9", "17", "1a", "1A", "ff", "FF", "g", "123", "777", "18446744073709551615",
                                           "9223372036854775807", "9223372036854775808", "ffffffffffffffff", "7fffffffffffffff", "8000000000000000",
                                           "1777777777777777777777", "777777777777777777777", "1000000000000000000000", ""};
    const std::vector<std::string> suffix {"", " ", " 9", "abc", ",5", ".5", "x", "\n", "-3", "+3", "e5", "L", "u", "'000", "_1"};
    long total {0};
    for (int base : {10, 16, 8, 0})
    for (const auto& w : ws)
    for (const auto& s : sign)
    for (const auto& p : prefix)
    for (const auto& d : digits)
    for (const auto& x : suffix)
    {
        const std::string text {w + s + p + d + x};
        const char* bname {base == 10 ? "dec" : base == 16 ? "hex" : base == 8 ? "oct" : "basefield=0"};
        ++total;
        {
            const auto a {run<u128>(text, base, show_u128)};
            const auto c {run<std::uint64_t>(text, base, show_u64)};
            // unsigned with leading '-' throws by contract (first position) - skip all '-' signed texts for the unsigned pair
            if (s != "-")
            {
                if (a.kind != c.kind)
                {
                    note(std::string {"u128 vs u64 "} + bname + ": u128 " + (a.kind == 0 ? "ok" : a.kind == 1 ? "FAIL" : "THROW") + ", u64 " + (c.kind == 0 ? "ok" : "fail")
                         + " [sign '" + s + "' prefix '" + p + "']",
                         "\"" + esc(text) + "\" u128=" + a.value + " u64=" + c.value);
                }
                else if (a.kind == 0 && (a.value != c.value))
                {
                    note(std::string {"u128 vs u64 "} + bname + ": both ok, other value [sign '" + s + "' prefix '" + p + "']",
                         "\"" + esc(text) + "\" u128=" + a.value + " u64=" + c.value);
                }
                else if (a.kind == 0 && (a.rest != c.rest))
                {
                    note(std::string {"u128 vs u64 "} + bname + ": both ok, same value, other remaining text [sign '" + s + "' prefix '" + p + "']",
                         "\"" + esc(text) + "\" rest128=\"" + esc(a.rest) + "\" rest64=\"" + esc(c.rest) + "\"");
                }
            }
        }
        {
            const auto a {run<i128>(text, base, show_i128)};
            const auto c {run<std::int64_t>(text, base, show_i64)};
            if (a.kind != c.kind)
            {
                // i128 can hold what i64 cannot: skip when i64 failed and i128 holds "big" or a value i64 rejected for range
                if (c.kind == 1 && a.kind == 0) { continue; }
                note(std::string {"i128 vs i64 "} + bname + ": i128 " + (a.kind == 0 ? "ok" : a.kind == 1 ? "FAIL" : "THROW") + ", i64 " + (c.kind == 0 ? "ok" : "fail")
                     + " [sign '" + s + "' prefix '" + p + "']",
                     "\"" + esc(text) + "\" i128=" + a.value + " i64=" + c.value);
            }
            else if (a.kind == 0 && (a.value != c.value))
            {
                note(std::string {"i128 vs i64 "} + bname + ": both ok, other value [sign '" + s + "' prefix '" + p + "']",
                     "\"" + esc(text) + "\" i128=" + a.value + " i64=" + c.value);
            }
            else if (a.kind == 0 && (a.rest != c.rest))
            {
                note(std::string {"i128 vs i64 "} + bname + ": both ok, same value, other remaining text [sign '" + s + "' prefix '" + p + "']",
                     "\"" + esc(text) + "\" rest128=\"" + esc(a.rest) + "\" rest64=\"" + esc(c.rest) + "\"");
            }
        }
    }
    std::printf("texts: %ld\n", total);
    for (const auto& [k, h] : hits)
    {
        std::printf("%6ld  %s   e.g. %s\n", h.first, k.c_str(), h.second.c_str());
    }
    return 0;
}
