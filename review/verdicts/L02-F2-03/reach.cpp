// L02-F2-03 reach check (validator): how ordinary does the input have to be?
//   reach cin        reads "value,value" pairs from std::cin (default sync_with_stdio)
//   reach rows FILE  reads rows "a,b,c\n" from a regular file with std::ifstream

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

using namespace boost::safe_numbers;

template <class T>
int read_cin()
{
    T a {};
    T b {};
    char comma {};
    std::cin >> a >> comma >> b;
    std::printf("std::cin: bad=%d fail=%d eof=%d\n", std::cin.bad() ? 1 : 0, std::cin.fail() ? 1 : 0, std::cin.eof() ? 1 : 0);
    return std::cin.fail() ? 1 : 0;
}

template <class T>
int read_rows(const char* path)
{
    std::ifstream in {path};
    T a {};
    T b {};
    T c {};
    char comma {};
    int rows {0};
    while (in >> a >> comma >> b >> comma >> c)
    {
        ++rows;
    }
    std::printf("rows read: %d, bad=%d fail=%d eof=%d\n", rows, in.bad() ? 1 : 0, in.fail() ? 1 : 0, in.eof() ? 1 : 0);
    return in.bad() ? 1 : 0;
}

int main(int argc, char** argv)
{
    if (argc >= 3 && std::strcmp(argv[1], "cin") == 0)
    {
        return std::strcmp(argv[2], "u128") == 0 ? read_cin<u128>() : read_cin<u64>();
    }
    if (argc >= 4 && std::strcmp(argv[1], "rows") == 0)
    {
        return std::strcmp(argv[2], "u128") == 0 ? read_rows<u128>(argv[3]) : read_rows<u64>(argv[3]);
    }
    return 2;
}
