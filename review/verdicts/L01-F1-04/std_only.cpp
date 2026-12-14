// Validator check for L01-F1-04: the same fill-from-the-back pattern with no Boost at all.
// N digits into char buffer[N] leaves end one element before the array ([expr.add]/4).

constexpr auto fill(const int digits) -> int
{
    char buffer[8] {};
    const char* buffer_end {buffer + 8};
    char* end {buffer + 8 - 1};

    for (auto i {0}; i < digits; ++i)
    {
        *end-- = '1';
    }

    return static_cast<int>(buffer_end - end - 1);
}

static_assert(fill(7) == 7);

#ifndef CONTROL_ONLY
static_assert(fill(8) == 8);
#endif

int main()
{
    return 0;
}
