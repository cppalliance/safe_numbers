// L02-F2-03: operator>> into u128 / i128 sets the bad bit in the middle of valid
// comma-separated input read through std::ifstream, where u64 and the builtin read it all.
//
// The same 5000 numbers ("1000000,1000001,...") are read with `in >> value >> separator` from
//   A. a regular file, and
//   B. a FIFO fed by a child process,
// into unsigned long long (the reference), u64, i64, u128 and i128 (C.IO.IN.1: a valid number
// that the target can hold is parsed and stored; oracle: the builtin extraction).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace boost::safe_numbers;

constexpr int count {5000};

struct tally
{
    int values {0};
    std::uint64_t sum {0};
    bool eof {false};
    bool bad {false};
};

inline std::uint64_t low_bits(const unsigned long long v) { return v; }
inline std::uint64_t low_bits(const u64 v) { return static_cast<std::uint64_t>(v); }
inline std::uint64_t low_bits(const i64 v) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(v)); }
inline std::uint64_t low_bits(const u128 v) { return static_cast<boost::int128::uint128>(v).low; }
inline std::uint64_t low_bits(const i128 v) { return static_cast<boost::int128::int128>(v).low; }

template <class T>
tally read_values(const std::string& path)
{
    tally t {};
    std::ifstream in {path};
    T value {};
    char separator {};
    while (in >> value)
    {
        ++t.values;
        t.sum += low_bits(value);
        if (!(in >> separator))
        {
            break;
        }
    }
    t.eof = in.eof();
    t.bad = in.bad();
    return t;
}

std::string make_text()
{
    std::string text {};
    for (int i {0}; i < count; ++i)
    {
        text += std::to_string(1000000 + i);
        text += i + 1 < count ? "," : "\n";
    }
    return text;
}

// Scenario A: a regular file.
template <class T>
tally from_file(const std::string& dir, const std::string& text)
{
    const std::string path {dir + "/values.csv"};
    {
        std::ofstream out {path};
        out << text;
    }
    const auto t {read_values<T>(path)};
    std::remove(path.c_str());
    return t;
}

// Scenario B: a FIFO; a child process writes the text.
template <class T>
tally from_fifo(const std::string& dir, const std::string& text)
{
    const std::string path {dir + "/values.fifo"};
    std::remove(path.c_str());
    if (mkfifo(path.c_str(), 0600) != 0)
    {
        std::perror("mkfifo");
        std::exit(2);
    }
    std::fflush(stdout);
    const auto pid {fork()};
    if (pid < 0)
    {
        std::perror("fork");
        std::exit(2);
    }
    if (pid == 0)
    {
        const int fd {open(path.c_str(), O_WRONLY)};
        std::size_t done {0};
        while (fd >= 0 && done < text.size())
        {
            const auto n {write(fd, text.data() + done, text.size() - done)};
            if (n <= 0)
            {
                break;
            }
            done += static_cast<std::size_t>(n);
        }
        _exit(0);
    }
    const auto t {read_values<T>(path)};
    int status {0};
    waitpid(pid, &status, 0);
    std::remove(path.c_str());
    return t;
}

static int violations {0};

void compare(const char* scenario, const char* type_name, const tally& want, const tally& got)
{
    if (got.values == want.values && got.sum == want.sum && got.eof == want.eof && got.bad == want.bad)
    {
        return;
    }
    ++violations;
    std::printf("VIOLATION: %s, %s: read %d of %d values, then eof=%d bad=%d; the builtin reads %d values and ends with eof=%d bad=%d\n",
                scenario, type_name, got.values, count, got.eof ? 1 : 0, got.bad ? 1 : 0, want.values, want.eof ? 1 : 0, want.bad ? 1 : 0);
}

int main()
{
    std::string tmpl {std::string {std::getenv("TMPDIR") != nullptr ? std::getenv("TMPDIR") : "/tmp"} + "/sn-L02-F2-03-data.XXXXXX"};
    if (mkdtemp(tmpl.data()) == nullptr)
    {
        std::perror("mkdtemp");
        return 2;
    }
    const std::string dir {tmpl};
    const auto text {make_text()};

    const auto file_ref {from_file<unsigned long long>(dir, text)};
    const auto fifo_ref {from_fifo<unsigned long long>(dir, text)};
    if (file_ref.values != count || fifo_ref.values != count)
    {
        std::printf("setup problem: the builtin read %d and %d of %d values\n", file_ref.values, fifo_ref.values, count);
        rmdir(dir.c_str());
        return 2;
    }

    compare("std::ifstream on a regular file", "u64", file_ref, from_file<u64>(dir, text));
    compare("std::ifstream on a regular file", "i64", file_ref, from_file<i64>(dir, text));
    compare("std::ifstream on a regular file", "u128", file_ref, from_file<u128>(dir, text));
    compare("std::ifstream on a regular file", "i128", file_ref, from_file<i128>(dir, text));

    compare("std::ifstream on a FIFO", "u64", fifo_ref, from_fifo<u64>(dir, text));
    compare("std::ifstream on a FIFO", "i64", fifo_ref, from_fifo<i64>(dir, text));
    compare("std::ifstream on a FIFO", "u128", fifo_ref, from_fifo<u128>(dir, text));
    compare("std::ifstream on a FIFO", "i128", fifo_ref, from_fifo<i128>(dir, text));

    rmdir(dir.c_str());
    if (violations == 0)
    {
        std::printf("u128 and i128 read all %d comma-separated values in both scenarios\n", count);
        return 0;
    }
    return 1;
}
