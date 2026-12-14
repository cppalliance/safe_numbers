#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace boost::safe_numbers;

template <class T>
void read_all(const std::string& path, const char* name, const int count)
{
    std::remove(path.c_str());
    if (mkfifo(path.c_str(), 0600) != 0)
    {
        std::perror("mkfifo");
        return;
    }
    const auto pid {fork()};
    if (pid == 0)
    {
        std::ofstream out {path};
        for (int i {0}; i < count; ++i)
        {
            out << (1000000 + i) << (i + 1 < count ? "," : "\n");
        }
        out.close();
        _exit(0);
    }
    {
        std::ifstream in {path};
        int n {0};
        T v {};
        char sep {};
        while (in >> v)
        {
            ++n;
            if (!(in >> sep))
            {
                break;
            }
        }
        std::printf("%-6s read %d of %d values; eof=%d fail=%d bad=%d\n", name, n, count, in.eof() ? 1 : 0, in.fail() ? 1 : 0, in.bad() ? 1 : 0);
    }
    int st {0};
    waitpid(pid, &st, 0);
    std::remove(path.c_str());
}

int main()
{
    signal(SIGPIPE, SIG_IGN);
    const std::string path {"/tmp/sn-l02f2-fifo"};
    read_all<unsigned long long>(path, "ull", 5000);
    read_all<u64>(path, "u64", 5000);
    read_all<u128>(path, "u128", 5000);
    read_all<i128>(path, "i128", 5000);
    return 0;
}
