// Sensitivity check for h3_sweep.cpp: sweep a type with deliberately wrong declared bounds in the oracle.
#define main sweep_main
#include "h3_sweep.cpp"
#undef main
int main()
{
    sweep<bounded_uint<10U, 200U>>("PLANT bounded_uint<10,200> vs oracle [10,199]", big {10}, big {199}, true, 0);
    sweep<bounded_int<-100, 100>>("PLANT bounded_int<-100,100> vs oracle [-99,100]", big {-99}, big {100}, true, 0);
    std::printf("planted bad=%lld\n", g_bad);
    return 0;
}
