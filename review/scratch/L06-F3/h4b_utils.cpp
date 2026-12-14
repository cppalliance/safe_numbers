// H4b: abs_diff / div_ceil / next_multiple_of on bounded types; H6: from_chars into bounded; random draws.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/random.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

using namespace boost::safe_numbers;

template <class F>
void child(const char* what, F&& f)
{
    const auto r {sn::run_in_child(f)};
    std::string out {r.out};
    while (!out.empty() && out.back() == '\n') { out.pop_back(); }
    for (auto& c : out) { if (c == '\n') { c = '|'; } }
    std::printf("%-62s -> %s [%s]\n", what, r.describe().c_str(), out.substr(0, 150).c_str());
}

using b1 = bounded_uint<10U, 100U>;
using b0 = bounded_uint<0U, 100U>;
using bi = bounded_int<-100, 100>;
using bi2 = bounded_int<5, 100>;

int main()
{
    child("abs_diff(bounded_uint<10,100>{50},{45}) (5 < Min)", [] { const auto r {abs_diff(b1 {sn::opaque(std::uint8_t {50})}, b1 {sn::opaque(std::uint8_t {45})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("abs_diff(bounded_uint<10,100>{80},{20}) (60 ok)", [] { const auto r {abs_diff(b1 {sn::opaque(std::uint8_t {80})}, b1 {sn::opaque(std::uint8_t {20})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("abs_diff(bounded_int<-100,100>{100},{-100}) (200 > Max)", [] { const auto r {abs_diff(bi {sn::opaque(std::int8_t {100})}, bi {sn::opaque(std::int8_t {-100})})}; std::printf("R %d\n", static_cast<int>(static_cast<std::int8_t>(r))); });
    child("div_ceil(bounded_uint<0,100>{7},{2}) (4 ok)", [] { const auto r {div_ceil(b0 {sn::opaque(std::uint8_t {7})}, b0 {sn::opaque(std::uint8_t {2})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("div_ceil(bounded_uint<0,100>{7},{0})", [] { const auto r {div_ceil(b0 {sn::opaque(std::uint8_t {7})}, b0 {sn::opaque(std::uint8_t {0})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("div_ceil(bounded_uint<10,100>{100},{10}) (10 ok)", [] { const auto r {div_ceil(b1 {sn::opaque(std::uint8_t {100})}, b1 {sn::opaque(std::uint8_t {10})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("next_multiple_of(bounded_uint<10,100>{55},{10}) (60 ok)", [] { const auto r {next_multiple_of(b1 {sn::opaque(std::uint8_t {55})}, b1 {sn::opaque(std::uint8_t {10})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("next_multiple_of(bounded_uint<0,100>{55},{10}) (60 ok)", [] { const auto r {next_multiple_of(b0 {sn::opaque(std::uint8_t {55})}, b0 {sn::opaque(std::uint8_t {10})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("next_multiple_of(bounded_uint<0,100>{95},{10}) (100 ok)", [] { const auto r {next_multiple_of(b0 {sn::opaque(std::uint8_t {95})}, b0 {sn::opaque(std::uint8_t {10})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });
    child("next_multiple_of(bounded_uint<0,100>{95},{30}) (120 > Max)", [] { const auto r {next_multiple_of(b0 {sn::opaque(std::uint8_t {95})}, b0 {sn::opaque(std::uint8_t {30})})}; std::printf("R %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r))); });

    // from_chars into bounded
    const auto fc = [](const char* text)
    {
        return [text]
        {
            b1 v {std::uint8_t {50}};
            const auto r {boost::charconv::from_chars(text, text + std::strlen(text), v)};
            std::printf("ec=%d value=%u", static_cast<int>(r.ec), static_cast<unsigned>(static_cast<std::uint8_t>(v)));
        };
    };
    child("from_chars(\"55\") into bounded_uint<10,100>{50}", fc("55"));
    child("from_chars(\"abc\") into bounded_uint<10,100>{50}", fc("abc"));
    child("from_chars(\"5\") into bounded_uint<10,100>{50}", fc("5"));
    child("from_chars(\"200\") into bounded_uint<10,100>{50}", fc("200"));
    child("from_chars(\"999\") into bounded_uint<10,100>{50}", fc("999"));

    // random draws stay in [a, b]
    child("uniform_int_distribution<bounded> draws", []
    {
        std::mt19937_64 gen {42};
        boost::random::uniform_int_distribution<b1> d1 {};
        boost::random::uniform_int_distribution<b1> d2 {b1 {std::uint8_t {20}}, b1 {std::uint8_t {30}}};
        boost::random::uniform_int_distribution<bi> d3 {bi {std::int8_t {-100}}, bi {std::int8_t {-90}}};
        boost::random::uniform_int_distribution<bounded_uint<0ULL, 18446744073709551615ULL>> d4 {};
        long long bad {};
        for (int i {}; i < 200000; ++i)
        {
            const auto a {static_cast<std::uint8_t>(d1(gen))};
            const auto b {static_cast<std::uint8_t>(d2(gen))};
            const auto c {static_cast<std::int8_t>(d3(gen))};
            static_cast<void>(d4(gen));
            bad += (a < 10 || a > 100) + (b < 20 || b > 30) + (c < -100 || c > -90);
        }
        std::printf("bad=%lld", bad);
    });
    return 0;
}
