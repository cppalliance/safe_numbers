// L01-F2-02 minimized. C.IO.IN.4 item (4): invalid text read into a bounded target
// sets the fail bit and never throws. No harness headers.
// Exit 0: contract holds; 1: violated; 2: a premise of the test is broken.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <sstream>
#include <stdexcept>

using namespace boost::safe_numbers;

namespace {

// 0: fail bit set, nothing thrown. 1: std::domain_error. 2: other exception. 3: fail bit clear.
template <typename T>
auto read_abc(T& v) -> int
{
    std::istringstream is {"abc"};

    try
    {
        is >> v;
    }
    catch (const std::domain_error& e)
    {
        std::printf("    threw std::domain_error(\"%s\"), fail bit %s\n", e.what(), is.fail() ? "set" : "clear");
        return 1;
    }
    catch (const std::exception&)
    {
        return 2;
    }

    return is.fail() ? 0 : 3;
}

} // namespace

int main()
{
    // Premise 1: the builtin extractor stores 0, sets the fail bit and does not throw
    std::uint32_t raw {0xDEADBEEFU};
    if (read_abc(raw) != 0 || raw != 0U)
    {
        std::printf("PREMISE BROKEN: builtin extraction of \"abc\"\n");
        return 2;
    }

    // Premise 2: a non-bounded library type and a bounded type that admits 0 do the same
    u32 plain {12U};
    bounded_uint<0U, 20U> with_zero {std::uint8_t {12}};
    if (read_abc(plain) != 0 || read_abc(with_zero) != 0)
    {
        std::printf("PREMISE BROKEN: u32 or bounded_uint<0U, 20U> did not use the fail bit\n");
        return 2;
    }

    auto violations {0};

    bounded_uint<10U, 20U> bu {std::uint8_t {12}};
    std::printf("bounded_uint<10U, 20U> >> \"abc\"\n");
    const auto r_bu {read_abc(bu)};

    bounded_int<-20, -10> bi {std::int8_t {-12}};
    std::printf("bounded_int<-20, -10> >> \"abc\"\n");
    const auto r_bi {read_abc(bi)};

    bounded_float<1.0, 2.0> bf {1.25};
    std::printf("bounded_float<1.0, 2.0> >> \"abc\"\n");
    const auto r_bf {read_abc(bf)};

    if (r_bu != 0)
    {
        ++violations;
        std::printf("VIOLATION: bounded_uint<10U, 20U> >> \"abc\": outcome %d, expected 0\n", r_bu);
    }
    if (r_bi != 0)
    {
        ++violations;
        std::printf("VIOLATION: bounded_int<-20, -10> >> \"abc\": outcome %d, expected 0\n", r_bi);
    }
    if (r_bf != 0)
    {
        ++violations;
        std::printf("VIOLATION: bounded_float<1.0, 2.0> >> \"abc\": outcome %d, expected 0\n", r_bf);
    }

    // The targets must still be inside their bounds (C.BOUNDED.INVARIANT.1)
    const auto bu_raw {static_cast<std::uint8_t>(bu)};
    const auto bi_raw {static_cast<std::int8_t>(bi)};
    const auto bf_raw {static_cast<double>(bf)};
    std::printf("targets after: %d %d %g\n", static_cast<int>(bu_raw), static_cast<int>(bi_raw), bf_raw);
    if (bu_raw < 10 || bu_raw > 20 || bi_raw < -20 || bi_raw > -10 || !(bf_raw >= 1.0 && bf_raw <= 2.0))
    {
        ++violations;
        std::printf("VIOLATION: a target left its bounds\n");
    }

    if (violations != 0)
    {
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
