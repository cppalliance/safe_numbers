#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstring>
#include <iostream>

using namespace boost::safe_numbers;

template <class T>
void read_all(const char* name)
{
    int n {0};
    T v {};
    char sep {};
    while (std::cin >> v)
    {
        ++n;
        if (!(std::cin >> sep))
        {
            break;
        }
    }
    std::printf("%-6s read %d values; eof=%d fail=%d bad=%d\n", name, n, std::cin.eof() ? 1 : 0, std::cin.fail() ? 1 : 0, std::cin.bad() ? 1 : 0);
}

int main(int argc, char** argv)
{
    if (argc > 2 && std::strcmp(argv[2], "nosync") == 0)
    {
        std::ios::sync_with_stdio(false);
    }
    if (argv[1][0] == 'b')
    {
        read_all<unsigned long long>("ull");
    }
    else if (argv[1][0] == 'u')
    {
        read_all<u128>("u128");
    }
    else
    {
        read_all<u64>("u64");
    }
    return 0;
}
