#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <unordered_set>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::unordered_set<i128> s; s.insert(i128 {boost::int128::int128 {1}});
    return 0;
}
