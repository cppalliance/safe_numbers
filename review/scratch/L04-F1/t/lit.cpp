// 128-bit literal frontier: constant-evaluability and runtime outcome for decimal tokens
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

template <class T>
void show(const char* name, const bool is_const, T (*f)())
{
    try
    {
        const auto v {static_cast<typename T::basis_type>(f())};
        std::printf("%-60s CT const=%d RT value hi=0x%016llx lo=0x%016llx\n", name, is_const ? 1 : 0,
                    static_cast<unsigned long long>(v.high), static_cast<unsigned long long>(v.low));
    }
    catch (const std::overflow_error&)
    {
        std::printf("%-60s CT const=%d RT overflow_error\n", name, is_const ? 1 : 0);
    }
    catch (const std::invalid_argument&)
    {
        std::printf("%-60s CT const=%d RT invalid_argument\n", name, is_const ? 1 : 0);
    }
}

#define L(tok) show<decltype(tok)>(#tok, SN_IS_CONSTANT(tok), [] { return tok; });

int main()
{
    L(340282366920938463463374607431768211455_u128)
    L(340282366920938463463374607431768211456_u128)
    L(340282366920938463463374607431768211457_u128)
    L(340282366920938463463374607431768211465_u128)
    L(680564733841876926926749214863536422912_u128)
    L(999999999999999999999999999999999999999_u128)
    L(1000000000000000000000000000000000000000_u128)
    L(3402823669209384634633746074317682114550_u128)
    L(6277101735386680763835789423207666416102355444464034512896_u128)
    L(100000000000000000000000000000000000000000000000000000000000000000000000000000_u128)
    L(000000000000000000000000000000000000000000000000000000000000000000000000000001_u128)
    L(18446744073709551616_u128)
    L(170141183460469231731687303715884105727_i128)
    L(170141183460469231731687303715884105728_i128)
    L(170141183460469231731687303715884105729_i128)
    L(340282366920938463463374607431768211455_i128)
    L(340282366920938463463374607431768211456_i128)
    L(340282366920938463463374607431768211457_i128)
    L(999999999999999999999999999999999999999_i128)
    L(1701411834604692317316873037158841057270_i128)
    L(680564733841876926926749214863536422913_i128)
    return 0;
}
