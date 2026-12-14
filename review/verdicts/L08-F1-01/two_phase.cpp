// L08-F1-01 validator: the shape of signed_ops.hpp:62-79 on the std::simd backend.
// A never-instantiated function template names an undeclared, non-dependent identifier.

template <typename M>
constexpr auto pack(const typename M::lanes_type& lanes) noexcept
{
    return M {undeclared_tag, lanes};
}

int main()
{
    return 0;
}
