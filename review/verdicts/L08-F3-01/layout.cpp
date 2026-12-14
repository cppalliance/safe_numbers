// L08-F3-01, validator probe: name, storage and layout of simd::vec in one build
#include <boost/safe_numbers/simd.hpp>

#include <boost/core/demangle.hpp>

#include <cstdio>
#include <string>
#include <typeinfo>

using namespace boost::safe_numbers;

template <typename V>
void show(const char* what)
{
    std::printf("  %-12s sizeof %2u alignof %2u\n", what, static_cast<unsigned>(sizeof(V)), static_cast<unsigned>(alignof(V)));
}

int main()
{
    std::printf("  mangled vec<u32, 8>: %s\n", typeid(simd::vec<u32, 8>).name());
    std::printf("  storage_type: %s\n", boost::core::demangle(typeid(simd::vec<u32, 8>::storage_type).name()).c_str());
    show<simd::vec<u32, 8>>("vec<u32, 8>");
    show<simd::vec<u32, 4>>("vec<u32, 4>");
    show<simd::vec<u32, 3>>("vec<u32, 3>");
    show<simd::vec<u8, 5>>("vec<u8, 5>");
    show<simd::vec<f64, 3>>("vec<f64, 3>");
    return 0;
}
