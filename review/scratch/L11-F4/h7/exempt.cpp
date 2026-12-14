#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string_view>
using namespace boost::safe_numbers;
struct wrap_handler { template <class T> constexpr T on_error(error_kind, T v, std::string_view) const noexcept { return v; } };
static unsigned long long g_sink {0};
template <class T> [[gnu::noinline]] void sink(const T&) { ++g_sink; }
[[gnu::noinline]] void fn_1() { sink(saturating_add(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_2() { sink(saturating_sub(u8{static_cast<std::uint8_t>(0)}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_3() { sink(saturating_mul(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(2)})); }
[[gnu::noinline]] void fn_4() { sink(saturating_shl(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_5() { sink(saturating_shr(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_6() { sink(overflowing_add(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_7() { sink(overflowing_sub(u8{static_cast<std::uint8_t>(0)}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_8() { sink(overflowing_mul(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(2)})); }
[[gnu::noinline]] void fn_9() { sink(overflowing_shl(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_10() { sink(overflowing_shr(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_11() { sink(checked_add(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_12() { sink(checked_sub(u8{static_cast<std::uint8_t>(0)}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_13() { sink(checked_mul(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(2)})); }
[[gnu::noinline]] void fn_14() { sink(checked_div(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(0)})); }
[[gnu::noinline]] void fn_15() { sink(checked_mod(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(0)})); }
[[gnu::noinline]] void fn_16() { sink(checked_shl(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_17() { sink(checked_shr(u8{static_cast<std::uint8_t>(1)}, u8{static_cast<std::uint8_t>(8)})); }
[[gnu::noinline]] void fn_18() { sink(widening_add(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(1)})); }
[[gnu::noinline]] void fn_19() { sink(widening_mul(u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())}, u8{static_cast<std::uint8_t>(2)})); }
[[gnu::noinline]] void fn_20() { sink(sat_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} + sat_u8{static_cast<std::uint8_t>(1)}); }
[[gnu::noinline]] void fn_21() { sink(sat_u8{static_cast<std::uint8_t>(0)} - sat_u8{static_cast<std::uint8_t>(1)}); }
[[gnu::noinline]] void fn_22() { sink(sat_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} * sat_u8{static_cast<std::uint8_t>(2)}); }
[[gnu::noinline]] void fn_23() { sink(sat_u8{static_cast<std::uint8_t>(1)} << sat_u8{static_cast<std::uint8_t>(8)}); }
[[gnu::noinline]] void fn_24() { sink(sat_u8{static_cast<std::uint8_t>(1)} >> sat_u8{static_cast<std::uint8_t>(8)}); }
using h_u8 = basic_u8<wrap_handler>;
[[gnu::noinline]] void fn_25() { sink(h_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} + h_u8{static_cast<std::uint8_t>(1)}); }
[[gnu::noinline]] void fn_26() { sink(h_u8{static_cast<std::uint8_t>(0)} - h_u8{static_cast<std::uint8_t>(1)}); }
[[gnu::noinline]] void fn_27() { sink(h_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} * h_u8{static_cast<std::uint8_t>(2)}); }
[[gnu::noinline]] void fn_28() { sink(h_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} / h_u8{static_cast<std::uint8_t>(0)}); }
[[gnu::noinline]] void fn_29() { sink(h_u8{static_cast<std::uint8_t>(std::numeric_limits<std::uint8_t>::max())} % h_u8{static_cast<std::uint8_t>(0)}); }
[[gnu::noinline]] void fn_30() { sink(h_u8{static_cast<std::uint8_t>(1)} << h_u8{static_cast<std::uint8_t>(8)}); }
[[gnu::noinline]] void fn_31() { sink(h_u8{static_cast<std::uint8_t>(1)} >> h_u8{static_cast<std::uint8_t>(8)}); }
[[gnu::noinline]] void fn_32() { sink(saturating_add(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_33() { sink(saturating_sub(u16{static_cast<std::uint16_t>(0)}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_34() { sink(saturating_mul(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(2)})); }
[[gnu::noinline]] void fn_35() { sink(saturating_shl(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_36() { sink(saturating_shr(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_37() { sink(overflowing_add(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_38() { sink(overflowing_sub(u16{static_cast<std::uint16_t>(0)}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_39() { sink(overflowing_mul(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(2)})); }
[[gnu::noinline]] void fn_40() { sink(overflowing_shl(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_41() { sink(overflowing_shr(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_42() { sink(checked_add(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_43() { sink(checked_sub(u16{static_cast<std::uint16_t>(0)}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_44() { sink(checked_mul(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(2)})); }
[[gnu::noinline]] void fn_45() { sink(checked_div(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(0)})); }
[[gnu::noinline]] void fn_46() { sink(checked_mod(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(0)})); }
[[gnu::noinline]] void fn_47() { sink(checked_shl(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_48() { sink(checked_shr(u16{static_cast<std::uint16_t>(1)}, u16{static_cast<std::uint16_t>(16)})); }
[[gnu::noinline]] void fn_49() { sink(widening_add(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(1)})); }
[[gnu::noinline]] void fn_50() { sink(widening_mul(u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())}, u16{static_cast<std::uint16_t>(2)})); }
[[gnu::noinline]] void fn_51() { sink(sat_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} + sat_u16{static_cast<std::uint16_t>(1)}); }
[[gnu::noinline]] void fn_52() { sink(sat_u16{static_cast<std::uint16_t>(0)} - sat_u16{static_cast<std::uint16_t>(1)}); }
[[gnu::noinline]] void fn_53() { sink(sat_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} * sat_u16{static_cast<std::uint16_t>(2)}); }
[[gnu::noinline]] void fn_54() { sink(sat_u16{static_cast<std::uint16_t>(1)} << sat_u16{static_cast<std::uint16_t>(16)}); }
[[gnu::noinline]] void fn_55() { sink(sat_u16{static_cast<std::uint16_t>(1)} >> sat_u16{static_cast<std::uint16_t>(16)}); }
using h_u16 = basic_u16<wrap_handler>;
[[gnu::noinline]] void fn_56() { sink(h_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} + h_u16{static_cast<std::uint16_t>(1)}); }
[[gnu::noinline]] void fn_57() { sink(h_u16{static_cast<std::uint16_t>(0)} - h_u16{static_cast<std::uint16_t>(1)}); }
[[gnu::noinline]] void fn_58() { sink(h_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} * h_u16{static_cast<std::uint16_t>(2)}); }
[[gnu::noinline]] void fn_59() { sink(h_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} / h_u16{static_cast<std::uint16_t>(0)}); }
[[gnu::noinline]] void fn_60() { sink(h_u16{static_cast<std::uint16_t>(std::numeric_limits<std::uint16_t>::max())} % h_u16{static_cast<std::uint16_t>(0)}); }
[[gnu::noinline]] void fn_61() { sink(h_u16{static_cast<std::uint16_t>(1)} << h_u16{static_cast<std::uint16_t>(16)}); }
[[gnu::noinline]] void fn_62() { sink(h_u16{static_cast<std::uint16_t>(1)} >> h_u16{static_cast<std::uint16_t>(16)}); }
[[gnu::noinline]] void fn_63() { sink(saturating_add(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_64() { sink(saturating_sub(u32{static_cast<std::uint32_t>(0)}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_65() { sink(saturating_mul(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(2)})); }
[[gnu::noinline]] void fn_66() { sink(saturating_shl(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_67() { sink(saturating_shr(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_68() { sink(overflowing_add(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_69() { sink(overflowing_sub(u32{static_cast<std::uint32_t>(0)}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_70() { sink(overflowing_mul(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(2)})); }
[[gnu::noinline]] void fn_71() { sink(overflowing_shl(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_72() { sink(overflowing_shr(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_73() { sink(checked_add(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_74() { sink(checked_sub(u32{static_cast<std::uint32_t>(0)}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_75() { sink(checked_mul(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(2)})); }
[[gnu::noinline]] void fn_76() { sink(checked_div(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(0)})); }
[[gnu::noinline]] void fn_77() { sink(checked_mod(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(0)})); }
[[gnu::noinline]] void fn_78() { sink(checked_shl(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_79() { sink(checked_shr(u32{static_cast<std::uint32_t>(1)}, u32{static_cast<std::uint32_t>(32)})); }
[[gnu::noinline]] void fn_80() { sink(widening_add(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(1)})); }
[[gnu::noinline]] void fn_81() { sink(widening_mul(u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())}, u32{static_cast<std::uint32_t>(2)})); }
[[gnu::noinline]] void fn_82() { sink(sat_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} + sat_u32{static_cast<std::uint32_t>(1)}); }
[[gnu::noinline]] void fn_83() { sink(sat_u32{static_cast<std::uint32_t>(0)} - sat_u32{static_cast<std::uint32_t>(1)}); }
[[gnu::noinline]] void fn_84() { sink(sat_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} * sat_u32{static_cast<std::uint32_t>(2)}); }
[[gnu::noinline]] void fn_85() { sink(sat_u32{static_cast<std::uint32_t>(1)} << sat_u32{static_cast<std::uint32_t>(32)}); }
[[gnu::noinline]] void fn_86() { sink(sat_u32{static_cast<std::uint32_t>(1)} >> sat_u32{static_cast<std::uint32_t>(32)}); }
using h_u32 = basic_u32<wrap_handler>;
[[gnu::noinline]] void fn_87() { sink(h_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} + h_u32{static_cast<std::uint32_t>(1)}); }
[[gnu::noinline]] void fn_88() { sink(h_u32{static_cast<std::uint32_t>(0)} - h_u32{static_cast<std::uint32_t>(1)}); }
[[gnu::noinline]] void fn_89() { sink(h_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} * h_u32{static_cast<std::uint32_t>(2)}); }
[[gnu::noinline]] void fn_90() { sink(h_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} / h_u32{static_cast<std::uint32_t>(0)}); }
[[gnu::noinline]] void fn_91() { sink(h_u32{static_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max())} % h_u32{static_cast<std::uint32_t>(0)}); }
[[gnu::noinline]] void fn_92() { sink(h_u32{static_cast<std::uint32_t>(1)} << h_u32{static_cast<std::uint32_t>(32)}); }
[[gnu::noinline]] void fn_93() { sink(h_u32{static_cast<std::uint32_t>(1)} >> h_u32{static_cast<std::uint32_t>(32)}); }
[[gnu::noinline]] void fn_94() { sink(saturating_add(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_95() { sink(saturating_sub(u64{static_cast<std::uint64_t>(0)}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_96() { sink(saturating_mul(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(2)})); }
[[gnu::noinline]] void fn_97() { sink(saturating_shl(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_98() { sink(saturating_shr(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_99() { sink(overflowing_add(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_100() { sink(overflowing_sub(u64{static_cast<std::uint64_t>(0)}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_101() { sink(overflowing_mul(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(2)})); }
[[gnu::noinline]] void fn_102() { sink(overflowing_shl(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_103() { sink(overflowing_shr(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_104() { sink(checked_add(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_105() { sink(checked_sub(u64{static_cast<std::uint64_t>(0)}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_106() { sink(checked_mul(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(2)})); }
[[gnu::noinline]] void fn_107() { sink(checked_div(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(0)})); }
[[gnu::noinline]] void fn_108() { sink(checked_mod(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(0)})); }
[[gnu::noinline]] void fn_109() { sink(checked_shl(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_110() { sink(checked_shr(u64{static_cast<std::uint64_t>(1)}, u64{static_cast<std::uint64_t>(64)})); }
[[gnu::noinline]] void fn_111() { sink(widening_add(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(1)})); }
[[gnu::noinline]] void fn_112() { sink(widening_mul(u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())}, u64{static_cast<std::uint64_t>(2)})); }
[[gnu::noinline]] void fn_113() { sink(sat_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} + sat_u64{static_cast<std::uint64_t>(1)}); }
[[gnu::noinline]] void fn_114() { sink(sat_u64{static_cast<std::uint64_t>(0)} - sat_u64{static_cast<std::uint64_t>(1)}); }
[[gnu::noinline]] void fn_115() { sink(sat_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} * sat_u64{static_cast<std::uint64_t>(2)}); }
[[gnu::noinline]] void fn_116() { sink(sat_u64{static_cast<std::uint64_t>(1)} << sat_u64{static_cast<std::uint64_t>(64)}); }
[[gnu::noinline]] void fn_117() { sink(sat_u64{static_cast<std::uint64_t>(1)} >> sat_u64{static_cast<std::uint64_t>(64)}); }
using h_u64 = basic_u64<wrap_handler>;
[[gnu::noinline]] void fn_118() { sink(h_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} + h_u64{static_cast<std::uint64_t>(1)}); }
[[gnu::noinline]] void fn_119() { sink(h_u64{static_cast<std::uint64_t>(0)} - h_u64{static_cast<std::uint64_t>(1)}); }
[[gnu::noinline]] void fn_120() { sink(h_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} * h_u64{static_cast<std::uint64_t>(2)}); }
[[gnu::noinline]] void fn_121() { sink(h_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} / h_u64{static_cast<std::uint64_t>(0)}); }
[[gnu::noinline]] void fn_122() { sink(h_u64{static_cast<std::uint64_t>(std::numeric_limits<std::uint64_t>::max())} % h_u64{static_cast<std::uint64_t>(0)}); }
[[gnu::noinline]] void fn_123() { sink(h_u64{static_cast<std::uint64_t>(1)} << h_u64{static_cast<std::uint64_t>(64)}); }
[[gnu::noinline]] void fn_124() { sink(h_u64{static_cast<std::uint64_t>(1)} >> h_u64{static_cast<std::uint64_t>(64)}); }
[[gnu::noinline]] void fn_125() { sink(saturating_add(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_126() { sink(saturating_sub(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_127() { sink(saturating_mul(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(2)})); }
[[gnu::noinline]] void fn_128() { sink(saturating_div(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_129() { sink(saturating_mod(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_130() { sink(overflowing_add(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_131() { sink(overflowing_sub(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_132() { sink(overflowing_mul(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(2)})); }
[[gnu::noinline]] void fn_133() { sink(overflowing_div(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_134() { sink(overflowing_mod(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_135() { sink(checked_add(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_136() { sink(checked_sub(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(1)})); }
[[gnu::noinline]] void fn_137() { sink(checked_mul(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(2)})); }
[[gnu::noinline]] void fn_138() { sink(checked_div(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(0)})); }
[[gnu::noinline]] void fn_139() { sink(checked_mod(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())}, i8{static_cast<std::int8_t>(0)})); }
[[gnu::noinline]] void fn_140() { sink(checked_div(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_141() { sink(checked_mod(i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())}, i8{static_cast<std::int8_t>(-1)})); }
[[gnu::noinline]] void fn_142() { sink(sat_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} + sat_i8{static_cast<std::int8_t>(1)}); }
[[gnu::noinline]] void fn_143() { sink(sat_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} - sat_i8{static_cast<std::int8_t>(1)}); }
[[gnu::noinline]] void fn_144() { sink(sat_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} * sat_i8{static_cast<std::int8_t>(2)}); }
[[gnu::noinline]] void fn_145() { sink(sat_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} / sat_i8{static_cast<std::int8_t>(-1)}); }
[[gnu::noinline]] void fn_146() { sink(sat_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} % sat_i8{static_cast<std::int8_t>(-1)}); }
using h_i8 = basic_i8<wrap_handler>;
[[gnu::noinline]] void fn_147() { sink(h_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} + h_i8{static_cast<std::int8_t>(1)}); }
[[gnu::noinline]] void fn_148() { sink(h_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} - h_i8{static_cast<std::int8_t>(1)}); }
[[gnu::noinline]] void fn_149() { sink(h_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::max())} * h_i8{static_cast<std::int8_t>(2)}); }
[[gnu::noinline]] void fn_150() { sink(h_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} / h_i8{static_cast<std::int8_t>(-1)}); }
[[gnu::noinline]] void fn_151() { sink(h_i8{static_cast<std::int8_t>(std::numeric_limits<std::int8_t>::min())} % h_i8{static_cast<std::int8_t>(-1)}); }
[[gnu::noinline]] void fn_152() { sink(saturating_add(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_153() { sink(saturating_sub(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_154() { sink(saturating_mul(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(2)})); }
[[gnu::noinline]] void fn_155() { sink(saturating_div(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_156() { sink(saturating_mod(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_157() { sink(overflowing_add(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_158() { sink(overflowing_sub(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_159() { sink(overflowing_mul(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(2)})); }
[[gnu::noinline]] void fn_160() { sink(overflowing_div(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_161() { sink(overflowing_mod(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_162() { sink(checked_add(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_163() { sink(checked_sub(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(1)})); }
[[gnu::noinline]] void fn_164() { sink(checked_mul(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(2)})); }
[[gnu::noinline]] void fn_165() { sink(checked_div(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(0)})); }
[[gnu::noinline]] void fn_166() { sink(checked_mod(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())}, i16{static_cast<std::int16_t>(0)})); }
[[gnu::noinline]] void fn_167() { sink(checked_div(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_168() { sink(checked_mod(i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())}, i16{static_cast<std::int16_t>(-1)})); }
[[gnu::noinline]] void fn_169() { sink(sat_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} + sat_i16{static_cast<std::int16_t>(1)}); }
[[gnu::noinline]] void fn_170() { sink(sat_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} - sat_i16{static_cast<std::int16_t>(1)}); }
[[gnu::noinline]] void fn_171() { sink(sat_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} * sat_i16{static_cast<std::int16_t>(2)}); }
[[gnu::noinline]] void fn_172() { sink(sat_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} / sat_i16{static_cast<std::int16_t>(-1)}); }
[[gnu::noinline]] void fn_173() { sink(sat_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} % sat_i16{static_cast<std::int16_t>(-1)}); }
using h_i16 = basic_i16<wrap_handler>;
[[gnu::noinline]] void fn_174() { sink(h_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} + h_i16{static_cast<std::int16_t>(1)}); }
[[gnu::noinline]] void fn_175() { sink(h_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} - h_i16{static_cast<std::int16_t>(1)}); }
[[gnu::noinline]] void fn_176() { sink(h_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::max())} * h_i16{static_cast<std::int16_t>(2)}); }
[[gnu::noinline]] void fn_177() { sink(h_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} / h_i16{static_cast<std::int16_t>(-1)}); }
[[gnu::noinline]] void fn_178() { sink(h_i16{static_cast<std::int16_t>(std::numeric_limits<std::int16_t>::min())} % h_i16{static_cast<std::int16_t>(-1)}); }
[[gnu::noinline]] void fn_179() { sink(saturating_add(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_180() { sink(saturating_sub(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_181() { sink(saturating_mul(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(2)})); }
[[gnu::noinline]] void fn_182() { sink(saturating_div(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_183() { sink(saturating_mod(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_184() { sink(overflowing_add(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_185() { sink(overflowing_sub(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_186() { sink(overflowing_mul(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(2)})); }
[[gnu::noinline]] void fn_187() { sink(overflowing_div(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_188() { sink(overflowing_mod(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_189() { sink(checked_add(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_190() { sink(checked_sub(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(1)})); }
[[gnu::noinline]] void fn_191() { sink(checked_mul(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(2)})); }
[[gnu::noinline]] void fn_192() { sink(checked_div(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(0)})); }
[[gnu::noinline]] void fn_193() { sink(checked_mod(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())}, i32{static_cast<std::int32_t>(0)})); }
[[gnu::noinline]] void fn_194() { sink(checked_div(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_195() { sink(checked_mod(i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())}, i32{static_cast<std::int32_t>(-1)})); }
[[gnu::noinline]] void fn_196() { sink(sat_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} + sat_i32{static_cast<std::int32_t>(1)}); }
[[gnu::noinline]] void fn_197() { sink(sat_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} - sat_i32{static_cast<std::int32_t>(1)}); }
[[gnu::noinline]] void fn_198() { sink(sat_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} * sat_i32{static_cast<std::int32_t>(2)}); }
[[gnu::noinline]] void fn_199() { sink(sat_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} / sat_i32{static_cast<std::int32_t>(-1)}); }
[[gnu::noinline]] void fn_200() { sink(sat_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} % sat_i32{static_cast<std::int32_t>(-1)}); }
using h_i32 = basic_i32<wrap_handler>;
[[gnu::noinline]] void fn_201() { sink(h_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} + h_i32{static_cast<std::int32_t>(1)}); }
[[gnu::noinline]] void fn_202() { sink(h_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} - h_i32{static_cast<std::int32_t>(1)}); }
[[gnu::noinline]] void fn_203() { sink(h_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::max())} * h_i32{static_cast<std::int32_t>(2)}); }
[[gnu::noinline]] void fn_204() { sink(h_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} / h_i32{static_cast<std::int32_t>(-1)}); }
[[gnu::noinline]] void fn_205() { sink(h_i32{static_cast<std::int32_t>(std::numeric_limits<std::int32_t>::min())} % h_i32{static_cast<std::int32_t>(-1)}); }
[[gnu::noinline]] void fn_206() { sink(saturating_add(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_207() { sink(saturating_sub(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_208() { sink(saturating_mul(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(2)})); }
[[gnu::noinline]] void fn_209() { sink(saturating_div(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_210() { sink(saturating_mod(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_211() { sink(overflowing_add(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_212() { sink(overflowing_sub(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_213() { sink(overflowing_mul(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(2)})); }
[[gnu::noinline]] void fn_214() { sink(overflowing_div(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_215() { sink(overflowing_mod(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_216() { sink(checked_add(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_217() { sink(checked_sub(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(1)})); }
[[gnu::noinline]] void fn_218() { sink(checked_mul(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(2)})); }
[[gnu::noinline]] void fn_219() { sink(checked_div(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(0)})); }
[[gnu::noinline]] void fn_220() { sink(checked_mod(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())}, i64{static_cast<std::int64_t>(0)})); }
[[gnu::noinline]] void fn_221() { sink(checked_div(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_222() { sink(checked_mod(i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())}, i64{static_cast<std::int64_t>(-1)})); }
[[gnu::noinline]] void fn_223() { sink(sat_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} + sat_i64{static_cast<std::int64_t>(1)}); }
[[gnu::noinline]] void fn_224() { sink(sat_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} - sat_i64{static_cast<std::int64_t>(1)}); }
[[gnu::noinline]] void fn_225() { sink(sat_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} * sat_i64{static_cast<std::int64_t>(2)}); }
[[gnu::noinline]] void fn_226() { sink(sat_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} / sat_i64{static_cast<std::int64_t>(-1)}); }
[[gnu::noinline]] void fn_227() { sink(sat_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} % sat_i64{static_cast<std::int64_t>(-1)}); }
using h_i64 = basic_i64<wrap_handler>;
[[gnu::noinline]] void fn_228() { sink(h_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} + h_i64{static_cast<std::int64_t>(1)}); }
[[gnu::noinline]] void fn_229() { sink(h_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} - h_i64{static_cast<std::int64_t>(1)}); }
[[gnu::noinline]] void fn_230() { sink(h_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::max())} * h_i64{static_cast<std::int64_t>(2)}); }
[[gnu::noinline]] void fn_231() { sink(h_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} / h_i64{static_cast<std::int64_t>(-1)}); }
[[gnu::noinline]] void fn_232() { sink(h_i64{static_cast<std::int64_t>(std::numeric_limits<std::int64_t>::min())} % h_i64{static_cast<std::int64_t>(-1)}); }
int main()
{
    fn_1();
    fn_2();
    fn_3();
    fn_4();
    fn_5();
    fn_6();
    fn_7();
    fn_8();
    fn_9();
    fn_10();
    fn_11();
    fn_12();
    fn_13();
    fn_14();
    fn_15();
    fn_16();
    fn_17();
    fn_18();
    fn_19();
    fn_20();
    fn_21();
    fn_22();
    fn_23();
    fn_24();
    fn_25();
    fn_26();
    fn_27();
    fn_28();
    fn_29();
    fn_30();
    fn_31();
    fn_32();
    fn_33();
    fn_34();
    fn_35();
    fn_36();
    fn_37();
    fn_38();
    fn_39();
    fn_40();
    fn_41();
    fn_42();
    fn_43();
    fn_44();
    fn_45();
    fn_46();
    fn_47();
    fn_48();
    fn_49();
    fn_50();
    fn_51();
    fn_52();
    fn_53();
    fn_54();
    fn_55();
    fn_56();
    fn_57();
    fn_58();
    fn_59();
    fn_60();
    fn_61();
    fn_62();
    fn_63();
    fn_64();
    fn_65();
    fn_66();
    fn_67();
    fn_68();
    fn_69();
    fn_70();
    fn_71();
    fn_72();
    fn_73();
    fn_74();
    fn_75();
    fn_76();
    fn_77();
    fn_78();
    fn_79();
    fn_80();
    fn_81();
    fn_82();
    fn_83();
    fn_84();
    fn_85();
    fn_86();
    fn_87();
    fn_88();
    fn_89();
    fn_90();
    fn_91();
    fn_92();
    fn_93();
    fn_94();
    fn_95();
    fn_96();
    fn_97();
    fn_98();
    fn_99();
    fn_100();
    fn_101();
    fn_102();
    fn_103();
    fn_104();
    fn_105();
    fn_106();
    fn_107();
    fn_108();
    fn_109();
    fn_110();
    fn_111();
    fn_112();
    fn_113();
    fn_114();
    fn_115();
    fn_116();
    fn_117();
    fn_118();
    fn_119();
    fn_120();
    fn_121();
    fn_122();
    fn_123();
    fn_124();
    fn_125();
    fn_126();
    fn_127();
    fn_128();
    fn_129();
    fn_130();
    fn_131();
    fn_132();
    fn_133();
    fn_134();
    fn_135();
    fn_136();
    fn_137();
    fn_138();
    fn_139();
    fn_140();
    fn_141();
    fn_142();
    fn_143();
    fn_144();
    fn_145();
    fn_146();
    fn_147();
    fn_148();
    fn_149();
    fn_150();
    fn_151();
    fn_152();
    fn_153();
    fn_154();
    fn_155();
    fn_156();
    fn_157();
    fn_158();
    fn_159();
    fn_160();
    fn_161();
    fn_162();
    fn_163();
    fn_164();
    fn_165();
    fn_166();
    fn_167();
    fn_168();
    fn_169();
    fn_170();
    fn_171();
    fn_172();
    fn_173();
    fn_174();
    fn_175();
    fn_176();
    fn_177();
    fn_178();
    fn_179();
    fn_180();
    fn_181();
    fn_182();
    fn_183();
    fn_184();
    fn_185();
    fn_186();
    fn_187();
    fn_188();
    fn_189();
    fn_190();
    fn_191();
    fn_192();
    fn_193();
    fn_194();
    fn_195();
    fn_196();
    fn_197();
    fn_198();
    fn_199();
    fn_200();
    fn_201();
    fn_202();
    fn_203();
    fn_204();
    fn_205();
    fn_206();
    fn_207();
    fn_208();
    fn_209();
    fn_210();
    fn_211();
    fn_212();
    fn_213();
    fn_214();
    fn_215();
    fn_216();
    fn_217();
    fn_218();
    fn_219();
    fn_220();
    fn_221();
    fn_222();
    fn_223();
    fn_224();
    fn_225();
    fn_226();
    fn_227();
    fn_228();
    fn_229();
    fn_230();
    fn_231();
    fn_232();
    std::printf("%llu of 232 forms ran\n", g_sink);
    return g_sink == 232ULL ? 0 : 1;
}
