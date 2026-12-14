#include <boost/safe_numbers/floats.hpp>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
using namespace boost::safe_numbers;
template <class T, class F, class B>
void run(const char* n, const B snan_bits)
{
    const char* ops[] {"+", "-", "*", "/"};
    for (int i {}; i < 4; ++i)
    {
        T a {};
        T b {};
        static_assert(sizeof(T) == sizeof(B));
        std::memcpy(&a, &snan_bits, sizeof(B)); // object representation: no floating-point load
        const F one {1};
        std::memcpy(&b, &one, sizeof(F));
        B check {};
        std::memcpy(&check, &a, sizeof(B));
        try
        {
            const T r {i == 0 ? a + b : i == 1 ? a - b : i == 2 ? a * b : a / b};
            std::printf("%s sNaN %s 1: no exception\n", n, ops[i]);
        }
        catch (const std::exception& e)
        {
            std::printf("%s sNaN(bits %llx) %s 1: %s\n", n, static_cast<unsigned long long>(check), ops[i], e.what());
        }
    }
}
int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    run<f32, float, std::uint32_t>("f32", 0x7f800001U);
    run<f64, double, std::uint64_t>("f64", 0x7ff0000000000001ULL);
}
