// Linked into every gcc-noexcept build by sn-cxx.
// With -fno-exceptions Boost.ThrowException calls these user-supplied overloads.
// They print "EXCEPTION: <what>" and "EXCEPTION-TYPE: <type>" on stdout, then abort().

#include <boost/throw_exception.hpp>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <typeinfo>

namespace
{

// Names the standard exception types the library throws; falls back to typeid.
const char* sn_type_name(const std::exception& e)
{
    if (dynamic_cast<const std::overflow_error*>(&e) != nullptr)
    {
        return "std::overflow_error";
    }
    if (dynamic_cast<const std::underflow_error*>(&e) != nullptr)
    {
        return "std::underflow_error";
    }
    if (dynamic_cast<const std::range_error*>(&e) != nullptr)
    {
        return "std::range_error";
    }
    if (dynamic_cast<const std::domain_error*>(&e) != nullptr)
    {
        return "std::domain_error";
    }
    if (dynamic_cast<const std::invalid_argument*>(&e) != nullptr)
    {
        return "std::invalid_argument";
    }
    if (dynamic_cast<const std::out_of_range*>(&e) != nullptr)
    {
        return "std::out_of_range";
    }
    return typeid(e).name();
}

[[noreturn]] void sn_report(const std::exception& e)
{
    std::printf("EXCEPTION: %s\nEXCEPTION-TYPE: %s\n", e.what(), sn_type_name(e));
    std::fflush(stdout);
    std::abort();
}

} // namespace

namespace boost
{

void throw_exception(const std::exception& e)
{
    sn_report(e);
}

void throw_exception(const std::exception& e, const boost::source_location&)
{
    sn_report(e);
}

} // namespace boost
