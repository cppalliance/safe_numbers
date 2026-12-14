#include <boost/int128/int128.hpp>
#include <boost/int128/format.hpp>
#include <format>
#include <cstdio>
int main()
{
    const boost::int128::uint128 v {1234567ULL};
    for (const char* spec : {"{}", "{:L}", "{:{}}"})
    {
        try
        {
            const int w {12};
            std::printf("%s -> \"%s\"\n", spec, std::vformat(spec, std::make_format_args(v, w)).c_str());
        }
        catch (const std::format_error& e)
        {
            std::printf("%s -> std::format_error(%s)\n", spec, e.what());
        }
    }
    return 0;
}
