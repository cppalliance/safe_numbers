// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-29 (S2): Boost.Int128's operator>> reads a whole token and puts back the characters it
// did not use, so a stream buffer that cannot back up that far sets badbit in valid input.
// Finding L02-F2-03 (upstream int128); reproducer review/verdicts/L02-F2-03/min.cpp (regular file
// with libc++, pipe with both libraries).
// Contract C.IO.IN.1: "1,2" reads as 1, then ',' , then 2, with no badbit, as it does for u64.
// The stream buffer below models a pipe: one character at a time and no putback area.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstddef>
#include <istream>
#include <streambuf>
#include <string>
#include <utility>

using namespace boost::safe_numbers;

// Delivers text one character at a time; only the last character read can be put back
class one_char_buf : public std::streambuf
{
public:

    explicit one_char_buf(std::string text) : text_ {std::move(text)} {}

protected:

    auto underflow() -> int_type override
    {
        if (pos_ >= text_.size())
        {
            return traits_type::eof();
        }

        ch_ = text_[pos_];
        ++pos_;
        setg(&ch_, &ch_, &ch_ + 1);
        return traits_type::to_int_type(ch_);
    }

private:

    std::string text_;
    std::size_t pos_ {};
    char ch_ {};
};

template <typename T>
void check(const T zero)
{
    one_char_buf buf {"1,2,3"};
    std::istream is {&buf};
    auto a {zero};
    auto b {zero};
    auto c {zero};
    char comma1 {};
    char comma2 {};

    is >> a >> comma1 >> b >> comma2 >> c;

    BOOST_TEST(!is.bad());
    BOOST_TEST(!is.fail());
    BOOST_TEST(a == T{1U});
    BOOST_TEST(b == T{2U});
    BOOST_TEST(c == T{3U});
}

int main()
{
    // Control: u64 goes through std::num_get, which never puts characters back
    check(u64{0U});

    check(u128{0U});
    check(i128{0});

    return boost::report_errors();
}
