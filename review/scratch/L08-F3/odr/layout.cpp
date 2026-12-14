#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
#include <typeinfo>
#include <cxxabi.h>
using namespace boost::safe_numbers;
template <typename V> void show(const char* name)
{
    int st {};
    char* dm {abi::__cxa_demangle(typeid(typename V::storage_type).name(), nullptr, nullptr, &st)};
    std::printf("%-22s sizeof %2zu alignof %2zu  storage %s\n", name, sizeof(V), alignof(V), dm != nullptr ? dm : "?");
}
int main()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    std::puts("backend: std::simd");
#else
    std::puts("backend: array");
#endif
    show<simd::vec<u32, 3>>("simd::vec<u32, 3>");
    show<simd::vec<u32, 4>>("simd::vec<u32, 4>");
    show<simd::vec<u32, 8>>("simd::vec<u32, 8>");
    show<simd::vec<u8, 5>>("simd::vec<u8, 5>");
    show<simd::vec<f64, 3>>("simd::vec<f64, 3>");
    show<simd::vec<f32, 8>>("simd::vec<f32, 8>");
    std::printf("mangled simd::vec<u32, 8>: %s\n", typeid(simd::vec<u32, 8>).name());
}
