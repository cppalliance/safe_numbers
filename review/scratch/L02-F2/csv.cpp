#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

template <class T>
void read_all(std::istream& in, const char* name, const int expected)
{
    int n {0};
    T v {};
    char sep {};
    unsigned long long sum {0};
    while (in >> v)
    {
        ++n;
        if (!(in >> sep))
        {
            break;
        }
    }
    std::printf("%-6s read %d of %d values; eof=%d fail=%d bad=%d\n", name, n, expected, in.eof() ? 1 : 0, in.fail() ? 1 : 0, in.bad() ? 1 : 0);
}

int main(int argc, char** argv)
{
    const std::string path {argc > 1 ? argv[1] : "/tmp/sn-l02f2-csv.txt"};
    const int count {5000};
    {
        std::ofstream out {path};
        for (int i {0}; i < count; ++i)
        {
            out << (1000000 + i) << (i + 1 < count ? "," : "\n");
        }
    }
    {
        std::ifstream in {path};
        read_all<unsigned long long>(in, "ull", count);
    }
    {
        std::ifstream in {path};
        read_all<u64>(in, "u64", count);
    }
    {
        std::ifstream in {path};
        read_all<u128>(in, "u128", count);
    }
    {
        std::ifstream in {path};
        read_all<i128>(in, "i128", count);
    }
    {
        std::ifstream f {path};
        std::stringstream ss {};
        ss << f.rdbuf();
        read_all<u128>(ss, "u128ss", count);
    }
    std::remove(path.c_str());
    return 0;
}
