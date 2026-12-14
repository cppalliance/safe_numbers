// Scouting: argument forms accepted by from_*_bytes (C.CONV.BYTES.3).
#include <boost/safe_numbers.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
using namespace boost::safe_numbers;

int main()
{
    const u32 x {0x01020304U};
    std::array<std::byte, 4> buf {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    const std::array<std::byte, 4> cbuf {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    std::vector<std::byte> vec {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    std::byte raw[4] {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    int r {0};
#if CASE == 0 // control: example form, span<const byte, 4>{const array}
    r = from_be_bytes<u32>(std::span<const std::byte, 4> {cbuf}) == x ? 0 : 1;
#elif CASE == 1 // contract form: from_be_bytes<u32>(to_be_bytes(x))
    r = from_be_bytes<u32>(to_be_bytes(x)) == x ? 0 : 1;
#elif CASE == 2 // std::array lvalue
    r = from_be_bytes<u32>(cbuf) == x ? 0 : 1;
#elif CASE == 3 // std::span{mutable array}: span<std::byte, 4>
    r = from_be_bytes<u32>(std::span {buf}) == x ? 0 : 1;
#elif CASE == 4 // std::span<std::byte> (dynamic extent, mutable bytes)
    const std::span<std::byte> s {vec};
    r = from_be_bytes<u32>(s) == x ? 0 : 1;
#elif CASE == 5 // std::span<const std::byte> (dynamic extent, const bytes)
    const std::span<const std::byte> s {vec};
    r = from_be_bytes<u32>(s) == x ? 0 : 1;
#elif CASE == 6 // std::vector<std::byte>
    r = from_be_bytes<u32>(vec) == x ? 0 : 1;
#elif CASE == 7 // C array
    r = from_be_bytes<u32>(raw) == x ? 0 : 1;
#elif CASE == 8 // std::span{const array}: span<const std::byte, 4>
    r = from_be_bytes<u32>(std::span {cbuf}) == x ? 0 : 1;
#elif CASE == 9 // explicit N: from_be_bytes<u32, 4>(mutable array)
    r = from_be_bytes<u32, 4>(buf) == x ? 0 : 1;
#elif CASE == 10 // std::as_bytes(std::span{buf})
    r = from_be_bytes<u32>(std::as_bytes(std::span {buf})) == x ? 0 : 1;
#elif CASE == 11 // std::span{to_be_bytes(x)} (rvalue array)
    r = from_be_bytes<u32>(std::span {to_be_bytes(x)}) == x ? 0 : 1;
#elif CASE == 12 // subspan with fixed count: s.first<4>() on span<std::byte>
    const std::span<std::byte> s {vec};
    r = from_be_bytes<u32>(s.first<4>()) == x ? 0 : 1;
#elif CASE == 13 // subspan of const dynamic: s.first<4>() on span<const std::byte>
    const std::span<const std::byte> s {vec};
    r = from_be_bytes<u32>(s.first<4>()) == x ? 0 : 1;
#elif CASE == 14 // from_le_bytes mutable fixed span
    r = from_le_bytes<u32>(std::span {buf}) == byteswap(x) ? 0 : 1;
#elif CASE == 15 // from_ne_bytes mutable dynamic span
    const std::span<std::byte> s {vec};
    r = from_ne_bytes<u32>(s) == byteswap(x) ? 0 : 1;
#elif CASE == 16 // constexpr round trip through span of a constexpr array
    static constexpr auto bytes {to_be_bytes(u32 {0x01020304U})};
    static_assert(from_be_bytes<u32>(std::span<const std::byte, 4> {bytes}) == u32 {0x01020304U});
#endif
    return r;
}
