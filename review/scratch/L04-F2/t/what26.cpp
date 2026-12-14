// C++26 probe: is what() of a library exception readable in constant evaluation?
#include <boost/safe_numbers.hpp>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>

using namespace boost::safe_numbers;

struct msg_t
{
    std::array<char, 128> s {};
    int kind {0}; // 0 none, 1 overflow, 2 underflow, 3 domain, 4 other
};

template <typename F>
constexpr auto capture(F f) -> msg_t
{
    msg_t m {};
    auto fill = [&m](const char* w)
    {
        std::size_t i {0};
        for (; w[i] != '\0' && i + 1 < m.s.size(); ++i)
        {
            m.s[i] = w[i];
        }
    };
    try
    {
        f();
    }
    catch (const std::overflow_error& e)
    {
        m.kind = 1;
        fill(e.what());
    }
    catch (const std::underflow_error& e)
    {
        m.kind = 2;
        fill(e.what());
    }
    catch (const std::domain_error& e)
    {
        m.kind = 3;
        fill(e.what());
    }
    catch (const std::exception& e)
    {
        m.kind = 4;
        fill(e.what());
    }
    return m;
}

constexpr auto c1 {capture([] { return u8 {255} + u8 {1}; })};
constexpr auto c2 {capture([] { return u8 {1} / u8 {0}; })};

int main()
{
    std::printf("%d %s\n", c1.kind, c1.s.data());
    std::printf("%d %s\n", c2.kind, c2.s.data());
}
