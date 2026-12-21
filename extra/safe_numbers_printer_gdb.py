# Copyright 2025 Matt Borland
# Distributed under the Boost Software License, Version 1.0.
# https://www.boost.org/LICENSE_1_0.txt

import gdb
import gdb.printing
import re
import struct

def _shortest_float(x, fmt):
    """
    Render a float with the fewest digits that still round-trips.
    fmt is 'f' for 32-bit or 'd' for 64-bit values. Fixed notation is preferred
    over the exponent form when it is no longer, so 10.0 shows as '10' not '1e+01'.
    """
    if x != x:
        return "nan"
    if x == float("inf"):
        return "inf"
    if x == float("-inf"):
        return "-inf"

    try:
        packed = struct.pack('<' + fmt, x)
    except (OverflowError, struct.error):
        return repr(x)

    limit = 10 if fmt == 'f' else 18
    for prec in range(limit + 1):
        best = None
        for candidate in (f"{x:.{prec}f}", f"{x:.{prec}g}"):
            try:
                if struct.pack('<' + fmt, float(candidate)) != packed:
                    continue
            except (ValueError, OverflowError, struct.error):
                continue
            if '.' in candidate and 'e' not in candidate and 'E' not in candidate:
                candidate = candidate.rstrip('0').rstrip('.')
            if best is None or len(candidate) < len(best):
                best = candidate
        if best is not None:
            return best

    return repr(x)

def _clean_float_bound(text, fmt):
    """
    Turn a floating-point template argument as spelled by the debugger into a
    clean number. GDB renders bounds like '(float)-[1.0e+1]' and LLDB like
    '-1.000000e+01'; both reduce to '-10'.
    """
    s = text.strip()
    s = re.sub(r'^\((?:float|double|long double)\)\s*', '', s).strip()

    # GDB brackets the magnitude and keeps the sign outside: -[1.0e+1]
    bracket = re.match(r'^([+-]?)\s*\[(.*)\]$', s)
    if bracket:
        s = bracket.group(1) + bracket.group(2)

    # GCC spells some float bounds with their suffix: 0.0f, +Inff
    for spelling in (s, s.removesuffix('f')):
        try:
            return _shortest_float(float(spelling), fmt)
        except ValueError:
            pass

    return text.strip()

def _template_name(gdbtype, keyword):
    """
    Return the type-name spelling that contains keyword. A `using` typedef
    renders as the alias name (e.g. 'temperature'), which hides the template
    bounds, so fall back to the resolved type when the alias does not show them.
    """
    name = str(gdbtype)
    if keyword in name:
        return name

    # Resolve top-level typedefs (also peels cv-qualifiers).
    resolved = gdbtype.strip_typedefs()
    if keyword in str(resolved):
        return str(resolved)

    # A typedef behind a reference/pointer is not stripped above, so peel it.
    if resolved.code in (gdb.TYPE_CODE_REF, gdb.TYPE_CODE_PTR):
        resolved = resolved.target().strip_typedefs()

    return str(resolved)

def _split_list(text, closer=""):
    """
    Split text at its top level commas. With closer, stop at that unmatched
    bracket and return None when it is missing.
    """
    depth = 0
    items = []
    current = ""
    for ch in text:
        if ch in "<({[":
            depth += 1
        elif ch in ">)}]":
            if depth == 0:
                if ch != closer:
                    return None
                items.append(current.strip())
                return items
            depth -= 1
        elif ch == "," and depth == 0:
            items.append(current.strip())
            current = ""
            continue
        current += ch

    if closer:
        return None

    items.append(current.strip())
    return items

# A prefix of this form names a 128-bit type, whose braced value is a list of two 64-bit words
_WIDE_TYPE = re.compile(r"(?:^|::)(?:u?int128|(?:sat_|strict_)?[ui]128)$|_integer_basis<(?:boost::int128::)?u?int128\b")

def _bound_value(text, big_endian, wide=False):
    """
    The value of an integer bound as spelled by a debugger or a demangler, or None.
    Examples: 100, 100U, (unsigned char)100, u8{100}, unsigned_integer_basis<...>{},
    uint128{5ull, 1ull} with the words in memory order.
    """
    s = text.strip()

    if not s.endswith("}"):
        literal = re.fullmatch(r"(?:\([^()]*\))?\s*(-?[0-9]+)[uUlL]*", s)
        return int(literal.group(1)) if literal else None

    depth = 0
    for pos in range(len(s) - 1, -1, -1):
        depth += {"}": 1, "{": -1}.get(s[pos], 0)
        if depth == 0:
            break
    else:
        return None

    wide = wide or _WIDE_TYPE.search(s[:pos].strip()) is not None
    inner = s[pos + 1:-1].strip()
    if not inner:
        return 0

    items = _split_list(inner)
    if items is None:
        return None
    if len(items) == 1 and items[0].endswith("}"):
        return _bound_value(items[0], big_endian, wide)

    words = [_bound_value(item, big_endian) for item in items]
    if None in words or len(words) > (2 if wide else 1):
        return None
    if not wide:
        return words[0]

    words += [0] * (2 - len(words))
    high, low = words if big_endian else words[::-1]
    mask = 0xFFFFFFFFFFFFFFFF
    return ((high & mask) << 64) | (low & mask)

def _bounds(name, keyword, signed, big_endian, basis_size):
    """
    (Min, Max) of a bounded integer type from a spelling of its name, or None when
    the name does not give both values. Bounds that do not fit the storage of the
    type are rejected, so that a misread name never shows wrong bounds.
    """
    start = name.find(keyword)
    if start < 0:
        return None

    args = _split_list(name[start + len(keyword):], ">")
    if args is None or len(args) != 2:
        return None

    values = [_bound_value(arg, big_endian) for arg in args]
    if None in values:
        return None
    if signed:
        values = [v - (1 << 128) if v >= (1 << 127) else v for v in values]
    low, high = values

    # The basis type is the narrowest one that holds the bounds
    for size in (1, 2, 4, 8, 16):
        bits = 8 * size
        smallest = -(1 << (bits - 1)) if signed else 0
        largest = (1 << (bits - 1)) - 1 if signed else (1 << bits) - 1
        if smallest <= low and high <= largest:
            return (low, high) if low < high and size == basis_size else None

    return None

def _bounded_text(bounds, current):
    """[Min, Max] Current, or only the value when the bounds are not known."""
    if bounds is None:
        return f"{current:,}"
    return f"[{bounds[0]}, {bounds[1]}] {current:,}"

class U8Printer:
    """Pretty printer for u8 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            value = int(self.val["basis_"]) & 0xFF
            return f"{value:,}"
        except Exception as e:
            return f"<invalid u8: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class U16Printer:
    """Pretty printer for u16 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            value = int(self.val["basis_"]) & 0xFFFF
            return f"{value:,}"
        except Exception as e:
            return f"<invalid u16: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class U32Printer:
    """Pretty printer for u32 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            value = int(self.val["basis_"]) & 0xFFFFFFFF
            return f"{value:,}"
        except Exception as e:
            return f"<invalid u32: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class U64Printer:
    """Pretty printer for u64 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            value = int(self.val["basis_"]) & 0xFFFFFFFFFFFFFFFF
            return f"{value:,}"
        except Exception as e:
            return f"<invalid u64: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class U128Printer:
    """Pretty printer for u128 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            basis = self.val["basis_"]
            low = int(basis["low"]) & 0xFFFFFFFFFFFFFFFF
            high = int(basis["high"]) & 0xFFFFFFFFFFFFFFFF
            value = (high << 64) | low
            return f"{value:,}"
        except Exception as e:
            return f"<invalid u128: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class BoundedUintPrinter:
    """Pretty printer for bounded_uint types"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            # basis_ is a safe number type (u8/u16/u32/u64/u128),
            # which itself has a basis_ member with the raw value
            basis = self.val["basis_"]
            inner = basis["basis_"]

            # Check if this is a u128 (has low/high members)
            try:
                low = int(inner["low"]) & 0xFFFFFFFFFFFFFFFF
                high = int(inner["high"]) & 0xFFFFFFFFFFFFFFFF
                current = (high << 64) | low
            except gdb.error:
                byte_size = inner.type.sizeof
                mask = (1 << (byte_size * 8)) - 1
                current = int(inner) & mask

            big_endian = "big endian" in gdb.execute("show endian", to_string=True)
            type_name = _template_name(self.val.type, "bounded_uint<")
            bounds = _bounds(type_name, "bounded_uint<", False, big_endian, inner.type.sizeof)

            return _bounded_text(bounds, current)
        except Exception as e:
            return f"<invalid bounded_uint: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class I8Printer:
    """Pretty printer for i8 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return f"{int(self.val['basis_']):,}"
        except Exception as e:
            return f"<invalid i8: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class I16Printer:
    """Pretty printer for i16 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return f"{int(self.val['basis_']):,}"
        except Exception as e:
            return f"<invalid i16: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class I32Printer:
    """Pretty printer for i32 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return f"{int(self.val['basis_']):,}"
        except Exception as e:
            return f"<invalid i32: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class I64Printer:
    """Pretty printer for i64 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return f"{int(self.val['basis_']):,}"
        except Exception as e:
            return f"<invalid i64: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class I128Printer:
    """Pretty printer for i128 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            basis = self.val["basis_"]
            low = int(basis["low"]) & 0xFFFFFFFFFFFFFFFF
            high = int(basis["high"]) & 0xFFFFFFFFFFFFFFFF
            value = (high << 64) | low
            if value >= (1 << 127):
                value -= (1 << 128)
            return f"{value:,}"
        except Exception as e:
            return f"<invalid i128: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class F32Printer:
    """Pretty printer for f32 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return _shortest_float(float(self.val["basis_"]), 'f')
        except Exception as e:
            return f"<invalid f32: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class F64Printer:
    """Pretty printer for f64 type"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            return _shortest_float(float(self.val["basis_"]), 'd')
        except Exception as e:
            return f"<invalid f64: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class BoundedIntPrinter:
    """Pretty printer for bounded_int types"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            # basis_ is a safe number type (i8/i16/i32/i64/i128),
            # which itself has a basis_ member with the raw value
            basis = self.val["basis_"]
            inner = basis["basis_"]

            # Check if this is an i128 (has low/high members)
            try:
                low = int(inner["low"]) & 0xFFFFFFFFFFFFFFFF
                high = int(inner["high"]) & 0xFFFFFFFFFFFFFFFF
                current = (high << 64) | low
                if current >= (1 << 127):
                    current -= (1 << 128)
            except gdb.error:
                current = int(inner)

            big_endian = "big endian" in gdb.execute("show endian", to_string=True)
            type_name = _template_name(self.val.type, "bounded_int<")
            bounds = _bounds(type_name, "bounded_int<", True, big_endian, inner.type.sizeof)

            return _bounded_text(bounds, current)
        except Exception as e:
            return f"<invalid bounded_int: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

class BoundedFloatPrinter:
    """Pretty printer for bounded_float types"""

    def __init__(self, val):
        self.val = val

    def to_string(self):
        try:
            # basis_ is a safe float type (f32/f64), whose own basis_ is the raw value
            basis = self.val["basis_"]
            inner = basis["basis_"]
            fmt = 'f' if inner.type.sizeof == 4 else 'd'

            type_name = _template_name(self.val.type, "bounded_float<")

            # Extract Min and Max from template parameters
            match = re.search(r'bounded_float<(.+),\s*(.+)>', type_name)
            if match:
                min_str = _clean_float_bound(match.group(1), fmt)
                max_str = _clean_float_bound(match.group(2), fmt)
            else:
                min_str = "?"
                max_str = "?"

            current = _shortest_float(float(inner), fmt)

            return f"[{min_str}, {max_str}] {current}"
        except Exception as e:
            return f"<invalid bounded_float: {e}>"

    def children(self):
        yield "basis_", self.val["basis_"]

    def display_hint(self):
        return None

def lookup_safe_numbers_type(val):
    """
    Lookup function to detect if a type should use our pretty printers.
    Returns the appropriate printer or None.
    """
    # Get the basic type name, stripping references and const qualifiers
    type_obj = val.type

    # Handle references and pointers
    if type_obj.code == gdb.TYPE_CODE_REF:
        type_obj = type_obj.target()
    if type_obj.code == gdb.TYPE_CODE_PTR:
        return None  # Don't handle pointers directly

    # Strip const/volatile qualifiers
    type_obj = type_obj.unqualified()

    type_name = str(type_obj)

    # Patterns to match for the various types
    u8_pattern = re.compile(
        r"^(boost::safe_numbers::detail::unsigned_integer_basis<unsigned char(, [^>]+)?>|(\w+::)*(sat_|strict_)?u8)( &| \*)?$"
    )
    u16_pattern = re.compile(
        r"^(boost::safe_numbers::detail::unsigned_integer_basis<unsigned short(, [^>]+)?>|(\w+::)*(sat_|strict_)?u16)( &| \*)?$"
    )
    u32_pattern = re.compile(
        r"^(boost::safe_numbers::detail::unsigned_integer_basis<unsigned int(, [^>]+)?>|(\w+::)*(sat_|strict_)?u32)( &| \*)?$"
    )
    u64_pattern = re.compile(
        r"^(boost::safe_numbers::detail::unsigned_integer_basis<unsigned long(, [^>]+)?>|boost::safe_numbers::detail::unsigned_integer_basis<unsigned long long(, [^>]+)?>|(\w+::)*(sat_|strict_)?u64)( &| \*)?$"
    )
    u128_pattern = re.compile(
        r"^(boost::safe_numbers::detail::unsigned_integer_basis<boost::int128::uint128(, [^>]+)?>|(\w+::)*(sat_|strict_)?u128)( &| \*)?$"
    )
    bounded_uint_pattern = re.compile(
        r"^boost::safe_numbers::bounded_uint<.+>( &| \*)?$"
    )
    i8_pattern = re.compile(
        r"^(boost::safe_numbers::detail::signed_integer_basis<signed char(, [^>]+)?>|(\w+::)*(sat_|strict_)?i8)( &| \*)?$"
    )
    i16_pattern = re.compile(
        r"^(boost::safe_numbers::detail::signed_integer_basis<short(, [^>]+)?>|(\w+::)*(sat_|strict_)?i16)( &| \*)?$"
    )
    i32_pattern = re.compile(
        r"^(boost::safe_numbers::detail::signed_integer_basis<int(, [^>]+)?>|(\w+::)*(sat_|strict_)?i32)( &| \*)?$"
    )
    i64_pattern = re.compile(
        r"^(boost::safe_numbers::detail::signed_integer_basis<long(, [^>]+)?>|boost::safe_numbers::detail::signed_integer_basis<long long(, [^>]+)?>|(\w+::)*(sat_|strict_)?i64)( &| \*)?$"
    )
    i128_pattern = re.compile(
        r"^(boost::safe_numbers::detail::signed_integer_basis<boost::int128::int128(, [^>]+)?>|(\w+::)*(sat_|strict_)?i128)( &| \*)?$"
    )
    bounded_int_pattern = re.compile(
        r"^boost::safe_numbers::bounded_int<.+>( &| \*)?$"
    )
    f32_pattern = re.compile(
        r"^(boost::safe_numbers::detail::float_basis<float(, [^>]+)?>|(\w+::)*(sat_)?f32)( &| \*)?$"
    )
    f64_pattern = re.compile(
        r"^(boost::safe_numbers::detail::float_basis<double(, [^>]+)?>|(\w+::)*(sat_)?f64)( &| \*)?$"
    )
    bounded_float_pattern = re.compile(
        r"^boost::safe_numbers::bounded_float<.+>( &| \*)?$"
    )

    printers = (
        (u8_pattern, U8Printer), (u16_pattern, U16Printer), (u32_pattern, U32Printer), (u64_pattern, U64Printer),
        (u128_pattern, U128Printer), (bounded_uint_pattern, BoundedUintPrinter),
        (i8_pattern, I8Printer), (i16_pattern, I16Printer), (i32_pattern, I32Printer), (i64_pattern, I64Printer),
        (i128_pattern, I128Printer), (bounded_int_pattern, BoundedIntPrinter),
        (f32_pattern, F32Printer), (f64_pattern, F64Printer), (bounded_float_pattern, BoundedFloatPrinter),
    )

    # A `using` typedef renders as the alias name, so try the typedef-stripped name as well
    for name in (type_name, str(type_obj.strip_typedefs())):
        for pattern, printer in printers:
            if pattern.match(name):
                return printer(val)

    return None


def register_safe_numbers_printers(objfile=None):
    """Register the int128 pretty printers."""
    if objfile is None:
        objfile = gdb

    objfile.pretty_printers.append(lookup_safe_numbers_type)


# Auto-register when the script is sourced
register_safe_numbers_printers()
print("Safe_numbers pretty printers loaded successfully")
