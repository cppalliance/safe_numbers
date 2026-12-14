// 128-bit only random driver around the harness integer fuzz target (for sanitized runs on other targets)
#define SN_LIBFUZZER
#include "fuzz/fuzz_int_ops.cpp"
#include <chrono>
#include <random>

int main(int argc, char** argv)
{
    const double seconds {argc > 1 ? std::atof(argv[1]) : 10.0};
    const std::uint64_t seed {argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1ULL};
    std::mt19937_64 rng {seed};
    std::uint8_t buf[96];
    const auto start {std::chrono::steady_clock::now()};
    std::uint64_t iters {0};
    for (;;)
    {
        const auto n {static_cast<std::size_t>(8 + rng() % (sizeof(buf) - 8))};
        const auto mode {rng() % 4};
        for (std::size_t i {0}; i < n; ++i)
        {
            const auto b {static_cast<std::uint8_t>(rng())};
            // bias toward limb edges: runs of 00 / ff / 80 / 7f
            buf[i] = mode == 0 ? b : (b < 96 ? 0x00 : b < 192 ? 0xff : b < 208 ? 0x80 : b < 224 ? 0x7f : b < 240 ? 0x01 : static_cast<std::uint8_t>(rng()));
        }
        buf[0] = (rng() & 1U) ? 4 : 9; // u128 or i128
        sn::fuzz::g_input = buf;
        sn::fuzz::g_input_size = n;
        LLVMFuzzerTestOneInput(buf, n);
        ++iters;
        if ((iters & 255) == 0 && std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() > seconds)
        {
            break;
        }
    }
    std::printf("FZ128: %llu inputs, seed %llu, no violation\n", static_cast<unsigned long long>(iters), static_cast<unsigned long long>(seed));
    return 0;
}
