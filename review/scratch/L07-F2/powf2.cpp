#include <cmath>
#include <cstdio>
int main()
{
    volatile float x {0x1.04c354p+0f};
    volatile float y {0x1.2ccde2p+12f};
    std::printf("powf = %a\n", static_cast<double>(std::pow(static_cast<float>(x), static_cast<float>(y))));
}
