#include <boost/int128.hpp>
#include <cstdio>
using boost::int128::uint128;
using boost::int128::int128;
void err() __attribute__((error("fired")));
#if V == 1
inline void check(uint128 d) { if (__builtin_constant_p(d != 0U)) { if (!(d != 0U)) { err(); } } }
int main() { check(uint128 {0U}); }
#elif V == 2
inline void check(uint128 d) { if (__builtin_constant_p(d == 0U)) { if (d == 0U) { err(); } } }
int main() { check(uint128 {0U}); }
#elif V == 3
inline void check(uint128 d) { if (__builtin_constant_p(d.low != 0U || d.high != 0U)) { if (!(d.low != 0U || d.high != 0U)) { err(); } } }
int main() { check(uint128 {0U}); }
#elif V == 4
inline void check(uint128 d) { if (__builtin_constant_p(d < 1U)) { if (d < 1U) { err(); } } }
int main() { check(uint128 {0U}); }
#elif V == 5
inline void check(uint128 d) { if (__builtin_constant_p(d != uint128 {0U})) { if (!(d != uint128 {0U})) { err(); } } }
int main() { check(uint128 {0U}); }
#elif V == 6
inline void check(int128 d) { if (__builtin_constant_p(d != int128 {0})) { if (!(d != int128 {0})) { err(); } } }
int main() { check(int128 {0}); }
#elif V == 7
inline void check(int128 d) { if (__builtin_constant_p(d)) { err(); } }
int main() { check(int128 {0}); }
#elif V == 8
inline void check(uint128 d) { const bool z {d == 0U}; if (__builtin_constant_p(z)) { if (z) { err(); } } }
int main() { check(uint128 {0U}); }
#endif
