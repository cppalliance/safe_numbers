#include <version>
#include <simd>
#include <cstdio>
int main() {
#ifdef __glibcxx_simd
  std::printf("glibcxx_simd=%ld\n", (long)__glibcxx_simd);
#else
  std::printf("no glibcxx_simd\n");
#endif
}
