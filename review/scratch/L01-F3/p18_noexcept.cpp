// H16: text paths with exceptions disabled (gcc-noexcept). Each case runs in a forked child.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include "oracle/exit_probe.hpp"
#include <cstdio>
#include <format>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

template <typename F>
void show(const char* what, F f)
{
    const auto r {sn::run_in_child(f)};
    std::string out {r.out};
    for (auto& c : out)
    {
        if (c == '\n')
        {
            c = '|';
        }
    }
    std::printf("%-44s -> %s sig %d code %d out [%s]\n", what,
                r.how == sn::child_end::returned ? "returned" : (r.how == sn::child_end::signaled ? "signaled" : (r.how == sn::child_end::exited ? "exited" : "other")),
                r.sig, r.code, out.c_str());
}

template <typename T>
void fmt_case(const char* spec, const T v)
{
    show(spec, [=] {
        const int w {6};
        const auto s {std::vformat(spec, std::make_format_args(v, w))};
        std::printf("text \"%s\"", s.c_str());
    });
}

int main()
{
    std::printf("-- u128\n");
    for (const auto spec : {"{:x}", "{:c}", "{:L}", "{:Lx}", "{:{}}", "{:d}}", "{:5.3}", "{:q}", "{:xx}", "{:4294967301}"})
    {
        fmt_case(spec, u128 {65U});
    }
    std::printf("-- u64 (reference: standard parser)\n");
    for (const auto spec : {"{:x}", "{:c}", "{:L}", "{:Lx}", "{:{}}", "{:5.3}", "{:q}", "{:xx}", "{:4294967301}"})
    {
        fmt_case(spec, u64 {65U});
    }
    std::printf("-- streams and charconv\n");
    show("u32 >> \"-5\"", [] { std::istringstream is {"-5"}; u32 v {7U}; is >> v; std::printf("value %u fail %d", static_cast<std::uint32_t>(v), static_cast<int>(is.fail())); });
    show("u128 >> \"-5\"", [] { std::istringstream is {"-5"}; u128 v {7U}; is >> v; std::printf("fail %d", static_cast<int>(is.fail())); });
    show("from_chars u8 \"300\"", [] { const char t[] {'3', '0', '0'}; u8 v {std::uint8_t {11}}; const auto r {boost::charconv::from_chars(t, t + 3, v)}; std::printf("value %u ec %d", static_cast<unsigned>(static_cast<std::uint8_t>(v)), static_cast<int>(r.ec)); });
    return 0;
}
