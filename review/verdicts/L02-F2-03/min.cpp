// L02-F2-03 minimized (validator's own reproducer, no harness headers).
//
// The text "1000000,1000001,...,1000999\n" (1000 valid numbers, 8000 bytes) is read with
// `in >> value >> comma` through std::ifstream from
//   A. a regular file, and
//   B. a pipe opened by its /dev/fd name (not seekable).
// Expected for every type and both sources: 1000 values, value i == 1000000 + i,
// sum == 1000499500, bad bit clear, eof reached.
//
// Exit 0: contract holds. Exit 1: violated. Exit 2: setup problem.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

using namespace boost::safe_numbers;

static int failures {0};

// The decimal text of a value, through operator<< (which never puts characters back).
template <class T>
std::string text_of(const T& value)
{
    std::ostringstream os {};
    os << value;
    return os.str();
}

template <class T>
void read_all(const char* source, const char* type_name, const std::string& path)
{
    std::ifstream in {path};
    if (!in)
    {
        std::printf("setup problem: cannot open %s\n", path.c_str());
        std::exit(2);
    }

    int values {0};
    int wrong {0};
    std::uint64_t sum {0};
    T value {};
    char comma {};
    while (in >> value)
    {
        if (text_of(value) != std::to_string(1000000 + values))
        {
            ++wrong;
        }
        sum += static_cast<std::uint64_t>(1000000 + values);
        ++values;
        in >> comma;
    }

    const bool ok {values == 1000 && wrong == 0 && sum == UINT64_C(1000499500) && !in.bad() && in.eof()};
    if (ok)
    {
        std::printf("ok:        %-14s %-18s 1000 values, eof\n", source, type_name);
        return;
    }
    ++failures;
    std::printf("VIOLATION: %-14s %-18s %d of 1000 values (%d wrong), then bad=%d fail=%d eof=%d, last stored value %s\n",
                source, type_name, values, wrong, in.bad() ? 1 : 0, in.fail() ? 1 : 0, in.eof() ? 1 : 0,
                text_of(value).c_str());
}

std::string make_text()
{
    std::string text {};
    for (int i {0}; i < 1000; ++i)
    {
        text += std::to_string(1000000 + i);
        text += i < 999 ? "," : "\n";
    }
    return text;
}

template <class T>
void from_file(const char* type_name, const std::string& text)
{
    std::string path {std::string {std::getenv("TMPDIR") != nullptr ? std::getenv("TMPDIR") : "/tmp"} + "/sn-L02-F2-03-min.XXXXXX"};
    const int fd {mkstemp(path.data())};
    if (fd < 0 || write(fd, text.data(), text.size()) != static_cast<ssize_t>(text.size()))
    {
        std::perror("mkstemp/write");
        std::exit(2);
    }
    close(fd);
    read_all<T>("regular file", type_name, path);
    std::remove(path.c_str());
}

template <class T>
void from_pipe(const char* type_name, const std::string& text)
{
    int fds[2] {};
    // 8000 bytes fit in the pipe buffer, so the write completes before anything is read
    if (pipe(fds) != 0 || write(fds[1], text.data(), text.size()) != static_cast<ssize_t>(text.size()))
    {
        std::perror("pipe/write");
        std::exit(2);
    }
    close(fds[1]);
    read_all<T>("pipe (/dev/fd)", type_name, "/dev/fd/" + std::to_string(fds[0]));
    close(fds[0]);
}

int main()
{
    const auto text {make_text()};
    if (text.size() != 8000U)
    {
        std::printf("setup problem: text is %zu bytes\n", text.size());
        return 2;
    }

    from_file<unsigned long long>("unsigned long long", text);
    from_file<u64>("u64", text);
    from_file<u128>("u128", text);
    from_file<i128>("i128", text);

    from_pipe<unsigned long long>("unsigned long long", text);
    from_pipe<u64>("u64", text);
    from_pipe<u128>("u128", text);
    from_pipe<i128>("i128", text);

    return failures == 0 ? 0 : 1;
}
