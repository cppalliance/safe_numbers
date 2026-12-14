// Generic shl<P>/shr<P> on handler and strict operands: the call-site policy wins (C.POLICY.EQUIV.2).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class H, class X, class B>
int run(const char* name)
{
    int bad {0};
    const H a {sn::opaque(static_cast<B>(1))};
    const H big_count {sn::opaque(static_cast<B>(200))};
    const H top {sn::opaque(static_cast<B>(std::numeric_limits<B>::max()))};
    const H one {sn::opaque(static_cast<B>(1))};

    sn::reset_record();
    try
    {
        const auto r {shl<overflow_policy::throw_exception>(top, one)};
        std::printf("VIOLATION: %s shl<throw_exception>(handler MAX, 1) returned a value\n", name);
        ++bad;
        (void)r;
    }
    catch (const std::overflow_error&)
    {
    }
    try
    {
        const auto r {shr<overflow_policy::throw_exception>(a, big_count)};
        std::printf("VIOLATION: %s shr<throw_exception>(handler 1, 200) returned a value\n", name);
        ++bad;
        (void)r;
    }
    catch (const std::overflow_error&)
    {
    }
    const auto s {shl<overflow_policy::saturate>(top, one)};
    const auto c {shl<overflow_policy::checked>(top, one)};
    const auto o {shr<overflow_policy::overflow_tuple>(a, big_count)};
    if (s != top || c.has_value() || !o.second || sn::record().calls != 0)
    {
        std::printf("VIOLATION: %s generic shift on handler operands: calls %d\n", name, sn::record().calls);
        ++bad;
    }
    // strict operands with a throwing call-site policy must throw, not exit
    const auto res {sn::run_in_child([] {
        const X sa {sn::opaque(static_cast<B>(std::numeric_limits<B>::max()))};
        const X sb {sn::opaque(static_cast<B>(1))};
        try
        {
            const auto r {shl<overflow_policy::throw_exception>(sa, sb)};
            (void)r;
            std::printf("returned");
        }
        catch (const std::overflow_error&)
        {
            std::printf("threw");
        }
    })};
    if (res.how != sn::child_end::returned || res.out != "threw")
    {
        std::printf("VIOLATION: %s shl<throw_exception>(strict MAX, 1): child %s\n", name, res.describe().c_str());
        ++bad;
    }
    // handler operands with strict call-site policy must exit
    const auto res2 {sn::run_in_child([] {
        const H sa {sn::opaque(static_cast<B>(std::numeric_limits<B>::max()))};
        const H sb {sn::opaque(static_cast<B>(1))};
        const auto r {shl<overflow_policy::strict>(sa, sb)};
        (void)r;
        std::printf("returned");
    })};
    if (res2.how != sn::child_end::exited || res2.code != EXIT_FAILURE || !res2.out.empty())
    {
        std::printf("VIOLATION: %s shl<strict>(handler MAX, 1): child %s\n", name, res2.describe().c_str());
        ++bad;
    }
    return bad;
}

int main()
{
    using rh = sn::recording_handler;
    int bad {0};
    bad += run<basic_u8<rh>, strict_u8, std::uint8_t>("u8");
    bad += run<basic_u32<rh>, strict_u32, std::uint32_t>("u32");
    bad += run<basic_u64<rh>, strict_u64, std::uint64_t>("u64");
    std::printf("violations %d\n", bad);
    return bad == 0 ? 0 : 1;
}
