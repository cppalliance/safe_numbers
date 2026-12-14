// Which bits does the conversion operator of f32 / f64 return for a stored signaling NaN?
#include <boost/safe_numbers/floats.hpp>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>

using namespace boost::safe_numbers;

int main()
{
    std::printf("FLT_EVAL_METHOD=%d\n", static_cast<int>(FLT_EVAL_METHOD));
    const std::uint32_t sb {0x7f800001U};
    float raw {};
    std::memcpy(&raw, &sb, sizeof(raw));
    const f32 x {raw};
    std::uint32_t stored {};
    std::memcpy(&stored, &x, sizeof(stored));
    const float back {static_cast<float>(x)};
    std::uint32_t got {};
    std::memcpy(&got, &back, sizeof(got));
    std::printf("f32 stored %08x, static_cast<float> gives %08x\n", static_cast<unsigned>(stored), static_cast<unsigned>(got));

    const std::uint64_t db {0x7ff0000000000001ULL};
    double draw {};
    std::memcpy(&draw, &db, sizeof(draw));
    const f64 y {draw};
    std::uint64_t dstored {};
    std::memcpy(&dstored, &y, sizeof(dstored));
    const double dback {static_cast<double>(y)};
    std::uint64_t dgot {};
    std::memcpy(&dgot, &dback, sizeof(dgot));
    std::printf("f64 stored %016llx, static_cast<double> gives %016llx\n", static_cast<unsigned long long>(dstored), static_cast<unsigned long long>(dgot));
    return 0;
}
