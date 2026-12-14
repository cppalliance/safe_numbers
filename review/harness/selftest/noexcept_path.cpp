// gcc-noexcept witness: a library throw (here a narrowing conversion, which compiles without
// exceptions) must reach oracle/noexcept_support.cpp, print "EXCEPTION: ..." and abort, and
// exit_probe.hpp must report it as a signal with the exception type.

#include <boost/safe_numbers.hpp>
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <csignal>
#include <cstdio>

using namespace boost::safe_numbers;

int main()
{
    const auto r {sn::run_in_child(
        []
        {
            const u16 v {sn::opaque(std::uint16_t {300})};
            std::printf("returned %d\n", static_cast<int>(static_cast<std::uint8_t>(v)));
        })};
    const auto ok {r.how == sn::child_end::signaled && r.sig == SIGABRT && r.exception_type() == "std::domain_error" &&
                   r.out.rfind("EXCEPTION: ", 0) == 0 && r.out.find("returned") == std::string::npos};
    std::printf("CHECK noexcept-throw-reported: %s %s\n", ok ? "ok" : "FAIL", r.describe().c_str());
    std::printf("SELFTEST-NOEXCEPT: %d failure(s)\n", ok ? 0 : 1);
    return ok ? 0 : 1;
}
