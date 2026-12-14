#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include <climits>
#include "oracle/opaque.hpp"
using namespace boost::safe_numbers;
int main()
{
    int bad {0};
    const auto mx {sn::opaque(std::int32_t {INT32_MAX})};
    const auto mn {sn::opaque(std::int32_t {INT32_MIN})};
    try { (void)(i32 {mx} + i32 {1}); ++bad; } catch (const std::overflow_error& e) { std::printf("%s\n", e.what()); } catch (...) { ++bad; }
    try { (void)(i32 {mn} - i32 {1}); ++bad; } catch (const std::underflow_error& e) { std::printf("%s\n", e.what()); } catch (...) { ++bad; }
    try { (void)(i32 {mn} / i32 {0}); ++bad; } catch (const std::domain_error& e) { std::printf("%s\n", e.what()); } catch (...) { ++bad; }
    try { (void)(-i32 {mn}); ++bad; } catch (const std::domain_error& e) { std::printf("%s\n", e.what()); } catch (...) { ++bad; }
    try { (void)(sat_i32 {mn} % sat_i32 {0}); ++bad; } catch (const std::domain_error& e) { std::printf("%s\n", e.what()); } catch (...) { ++bad; }
    std::printf("bad=%d\n", bad);
    return bad;
}
