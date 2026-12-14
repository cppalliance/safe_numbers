// Standalone: is a surviving call to an error-attribute function a compile error on Clang when
// it is an invoke (noexcept caller, try block, live destructor) rather than a plain call?
#include <string>
void fail() __attribute__((error("boom")));
extern int g;
#if SN_CASE == 1
void plain() { if (g == 1) { fail(); } }
#elif SN_CASE == 2
void in_noexcept() noexcept { if (g == 1) { fail(); } }
#elif SN_CASE == 3
void in_try() { try { if (g == 1) { fail(); } } catch (...) { g = 2; } }
#elif SN_CASE == 4
void with_dtor(const char* p) { std::string s {p}; if (g == 1) { fail(); } g = static_cast<int>(s.size()); }
#endif
