// When does Clang turn the surviving check into a compile error, and when only into an
// undefined symbol? SHAPE 1: plain call. 2: inside try. 3: a local with a destructor is live.
#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>
using namespace boost::safe_numbers;
#if SHAPE == 1
extern "C" int f() { return static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U})); }
#elif SHAPE == 2
extern "C" int f()
{
    try
    {
        return static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U}));
    }
    catch (const std::domain_error&)
    {
        return -1;
    }
}
#elif SHAPE == 3
void sink(const std::string&);
extern "C" int f(const char* name)
{
    const std::string label {name};
    const auto r {static_cast<int>(static_cast<std::uint32_t>(u32 {10U} / u32 {0U}))};
    sink(label);
    return r;
}
#endif
