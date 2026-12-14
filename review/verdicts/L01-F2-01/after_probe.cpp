// Validator probe for L01-F2-01: the target value after from_chars throws.
// Exit 0 when every target still holds its prior value, 1 otherwise.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>

using namespace boost::safe_numbers;

namespace {

int changed {0};

// Parses text into a target built from prior and reports the value seen afterwards
template <typename T, typename U>
void probe(const char* label, const char* text, const U prior)
{
    T v {prior};
    bool threw {false};

    try
    {
        static_cast<void>(boost::charconv::from_chars(text, text + std::strlen(text), v));
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }

    const auto after {static_cast<U>(v)};
    if (after != prior)
    {
        ++changed;
    }
    std::printf("%s <- \"%s\": threw=%d prior=%g after=%g\n", label, text, static_cast<int>(threw),
                static_cast<double>(prior), static_cast<double>(after));
}

} // namespace

int main()
{
    probe<bounded_uint<0U, 20U>, std::uint8_t>("bounded_uint<0U,20U>", "25", std::uint8_t {12});
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10U,20U>", "abc", std::uint8_t {12});
    probe<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10U,20U>", "300", std::uint8_t {12});
    probe<bounded_int<-5, 5>, std::int8_t>("bounded_int<-5,5>", "-6", std::int8_t {3});
    probe<bounded_float<1.0, 2.0>, double>("bounded_float<1.0,2.0>", "2.5", 1.25);
    probe<bounded_float<1.0, 2.0>, double>("bounded_float<1.0,2.0>", "abc", 1.25);
    probe<bounded_float<-1.0, 2.0>, double>("bounded_float<-1.0,2.0>", "nan", 1.25);
    probe<bounded_float<1.0, 2.0>, double>("bounded_float<1.0,2.0>", "1e400", 1.25);

    return changed == 0 ? 0 : 1;
}
