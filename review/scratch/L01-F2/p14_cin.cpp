// Probe: std::cin >> u128 when the number is followed directly by other characters.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

using namespace boost::safe_numbers;

template <typename T, typename Show>
int run(Show show)
{
    T a {};
    std::cin >> a;
    const bool f1 {std::cin.fail()};
    const bool b1 {std::cin.bad()};
    std::string rest;
    std::cin.clear();
    std::getline(std::cin, rest);
    std::printf("first=%s fail=%d bad=%d rest=\"%s\"\n", show(a).c_str(), (int)f1, (int)b1, rest.c_str());
    return 0;
}

int main(int argc, char** argv)
{
    if (argc > 2 && std::strcmp(argv[2], "nosync") == 0)
    {
        std::ios_base::sync_with_stdio(false);
    }
    if (argc > 1 && std::strcmp(argv[1], "u64") == 0)
    {
        return run<u64>([](const u64& v) { return std::to_string(static_cast<std::uint64_t>(v)); });
    }
    return run<u128>([](const u128& v) { return std::to_string(static_cast<std::uint64_t>(static_cast<boost::int128::uint128>(v).low)); });
}
