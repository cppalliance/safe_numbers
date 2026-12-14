// L06-F1-01 probe: is the type PROBE_T usable as a non-type template argument at all?
// No bounded template is involved, so a rejection here is a property of the type itself.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <cstdint>

using namespace boost::safe_numbers;

template <auto V>
struct nttp_probe
{
};

using probed = nttp_probe<PROBE_T{}>;

int main()
{
    return sizeof(probed) > 0U ? 0 : 1;
}
