// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Loads, stores, and the other lane-level interfaces of simd::vec: lane order,
// zero fill of partial loads, raw lane interop, select, min, max, clamp, and reductions

// GCC 16's <simd> returns 32-byte vectors from internal helpers when AVX is not enabled,
// which -Wpsabi reports at the end of the translation unit even for plain std::simd code
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic ignored "-Wpsabi"
#endif

#include <boost/safe_numbers/simd.hpp>
#include <boost/core/lightweight_test.hpp>

#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

using namespace boost::safe_numbers;

template <typename T, int N>
void test_load_store()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    std::array<T, static_cast<std::size_t>(N) + 3U> data {};
    for (std::size_t i {}; i < data.size(); ++i)
    {
        data[i] = T{static_cast<basis_type>(i * 3U + 1U)};
    }

    // Range, iterator, and span forms all read lanes in order
    const auto from_range {simd::unchecked_load<V>(data)};
    const auto from_iterator {simd::unchecked_load<V>(data.begin() + 1, N)};
    const auto from_span {simd::unchecked_load<V>(std::span<const T>{data})};
    const auto from_vector {simd::unchecked_load<V>(std::vector<T>(data.begin(), data.end()))};

    for (int i {}; i < N; ++i)
    {
        const auto index {static_cast<std::size_t>(i)};
        BOOST_TEST(from_range[i] == data[index]);
        BOOST_TEST(from_iterator[i] == data[index + 1U]);
        BOOST_TEST(from_span[i] == data[index]);
        BOOST_TEST(from_vector[i] == data[index]);
    }

    // Partial loads read min(size, N) elements and zero fill the rest
    for (int count {}; count <= N + 1; ++count)
    {
        const auto partial {simd::partial_load<V>(std::span<const T>{data.data(), static_cast<std::size_t>(count)})};
        const auto partial_iterator {simd::partial_load<V>(data.begin(), count)};
        for (int i {}; i < N; ++i)
        {
            const auto expected {i < count ? data[static_cast<std::size_t>(i)] : T{static_cast<basis_type>(0U)}};
            BOOST_TEST(partial[i] == expected);
            BOOST_TEST(partial_iterator[i] == expected);
        }
    }

    BOOST_TEST(all_of(simd::partial_load<V>(data.begin(), -1) == V{}));

    // Stores write lanes in order; partial stores write min(size, N) lanes
    std::array<T, static_cast<std::size_t>(N) + 2U> out {};
    simd::unchecked_store(from_range, out);
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST(out[static_cast<std::size_t>(i)] == data[static_cast<std::size_t>(i)]);
    }
    BOOST_TEST(out[static_cast<std::size_t>(N)] == T{static_cast<basis_type>(0U)});

    std::array<T, static_cast<std::size_t>(N) + 2U> out_iterator {};
    simd::unchecked_store(from_range, out_iterator.begin() + 1, N);
    BOOST_TEST(out_iterator[0] == T{static_cast<basis_type>(0U)});
    BOOST_TEST(out_iterator[1] == data[0]);

    for (int count {}; count <= N + 1; ++count)
    {
        std::array<T, static_cast<std::size_t>(N) + 2U> partial_out {};
        simd::partial_store(from_range, std::span<T>{partial_out.data(), static_cast<std::size_t>(count)});

        std::array<T, static_cast<std::size_t>(N) + 2U> partial_out_iterator {};
        simd::partial_store(from_range, partial_out_iterator.begin(), count);

        for (int i {}; i < N + 2; ++i)
        {
            const auto index {static_cast<std::size_t>(i)};
            const auto expected {i < count && i < N ? data[index] : T{static_cast<basis_type>(0U)}};
            BOOST_TEST(partial_out[index] == expected);
            BOOST_TEST(partial_out_iterator[index] == expected);
        }
    }
}

template <typename T, int N>
void test_construction()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    static_assert(std::is_same_v<typename V::value_type, T>);
    static_assert(std::is_same_v<typename V::basis_type, basis_type>);
    static_assert(V::size() == N);
    static_assert(V::size == N);
    static_assert(detail::policy_equals<V::error_policy>(overflow_policy::throw_exception) ==
                  detail::policy_equals<T::error_policy>(overflow_policy::throw_exception));

    // Value initialization is zero in every lane
    const V zero {};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST(zero[i] == T{static_cast<basis_type>(0U)});
    }

    // Broadcast and generator
    const V broadcast {T{static_cast<basis_type>(7U)}};
    const V generated {[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) + 10)}; }};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST(broadcast[i] == T{static_cast<basis_type>(7U)});
        BOOST_TEST(generated[i] == T{static_cast<basis_type>(i + 10)});
    }

    // Raw lane interop through std::array on every backend
    std::array<basis_type, static_cast<std::size_t>(N)> raw {};
    for (std::size_t i {}; i < raw.size(); ++i)
    {
        raw[i] = static_cast<basis_type>(i + 100U);
    }

    using raw_array = std::array<basis_type, static_cast<std::size_t>(N)>;
    const V from_raw {raw};
    BOOST_TEST(static_cast<raw_array>(from_raw) == raw);
    BOOST_TEST(all_of(from_raw == generated + V{T{static_cast<basis_type>(90U)}}));

    #ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD

    // And through std::simd::vec when the standard backend is in use
    using std_vec = std::simd::vec<basis_type, N>;
    const auto std_lanes {static_cast<std_vec>(from_raw)};
    BOOST_TEST(all_of(V{std_lanes} == from_raw));

    #endif
}

template <typename T, int N>
void test_lane_algorithms()
{
    using basis_type = typename T::basis_type;
    using V = simd::vec<T, N>;

    constexpr auto max {std::numeric_limits<basis_type>::max()};
    const V ascending {[](const auto i) { return T{static_cast<basis_type>(static_cast<int>(i) + 1)}; }};
    const V descending {[](const auto i) { return T{static_cast<basis_type>(N - static_cast<int>(i))}; }};

    // Comparisons, including the broadcast forms
    const auto less {ascending < descending};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST_EQ(less[i], i + 1 < N - i);
        BOOST_TEST_EQ((ascending <= descending)[i], i + 1 <= N - i);
        BOOST_TEST_EQ((ascending > descending)[i], i + 1 > N - i);
        BOOST_TEST_EQ((ascending >= descending)[i], i + 1 >= N - i);
        BOOST_TEST_EQ((ascending == descending)[i], i + 1 == N - i);
        BOOST_TEST_EQ((ascending != descending)[i], i + 1 != N - i);
    }

    const auto one {T{static_cast<basis_type>(1U)}};
    BOOST_TEST((ascending == one)[0]);
    BOOST_TEST((one == ascending)[0]);
    BOOST_TEST(none_of(ascending < one));
    BOOST_TEST(all_of(one <= ascending));
    BOOST_TEST_EQ(reduce_count(ascending > one), N - 1);
    BOOST_TEST(any_of(ascending != one) == (N > 1));

    if constexpr (N > 1)
    {
        BOOST_TEST_EQ(reduce_min_index(ascending > one), 1);
        BOOST_TEST_EQ(reduce_max_index(ascending > one), N - 1);
    }

    // select, min, max, and clamp lane by lane
    const auto picked {select(less, ascending, descending)};
    const auto low {simd::min(ascending, descending)};
    const auto high {simd::max(ascending, descending)};
    const auto clamped {simd::clamp(ascending, V{T{static_cast<basis_type>(2U)}}, V{T{static_cast<basis_type>(3U)}})};
    for (int i {}; i < N; ++i)
    {
        BOOST_TEST(picked[i] == (less[i] ? ascending[i] : descending[i]));
        BOOST_TEST(low[i] == (ascending[i] < descending[i] ? ascending[i] : descending[i]));
        BOOST_TEST(high[i] == (ascending[i] < descending[i] ? descending[i] : ascending[i]));
        BOOST_TEST(clamped[i] == T{static_cast<basis_type>(i + 1 < 2 ? 2 : (i + 1 > 3 ? 3 : i + 1))});
    }

    // Reductions fold left in lane order with the element's operation. The sum of 1 ... N
    // fits u8 up to 16 lanes, and wider native vectors (AVX2, AVX-512) have more.
    if constexpr (N <= 16)
    {
        BOOST_TEST(simd::reduce(ascending) == T{static_cast<basis_type>(N * (N + 1) / 2)});
    }
    if constexpr (N <= 5)
    {
        // N! fits every lane type
        constexpr auto factorial {[] { int f {1}; for (int i {2}; i <= N; ++i) { f *= i; } return f; }()};
        BOOST_TEST(simd::reduce(ascending, [](const T x, const T y) { return x * y; }) == T{static_cast<basis_type>(factorial)});
    }
    BOOST_TEST(simd::reduce_min(descending) == one);
    BOOST_TEST(simd::reduce_max(descending) == T{static_cast<basis_type>(N)});

    // A sum that overflows throws as the scalar loop does, and saturates under saturate
    const V big {T{max}};
    if constexpr (N > 1 && detail::policy_equals<T::error_policy>(overflow_policy::throw_exception))
    {
        BOOST_TEST_THROWS(static_cast<void>(simd::reduce(big)), std::overflow_error);

        using S = detail::unsigned_integer_basis<basis_type, overflow_policy::saturate>;
        BOOST_TEST(simd::reduce(simd::vec<S, N>{big}) == S{max});
    }
    else if constexpr (N == 1)
    {
        BOOST_TEST(simd::reduce(big) == T{max});
    }

    // Bitwise operators
    const auto all_ones {~V{}};
    BOOST_TEST(all_of(all_ones == V{T{max}}));
    BOOST_TEST(all_of((ascending & all_ones) == ascending));
    BOOST_TEST(all_of((ascending | V{}) == ascending));
    BOOST_TEST(all_of((ascending ^ ascending) == V{}));
    BOOST_TEST(all_of(+ascending == ascending));

    // Widening returns exact results in lanes twice as wide
    if constexpr (sizeof(basis_type) < sizeof(std::uint64_t))
    {
        const auto wide_sum {simd::widening_add(big, big)};
        const auto wide_product {simd::widening_mul(big, big)};
        using wide_basis = typename decltype(wide_sum)::basis_type;
        static_assert(sizeof(wide_basis) == 2U * sizeof(basis_type));

        BOOST_TEST(wide_sum[0] == decltype(wide_sum[0]){static_cast<wide_basis>(static_cast<wide_basis>(max) * 2U)});
        BOOST_TEST(wide_product[0] == decltype(wide_product[0]){static_cast<wide_basis>(static_cast<wide_basis>(max) * max)});
        BOOST_TEST(all_of(simd::add<overflow_policy::widen>(big, big) == wide_sum));
        BOOST_TEST(all_of(simd::mul<overflow_policy::widen>(big, big) == wide_product));
    }
}

template <typename T, int N>
void test_all()
{
    test_load_store<T, N>();
    test_construction<T, N>();
    test_lane_algorithms<T, N>();
}

template <typename T>
void test_widths()
{
    test_all<T, 1>();
    test_all<T, 3>();
    test_all<T, 4>();
    test_all<T, simd::vec<T>::size()>();
    test_all<T, 8>();
}

int main()
{
    test_widths<u8>();
    test_widths<u16>();
    test_widths<u32>();
    test_widths<u64>();
    test_widths<sat_u32>();

    // Every lane of a narrowing conversion is checked
    const simd::vec<u32, 4> wide {[](const auto i) { return u32{static_cast<std::uint32_t>(static_cast<int>(i) * 100)}; }};
    BOOST_TEST_THROWS(static_cast<void>(simd::vec<u8, 4>{wide}), std::domain_error);
    BOOST_TEST(all_of(simd::vec<u16, 4>{wide} == simd::vec<u16, 4>{[](const auto i) { return u16{static_cast<std::uint16_t>(static_cast<int>(i) * 100)}; }}));

    return boost::report_errors();
}
