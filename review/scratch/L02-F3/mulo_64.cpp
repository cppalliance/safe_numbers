// i64 only: does signed 64-bit multiplication link (32-bit targets: __mulodi4)?
#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
int main(int argc, char**)
{
    const i64 a {static_cast<std::int64_t>(argc) << 62};
    const i64 b {static_cast<std::int64_t>(argc + 2)};
    try { const auto r {a * b}; static_cast<void>(r); std::printf("i64 mul: no throw (wrong)\n"); return 1; }
    catch (const std::overflow_error& e) { std::printf("i64 mul: %s\n", e.what()); }
    return 0;
}
