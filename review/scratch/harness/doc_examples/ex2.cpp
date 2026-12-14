#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <cstdlib>
using namespace boost::safe_numbers;

int main()
{
    const auto r {sn::run_in_child([] {
        const strict_i32 m {sn::opaque(INT32_MIN)};
        const auto q {m / strict_i32 {-1}};
        std::printf("returned %d\n", static_cast<int>(static_cast<std::int32_t>(q)));
    })};
    if (r.how != sn::child_end::exited || r.code != EXIT_FAILURE || !r.out.empty())
    {
        std::printf("VIOLATION: strict_i32 MIN / -1: expected exit(EXIT_FAILURE); observed %s\n", r.describe().c_str());
        return 1;
    }
    return 0;
}
