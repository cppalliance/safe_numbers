#include <boost/safe_numbers.hpp>
#include "oracle/float_oracle.hpp"
#include "oracle/observe.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
using namespace boost::safe_numbers;
namespace so = sn::oracle;
namespace fp = sn::fp;

int main()
{
    const auto ab {0x7f800001U};  // signaling NaN
    const auto bb {fp::bits_of(1.0f)};
    const auto e {fp::evaluate<float>(fp::fop::add, ab, bb)};  // e.cat == invalid_op
    using h32 = basic_f32<sn::recording_handler>;
    const auto ob {so::observe_handler<float>([&] { return h32 {fp::from_bits<float>(ab)} + h32 {1.0f}; })};
    if (const auto err {so::check_float<float>(so::policy::handler, e, ob)}; !err.empty())
    {
        std::printf("VIOLATION: f32 sNaN + 1 through a handler: %s\n", err.c_str());
        return 1;
    }
    return 0;
}
