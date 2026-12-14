// Independent check of the expected values for L01-F1-02 with cpp_int only.
// No safe_numbers header: this confirms the numbers are negative (not representable)
// and that the values the library stored are the residues modulo 2^N.

#include <boost/multiprecision/cpp_int.hpp>
#include <cstdio>
#include <string>

using boost::multiprecision::cpp_int;

// Returns true when r is outside [0, 2^bits - 1] and r mod 2^bits equals the stored text
auto check(const char* text, const unsigned bits, const char* stored) -> bool
{
    const cpp_int r {text};
    const cpp_int modulus {cpp_int {1} << bits};
    const cpp_int residue {((r % modulus) + modulus) % modulus};
    const auto representable {r >= 0 && r < modulus};
    const auto matches {residue == cpp_int {stored}};
    std::printf("R = %s, N = %u: representable %d, R mod 2^N = %s, equals stored %s: %d\n",
                text, bits, static_cast<int>(representable), residue.str().c_str(), stored, static_cast<int>(matches));
    return !representable && matches;
}

int main()
{
    auto ok {true};
    ok = check("-5", 16U, "65531") && ok;
    ok = check("-5", 32U, "4294967291") && ok;
    ok = check("-5", 64U, "18446744073709551611") && ok;
    ok = check("-1", 64U, "18446744073709551615") && ok;
    ok = check("-4294967286", 32U, "10") && ok;

    // u8 path: 32-bit residue, then truncated to 8 bits
    const cpp_int r8 {(cpp_int {"4294967291"}) % 256};
    std::printf("(2^32 - 5) mod 256 = %s\n", r8.str().c_str());
    ok = (r8 == 251) && ok;

    std::printf("%s\n", ok ? "all expected values confirmed" : "MISMATCH");
    return ok ? 0 : 1;
}
