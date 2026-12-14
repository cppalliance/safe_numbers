// Prints the properties of the target that matter for the lane: word size, byte order, __int128.
#include <bit>
#include <cstddef>
#include <cstdio>

int main()
{
#ifdef __SIZEOF_INT128__
    const int has_int128 {1};
#else
    const int has_int128 {0};
#endif
    std::printf("pointer %zu bytes, size_t %zu, long %zu, __int128 %d, %s endian\n", sizeof(void*), sizeof(std::size_t), sizeof(long),
                has_int128, std::endian::native == std::endian::little ? "little" : "big");
    return 0;
}
