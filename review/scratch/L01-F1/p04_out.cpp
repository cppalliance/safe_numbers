// Probe: operator<< of every integer type vs a wide enough builtin, across manipulators
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <string>
#include <cstdio>
#include <iomanip>
#include <vector>
#include <locale>

using namespace boost::safe_numbers;

struct fl
{
    std::ios_base::fmtflags base;
    bool showbase, uppercase, showpos;
    std::ios_base::fmtflags adjust;
    int width;
    char fill;
};

template <class CharT, class V>
std::basic_string<CharT> emit(const fl& f, const V& v, bool* width_reset = nullptr)
{
    std::basic_ostringstream<CharT> os;
    os.setf(f.base, std::ios_base::basefield);
    if (f.showbase) os.setf(std::ios_base::showbase);
    if (f.uppercase) os.setf(std::ios_base::uppercase);
    if (f.showpos) os.setf(std::ios_base::showpos);
    os.setf(f.adjust, std::ios_base::adjustfield);
    os.fill(static_cast<CharT>(f.fill));
    os.width(f.width);
    os << v;
    if (width_reset) *width_reset = (os.width() == 0);
    return os.str();
}

long long total {0}, diffs {0};

template <class CharT, class Safe, class Wide, class Raw>
void one(const char* tn, const fl& f, Raw raw)
{
    bool wr {true};
    const auto a {emit<CharT>(f, Safe {raw}, &wr)};
    const auto b {emit<CharT>(f, static_cast<Wide>(raw))};
    ++total;
    if (a != b || !wr)
    {
        ++diffs;
        if (!(f.base == std::ios_base::oct && f.showbase && f.adjust == std::ios_base::internal) && diffs < 2000)
        {
            std::string na(a.begin(), a.end()), nb(b.begin(), b.end());
            std::printf("DIFF %s%s base=%s showbase=%d upper=%d showpos=%d adjust=%s width=%d fill=%c: safe=\"%s\" builtin=\"%s\" width_reset=%d\n",
                        sizeof(CharT) > 1 ? "wide " : "", tn,
                        f.base == std::ios_base::hex ? "hex" : f.base == std::ios_base::oct ? "oct" : f.base == std::ios_base::dec ? "dec" : "none",
                        f.showbase, f.uppercase, f.showpos,
                        f.adjust == std::ios_base::left ? "left" : f.adjust == std::ios_base::internal ? "internal" : f.adjust == std::ios_base::right ? "right" : "none",
                        f.width, f.fill, na.c_str(), nb.c_str(), wr);
        }
    }
}

int main()
{
    std::vector<fl> flags {};
    for (auto base : {std::ios_base::dec, std::ios_base::hex, std::ios_base::oct, std::ios_base::fmtflags {}})
        for (bool sb : {false, true})
            for (bool up : {false, true})
                for (bool sp : {false, true})
                    for (auto adj : {std::ios_base::fmtflags {}, std::ios_base::left, std::ios_base::right, std::ios_base::internal})
                        for (int w : {0, 1, 3, 8, 12, 25})
                            for (char fc : {' ', '0', '*'})
                                flags.push_back({base, sb, up, sp, adj, w, fc});

    for (const auto& f : flags)
    {
        // non-negative values: every type against unsigned long long / long long
        for (unsigned long long x : {0ULL, 1ULL, 7ULL, 8ULL, 10ULL, 42ULL, 127ULL})
        {
            one<char, u8, unsigned long long, std::uint8_t>("u8", f, static_cast<std::uint8_t>(x));
            one<char, i8, long long, std::int8_t>("i8", f, static_cast<std::int8_t>(x));
            one<char, u16, unsigned long long, std::uint16_t>("u16", f, static_cast<std::uint16_t>(x));
            one<char, i16, long long, std::int16_t>("i16", f, static_cast<std::int16_t>(x));
            one<wchar_t, u8, unsigned long long, std::uint8_t>("u8", f, static_cast<std::uint8_t>(x));
            one<wchar_t, i8, long long, std::int8_t>("i8", f, static_cast<std::int8_t>(x));
        }
        for (unsigned long long x : {0ULL, 1ULL, 255ULL, 4095ULL, 65535ULL, 123456789ULL, 0x7fffffffffffffffULL})
        {
            one<char, u64, unsigned long long, std::uint64_t>("u64", f, x);
            one<char, i64, long long, std::int64_t>("i64", f, static_cast<std::int64_t>(x));
            one<char, u128, unsigned long long, boost::int128::uint128>("u128", f, boost::int128::uint128 {x});
            one<char, i128, long long, boost::int128::int128>("i128", f, boost::int128::int128 {static_cast<std::int64_t>(x)});
            one<wchar_t, u128, unsigned long long, boost::int128::uint128>("u128", f, boost::int128::uint128 {x});
            one<wchar_t, i128, long long, boost::int128::int128>("i128", f, boost::int128::int128 {static_cast<std::int64_t>(x)});
        }
        one<char, u128, unsigned long long, boost::int128::uint128>("u128", f, boost::int128::uint128 {0xffffffffffffffffULL});
        // negative values in decimal only (hex and oct of negatives have width-dependent digits)
        if (f.base == std::ios_base::dec || f.base == std::ios_base::fmtflags {})
        {
            for (long long x : {-1LL, -5LL, -128LL})
            {
                one<char, i8, long long, std::int8_t>("i8", f, static_cast<std::int8_t>(x));
                one<char, i16, long long, std::int16_t>("i16", f, static_cast<std::int16_t>(x));
                one<char, i128, long long, boost::int128::int128>("i128", f, boost::int128::int128 {x});
                one<wchar_t, i128, long long, boost::int128::int128>("i128", f, boost::int128::int128 {x});
            }
            one<char, i128, long long, boost::int128::int128>("i128", f, boost::int128::int128 {INT64_MIN});
        }
    }
    std::printf("total=%lld diffs=%lld\n", total, diffs);

    // negative hex/oct for the record
    {
        std::ostringstream os;
        os << std::hex << i8 {-1} << " " << i16 {-1} << " " << i32 {-1} << " " << i64 {-1} << " " << i128 {boost::int128::int128 {-1}} << " | " << std::oct << i8 {-1} << " " << i128 {boost::int128::int128 {-8}};
        std::printf("negative hex: %s\n", os.str().c_str());
    }
    return 0;
}
