// L06-F3-01 validator scope check: which targets and which stream states are affected.
// Build twice, with -ftrivial-auto-var-init=zero and =pattern, and compare the two outputs.
// A line that differs between the builds names an affected case. Always exits 0.
// A bounded object found outside its domain is reported on a line starting with "OUT-OF-DOMAIN".

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace boost::safe_numbers;

// Raw object bytes as hex, so a bounded object is inspected without its checked conversion
template <class T>
auto bytes_of(const T& v) -> std::string
{
    static_assert(std::is_trivially_copyable_v<T>);
    unsigned char raw[sizeof(T)] {};
    std::memcpy(raw, &v, sizeof(T));
    std::string s {};
    for (std::size_t i {sizeof(T)}; i-- > 0;)
    {
        char buf[3] {};
        std::snprintf(buf, sizeof(buf), "%02X", static_cast<unsigned>(raw[i]));
        s += buf;
    }
    return s;
}

enum class state { empty, blanks, after_last, failed_before };

auto state_name(const state s) -> const char*
{
    switch (s)
    {
        case state::empty: return "empty stream";
        case state::blanks: return "only whitespace";
        case state::after_last: return "after the last number";
        default: return "fail bit already set";
    }
}

// Puts is into the wanted state without touching the library
void prepare(std::istringstream& is, const state s)
{
    switch (s)
    {
        case state::empty:
            is.str("");
            break;
        case state::blanks:
            is.str(" \t\n");
            break;
        case state::after_last:
        {
            is.str("5");
            auto skip {0};
            is >> skip;
            break;
        }
        default:
            is.str("5");
            is.setstate(std::ios_base::failbit);
            break;
    }
}

template <class T, class Init>
[[gnu::noinline]] void probe(const char* name, const Init init, const state s)
{
    std::istringstream is {};
    prepare(is, s);
    T v {init};
    auto threw {false};
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
        threw = true;
    }
    std::printf("%-28s %-22s threw=%d fail=%d bytes=%s\n", name, state_name(s), static_cast<int>(threw),
                static_cast<int>(is.fail()), bytes_of(v).c_str());
}

// Raw domain check of a bounded object after a probe
template <class T, class U>
[[gnu::noinline]] void domain(const char* name, const U init, const U lo, const U hi, const state s)
{
    std::istringstream is {};
    prepare(is, s);
    T v {init};
    try
    {
        is >> v;
    }
    catch (const std::domain_error&)
    {
    }
    static_assert(sizeof(T) == sizeof(U));
    U raw {};
    std::memcpy(&raw, &v, sizeof(U));
    const auto inside {raw >= lo && raw <= hi};
    std::printf("%s %s after %s\n", inside ? "in-domain    " : "OUT-OF-DOMAIN", name, state_name(s));
}

int main()
{
    const state all[] {state::empty, state::blanks, state::after_last, state::failed_before};

    for (const auto s : all)
    {
        probe<u32, std::uint32_t>("u32", 7U, s);
        probe<i32, std::int32_t>("i32", 7, s);
        probe<bounded_uint<0U, 20U>, std::uint8_t>("bounded_uint<0, 20>", std::uint8_t {12}, s);
    }

    const auto s {state::empty};
    probe<u8, std::uint8_t>("u8", std::uint8_t {7}, s);
    probe<u16, std::uint16_t>("u16", std::uint16_t {7}, s);
    probe<u64, std::uint64_t>("u64", std::uint64_t {7}, s);
    probe<u128, std::uint32_t>("u128", 7U, s);
    probe<i8, std::int8_t>("i8", std::int8_t {7}, s);
    probe<i16, std::int16_t>("i16", std::int16_t {7}, s);
    probe<i64, std::int64_t>("i64", std::int64_t {7}, s);
    probe<i128, std::int32_t>("i128", 7, s);
    probe<f32, float>("f32", 0.5F, s);
    probe<f64, double>("f64", 0.5, s);
    probe<sat_u32, std::uint32_t>("sat_u32", 7U, s);
    probe<bounded_int<-5, 5>, std::int8_t>("bounded_int<-5, 5>", std::int8_t {3}, s);
    probe<bounded_uint<1000U, 5000U>, std::uint16_t>("bounded_uint<1000, 5000>", std::uint16_t {1500}, s);
    probe<bounded_float<0.0, 1.0>, double>("bounded_float<0.0, 1.0>", 0.5, s);

    for (const auto st : all)
    {
        domain<bounded_uint<0U, 20U>, std::uint8_t>("bounded_uint<0, 20>", std::uint8_t {12}, std::uint8_t {0}, std::uint8_t {20}, st);
        domain<bounded_uint<10U, 20U>, std::uint8_t>("bounded_uint<10, 20>", std::uint8_t {12}, std::uint8_t {10}, std::uint8_t {20}, st);
        domain<bounded_int<-5, 5>, std::int8_t>("bounded_int<-5, 5>", std::int8_t {3}, std::int8_t {-5}, std::int8_t {5}, st);
        domain<bounded_float<0.0, 1.0>, double>("bounded_float<0.0, 1.0>", 0.5, 0.0, 1.0, st);
    }

    return 0;
}
