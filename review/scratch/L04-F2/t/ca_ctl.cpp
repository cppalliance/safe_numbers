#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
template <typename X> [[gnu::noinline]] void sink(const X& x) { std::printf("%d\n", static_cast<int>(sizeof(x))); }
int main()
{
    const u8 mx {255}; const u8 one {1};
    sink(mx + one);
    return 0;
}
