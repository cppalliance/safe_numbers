// Probe: stream extraction corner cases for F2: strict types, exception masks, a streambuf with no putback area.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include "oracle/exit_probe.hpp"
#include <cstdio>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <typeinfo>

using namespace boost::safe_numbers;

// input-only streambuf with a single character get area and no putback beyond what the base gives
class one_char_buf : public std::streambuf
{
public:
    explicit one_char_buf(std::string s) : s_ {std::move(s)} {}

protected:
    int_type underflow() override
    {
        if (pos_ >= s_.size()) { return traits_type::eof(); }
        ch_ = s_[pos_++];
        setg(&ch_, &ch_, &ch_ + 1);
        return traits_type::to_int_type(ch_);
    }

private:
    std::string s_;
    std::size_t pos_ {0};
    char ch_ {};
};

template <typename T>
void strict_row(const char* name, const char* text)
{
    const auto r {sn::run_in_child([text] {
        std::istringstream is {text};
        T v {};
        try
        {
            is >> v;
            std::printf("no exception fail=%d", (int)is.fail());
        }
        catch (const std::domain_error& e)
        {
            std::printf("domain_error: %s", e.what());
        }
        catch (const std::exception& e)
        {
            std::printf("other exception: %s", e.what());
        }
    })};
    std::printf("%-14s >> \"%s\": %s | %s\n", name, text, r.describe().c_str(), r.out.c_str());
}

template <typename T, typename Show>
void mask_row(const char* name, const char* text, std::ios_base::iostate mask, const char* mname, Show show)
{
    std::istringstream is {text};
    is.exceptions(mask);
    T v {};
    std::string what {"none"};
    try
    {
        is >> v;
    }
    catch (const std::ios_base::failure&)
    {
        what = "ios_base::failure";
    }
    catch (const std::domain_error&)
    {
        what = "domain_error";
    }
    catch (const std::exception& e)
    {
        what = typeid(e).name();
    }
    std::printf("%-22s >> \"%s\" mask %-8s: exception %-18s rdstate fail=%d eof=%d bad=%d value=%s\n", name, text, mname, what.c_str(),
                (int)((is.rdstate() & std::ios_base::failbit) != 0), (int)((is.rdstate() & std::ios_base::eofbit) != 0), (int)((is.rdstate() & std::ios_base::badbit) != 0),
                show(v).c_str());
}

template <typename T, typename Show>
void unbuffered_row(const char* name, const char* text, Show show)
{
    one_char_buf sb {text};
    std::istream is {&sb};
    T a {};
    is >> a;
    const bool f1 {is.fail()};
    const bool b1 {is.bad()};
    char sep {'?'};
    is >> sep;
    T b {};
    is >> b;
    std::printf("%-8s unbuffered \"%s\": first=%s (fail=%d bad=%d) sep='%c' second=%s (fail=%d bad=%d)\n", name, text, show(a).c_str(), (int)f1, (int)b1, sep,
                show(b).c_str(), (int)is.fail(), (int)is.bad());
}

int main()
{
    std::printf("-- strict and saturating types: negative input must throw, never exit\n");
    strict_row<strict_u32>("strict_u32", "-5");
    strict_row<strict_u8>("strict_u8", "-5");
    strict_row<sat_u32>("sat_u32", "-5");
    strict_row<strict_u32>("strict_u32", "abc");
    strict_row<strict_u32>("strict_u32", "99999999999");
    strict_row<strict_i8>("strict_i8", "abc");
    strict_row<u128>("u128", "-5");

    const auto su32 = [](const u32& v) { return std::to_string(static_cast<std::uint32_t>(v)); };
    const auto sraw = [](const std::uint32_t& v) { return std::to_string(v); };
    const auto su128 = [](const u128& v) { return std::to_string(static_cast<std::uint64_t>(static_cast<boost::int128::uint128>(v).low)); };
    const auto si128 = [](const i128& v) { return std::to_string(static_cast<std::int64_t>(static_cast<boost::int128::int128>(v))); };
    const auto sb = [](const bounded_uint<10U, 20U>& v) { return std::to_string(static_cast<std::uint8_t>(v)); };

    std::printf("-- exception masks\n");
    mask_row<std::uint32_t>("uint32_t (builtin)", "abc", std::ios_base::failbit, "failbit", sraw);
    mask_row<u32>("u32", "abc", std::ios_base::failbit, "failbit", su32);
    mask_row<u128>("u128", "abc", std::ios_base::failbit, "failbit", su128);
    mask_row<std::uint32_t>("uint32_t (builtin)", "42", std::ios_base::eofbit, "eofbit", sraw);
    mask_row<u32>("u32", "42", std::ios_base::eofbit, "eofbit", su32);
    mask_row<u128>("u128", "42", std::ios_base::eofbit, "eofbit", su128);
    mask_row<i128>("i128", "42", std::ios_base::eofbit, "eofbit", si128);
    mask_row<std::uint32_t>("uint32_t (builtin)", "42 ", std::ios_base::eofbit, "eofbit", sraw);
    mask_row<u32>("u32", "42 ", std::ios_base::eofbit, "eofbit", su32);
    mask_row<u128>("u128", "42 ", std::ios_base::eofbit, "eofbit", su128);
    mask_row<std::uint32_t>("uint32_t (builtin)", "42abc", std::ios_base::badbit, "badbit", sraw);
    mask_row<u128>("u128", "42abc", std::ios_base::badbit, "badbit", su128);
    mask_row<std::uint32_t>("uint32_t (builtin)", "42abc", std::ios_base::eofbit, "eofbit", sraw);
    mask_row<u128>("u128", "42abc", std::ios_base::eofbit, "eofbit", su128);
    mask_row<u128>("u128", "42abc", std::ios_base::failbit, "failbit", su128);

    std::printf("-- streambuf with a one character get area\n");
    const auto sraw64 = [](const std::uint64_t& v) { return std::to_string(v); };
    const auto su64 = [](const u64& v) { return std::to_string(static_cast<std::uint64_t>(v)); };
    unbuffered_row<std::uint64_t>("uint64_t", "12,34", sraw64);
    unbuffered_row<u64>("u64", "12,34", su64);
    unbuffered_row<u128>("u128", "12,34", su128);
    unbuffered_row<i128>("i128", "12,34", si128);
    unbuffered_row<std::uint64_t>("uint64_t", "12;345678", sraw64);
    unbuffered_row<u128>("u128", "12;345678", su128);
    unbuffered_row<u128>("u128", "12 ,34", su128);
    unbuffered_row<u128>("u128", "12\n34", su128);
    return 0;
}
