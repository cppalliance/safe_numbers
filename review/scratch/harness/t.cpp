#include <cstdio>
#include <climits>
int f(int a, int b) { return a + b; }
int main(int argc, char**) { volatile int x = INT_MAX; std::printf("%d\n", f(x, argc)); return 0; }
