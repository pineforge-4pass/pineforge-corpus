#include <pineforge/source/pine_strategy_host.hpp>
#include <pineforge/ta.hpp>
#if __has_include(<pineforge/checked_settings.hpp>)
#include <pineforge/checked_settings.hpp>
#endif
#include <pineforge/source/pine_ta_length.hpp>
#ifndef PINEFORGE_HAS_PINE_FIXED_LENGTH
#error "generated code requires the paired pineforge-engine fixed-length adapters (PINEFORGE_HAS_PINE_FIXED_LENGTH)"
#endif
#include <pineforge/run_failure.hpp>
#include <exception>
#include <pineforge/math.hpp>
#include <pineforge/series.hpp>
#include <pineforge/na.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <string>
#include <vector>
#include <tuple>
#include <optional>
#include <type_traits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_map>
#include <pineforge/color.hpp>
#include <pineforge/log.hpp>
#include <pineforge/str_utils.hpp>
#include <pineforge/session_time.hpp>
#ifndef PINEFORGE_HAS_NATIVE_LOWERING_V1
#error "generated code requires pineforge-engine native lowering v1 (PINEFORGE_HAS_NATIVE_LOWERING_V1)"
#endif

using namespace pineforge;


#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
#define _PF_NO_DATA_STOP(function, call, line, english) ::pineforge::pine_no_data_stop(function, call, line, english)
#define _PF_OTHER_SYMBOL_STOP(function, symbol, call, line, english) ::pineforge::pine_other_symbol_stop(function, symbol, call, line, english)
#define _PF_ARRAY_STOP(reason, method, english) ::pineforge::pine_array_stop(reason, method, std::string(english).c_str())
#define _PF_COLLECTION_STOP(reason, object, english) ::pineforge::pine_collection_stop(object, reason, english)
#define _PF_NA_STOP(object, english) ::pineforge::pine_na_stop(object, english)
#define _PF_LIMIT_STOP(limit, max, english) ::pineforge::pine_limit_stop(limit, max, english)
#define _PF_UNSUPPORTED_STOP(reason, line, english) ::pineforge::pine_unsupported_stop(reason, line, english)
#define _PF_STRING_STOP(reason, english) ::pineforge::pine_string_stop(reason, english)
#define _PF_ENGINE_INVARIANT(english, legacy_type) ::pineforge::pine_engine_invariant(english)
#define _PF_INVARIANT_AT(container, index) _pf_invariant_at(container, index)
#define _PF_SETTING_FAILURE(strategy, entrypoint, message, reason) (strategy)->_pf_record_setting_failure(entrypoint, message, [] { return reason ? ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::setting_rejected, {{"entrypoint", entrypoint}, {"reason", reason}}) : ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::setting_rejected, {{"entrypoint", entrypoint}}); })
template <typename Container, typename Index>
decltype(auto) _pf_invariant_at(Container& container, Index index) {
    try { return container.at(index); }
    catch (const std::out_of_range& error) { ::pineforge::pine_engine_invariant(error.what()); }
}
#else
#define _PF_NO_DATA_STOP(function, call, line, english) pine_runtime_error(std::string(english))
#define _PF_OTHER_SYMBOL_STOP(function, symbol, call, line, english) pine_runtime_error(std::string(english))
#define _PF_ARRAY_STOP(reason, method, english) pine_runtime_error(english)
#define _PF_COLLECTION_STOP(reason, object, english) pine_runtime_error(english)
#define _PF_NA_STOP(object, english) throw std::runtime_error(english)
#define _PF_LIMIT_STOP(limit, max, english) throw std::length_error(english)
#define _PF_UNSUPPORTED_STOP(reason, line, english) pine_runtime_error(std::string(english))
#define _PF_STRING_STOP(reason, english) pine_runtime_error(std::string(english))
#define _PF_ENGINE_INVARIANT(english, legacy_type) throw legacy_type(english)
#define _PF_INVARIANT_AT(container, index) (container).at(index)
#define _PF_SETTING_FAILURE(strategy, entrypoint, message, reason) (strategy)->_pf_record_setting_failure(entrypoint, message)
#endif


#include <stdexcept>
#include <type_traits>

inline int _pf_u16_length(const std::string& text) {
    std::size_t units = 0;
    for (const char c : text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if ((byte & 0xC0u) != 0x80u) units += byte >= 0xF0u ? 2 : 1;
    }
    return static_cast<int>(units);
}

inline std::vector<uint16_t> _pf_u16_decode(const std::string& text) {
    std::vector<uint16_t> units;
    units.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        std::size_t width = lead >= 0xF0u ? 4 : lead >= 0xE0u ? 3 : lead >= 0xC0u ? 2 : 1;
        uint32_t code = lead;
        if (width > text.size() - i) {
            width = 1;
        } else if (width > 1) {
            code = lead & (0xFFu >> (width + 1));
            for (std::size_t k = 1; k < width; ++k)
                code = (code << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3Fu);
        }
        i += width;
        if (code >= 0x10000u) {
            code -= 0x10000u;
            units.push_back(static_cast<uint16_t>(0xD800u + (code >> 10)));
            units.push_back(static_cast<uint16_t>(0xDC00u + (code & 0x3FFu)));
        } else {
            units.push_back(static_cast<uint16_t>(code));
        }
    }
    return units;
}

// The units from begin to end, as UTF-8. A high surrogate that the cut leaves
// without its low one (or the reverse) is a lone half, kept as three bytes.
inline std::string _pf_u16_encode(const std::vector<uint16_t>& units, std::size_t begin,
                                  std::size_t end) {
    std::string text;
    text.reserve((end - begin) * 3);
    for (std::size_t i = begin; i < end; ++i) {
        uint32_t code = units[i];
        if (code >= 0xD800u && code < 0xDC00u && i + 1 < end) {
            const uint32_t next = units[i + 1];
            if (next >= 0xDC00u && next < 0xE000u) {
                code = 0x10000u + ((code - 0xD800u) << 10) + (next - 0xDC00u);
                ++i;
            }
        }
        if (code < 0x80u) {
            text.push_back(static_cast<char>(code));
        } else if (code < 0x800u) {
            text.push_back(static_cast<char>(0xC0u | (code >> 6)));
            text.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        } else if (code < 0x10000u) {
            text.push_back(static_cast<char>(0xE0u | (code >> 12)));
            text.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
            text.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        } else {
            text.push_back(static_cast<char>(0xF0u | (code >> 18)));
            text.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
            text.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
            text.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        }
    }
    return text;
}

inline bool _pf_u16_half_at(const std::string& text, std::size_t at) {
    return at < text.size() && text.size() - at >= 3
        && static_cast<unsigned char>(text[at]) == 0xEDu
        && (static_cast<unsigned char>(text[at + 1]) & 0xE0u) == 0xA0u
        && (static_cast<unsigned char>(text[at + 2]) & 0xC0u) == 0x80u;
}

inline bool _pf_u16_has_half(const std::string& text) {
    for (auto i = text.find('\355'); i != std::string::npos; i = text.find('\355', i + 1))
        if (_pf_u16_half_at(text, i)) return true;
    return false;
}

inline int _pf_u16_pos(const std::string& text, const std::string& needle) {
    if (needle.empty()) return 0;
    if (!_pf_u16_has_half(needle) && !_pf_u16_has_half(text)) {
        const auto at = text.find(needle);
        return at == std::string::npos ? na<int>() : _pf_u16_length(text.substr(0, at));
    }
    const auto units = _pf_u16_decode(text);
    const auto part = _pf_u16_decode(needle);
    const auto at = std::search(units.begin(), units.end(), part.begin(), part.end());
    return at == units.end() ? na<int>() : static_cast<int>(at - units.begin());
}

inline bool _pf_u16_contains(const std::string& text, const std::string& part) {
    return !is_na(_pf_u16_pos(text, part));
}

inline bool _pf_u16_affix(const std::string& text, const std::string& part, bool at_end) {
    if (!_pf_u16_has_half(part) && !_pf_u16_has_half(text)) {
        return part.size() <= text.size()
            && text.compare(at_end ? text.size() - part.size() : 0, part.size(), part) == 0;
    }
    const auto units = _pf_u16_decode(text);
    const auto affix = _pf_u16_decode(part);
    return affix.size() <= units.size() && std::equal(
        affix.begin(), affix.end(), at_end ? units.end() - affix.size() : units.begin());
}

inline std::string _pf_u16_rejoin(std::string text) {
    std::string joined;
    std::size_t copied = 0;
    for (auto i = text.find('\355'); i != std::string::npos; i = text.find('\355', i + 1)) {
        if (text.size() - i < 6) break;
        if (!_pf_u16_half_at(text, i) || !_pf_u16_half_at(text, i + 3)
                || (static_cast<unsigned char>(text[i + 1]) & 0x10u) != 0
                || (static_cast<unsigned char>(text[i + 4]) & 0x10u) == 0)
            continue;
        const auto payload = [&](std::size_t at) {
            return ((static_cast<unsigned char>(text[at + 1]) & 0x0Fu) << 6)
                | (static_cast<unsigned char>(text[at + 2]) & 0x3Fu);
        };
        const uint32_t code = 0x10000u + (payload(i) << 10) + payload(i + 3);
        if (copied == 0) joined.reserve(text.size());
        joined.append(text, copied, i - copied);
        joined.push_back(static_cast<char>(0xF0u | (code >> 18)));
        joined.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
        joined.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
        joined.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        copied = i + 6;
        i = copied - 1;
    }
    if (copied == 0) return text;
    joined.append(text, copied, std::string::npos);
    return joined;
}

// The matcher reads one byte per atom. Map each distinct non-ASCII unit
// in order so ranges keep their ordering and ASCII regex syntax stays intact.
inline std::string _pf_u8_match(const std::string& source, const std::string& pattern) {
    const auto non_ascii = [](const std::string& text) {
        return std::any_of(text.begin(), text.end(),
                           [](unsigned char byte) { return byte >= 0x80u; });
    };
    if (!non_ascii(source) && !non_ascii(pattern)) return pine_str_match(source, pattern);
    const auto source_units = _pf_u16_decode(source);
    const auto pattern_units = _pf_u16_decode(pattern);
    std::vector<uint16_t> wide;
    for (const auto unit : source_units) if (unit >= 0x80u) wide.push_back(unit);
    for (const auto unit : pattern_units) if (unit >= 0x80u) wide.push_back(unit);
    std::sort(wide.begin(), wide.end());
    wide.erase(std::unique(wide.begin(), wide.end()), wide.end());
    if (wide.size() > 0x80u) return pine_str_match(source, pattern);
    const auto narrow = [&](const std::vector<uint16_t>& units) {
        std::string mapped;
        mapped.reserve(units.size());
        for (const auto unit : units) {
            const auto byte = unit < 0x80u ? unit
                : 0x80u + (std::lower_bound(wide.begin(), wide.end(), unit) - wide.begin());
            mapped.push_back(static_cast<char>(byte));
        }
        return mapped;
    };
    const std::string mapped = pine_str_match(narrow(source_units), narrow(pattern_units));
    std::vector<uint16_t> units;
    units.reserve(mapped.size());
    for (const unsigned char byte : mapped)
        units.push_back(byte < 0x80u ? byte : wide[byte - 0x80u]);
    return _pf_u16_encode(units, 0, units.size());
}

// std::string::substr in units: past the end it throws std::out_of_range with
// the text substr gives (the units are counted), and a count beyond the end is
// cut to the end.
inline std::string _pf_u16_substr(const std::string& text, std::size_t begin,
                                  std::size_t count = std::string::npos) {
    bool ascii = true;
    for (const char c : text) {
        if (static_cast<unsigned char>(c) >= 0x80u) { ascii = false; break; }
    }
    if (ascii) return text.substr(begin, count);
    const std::vector<uint16_t> units = _pf_u16_decode(text);
    if (begin > units.size())
        throw std::out_of_range("basic_string::substr: __pos (which is " + std::to_string(begin)
                                + ") > this->size() (which is " + std::to_string(units.size()) + ")");
    const std::size_t end = count > units.size() - begin ? units.size() : begin + count;
    return _pf_u16_encode(units, begin, end);
}

template <typename T>
inline std::size_t _pf_u16_substr_position(T value, std::size_t length,
                                           bool clamp_to_length) {
    if constexpr (!std::is_same_v<std::decay_t<T>, bool>) {
        if (is_na(value)) return 0;
    }
    if constexpr (std::is_signed_v<T> || std::is_floating_point_v<T>) {
        if (value < 0) {
            if constexpr (std::is_integral_v<T>) {
                throw std::out_of_range(
                    "basic_string::substr: __pos (which is "
                    + std::to_string(static_cast<std::size_t>(value))
                    + ") > this->size() (which is "
                    + std::to_string(length) + ")");
            }
            throw std::out_of_range("substring position is negative");
        }
    }
    if (value > length) {
        if (clamp_to_length) return length;
        if constexpr (std::is_integral_v<T>) {
            throw std::out_of_range(
                "basic_string::substr: __pos (which is "
                + std::to_string(static_cast<std::size_t>(value))
                + ") > this->size() (which is " + std::to_string(length) + ")");
        }
        throw std::out_of_range("substring position is past the source length");
    }
    return static_cast<std::size_t>(value);
}

template <typename BeginT>
inline std::string _pf_u16_substr_checked(const std::string& text, BeginT begin) {
    const std::size_t length = static_cast<std::size_t>(_pf_u16_length(text));
    const std::size_t begin_pos = _pf_u16_substr_position(begin, length, false);
    return _pf_u16_substr(text, begin_pos, length - begin_pos);
}

template <typename BeginT, typename EndT>
inline std::string _pf_u16_substr_checked(const std::string& text, BeginT begin,
                                          EndT end) {
    const std::size_t length = static_cast<std::size_t>(_pf_u16_length(text));
    const std::size_t begin_pos = _pf_u16_substr_position(begin, length, false);
    const std::size_t end_pos = _pf_u16_substr_position(end, length, true);
    if (begin_pos > end_pos) {
        throw std::out_of_range("substring begin position is after end position");
    }
    return _pf_u16_substr(text, begin_pos, end_pos - begin_pos);
}



// Case mapping tables of Unicode 15.0.0 (from Python 3.12.3): simple and full mappings, and the Cased and Case_Ignorable ranges.
// Simple mappings: {first, last, stride, delta}; the entries of a range are first, first + stride, ...
// up to last; the target of an entry is its code point plus delta (delta is stored modulo 2^32).
static const uint32_t _pf_case_upper_simple[][4] = {
    {0x61, 0x7A, 1, 0xFFFFFFE0u}, {0xB5, 0xB5, 1, 0x2E7u}, {0xE0, 0xF6, 1, 0xFFFFFFE0u}, {0xF8, 0xFE, 1, 0xFFFFFFE0u},
    {0xFF, 0xFF, 1, 0x79u}, {0x101, 0x12F, 2, 0xFFFFFFFFu}, {0x131, 0x131, 1, 0xFFFFFF18u}, {0x133, 0x137, 2, 0xFFFFFFFFu},
    {0x13A, 0x148, 2, 0xFFFFFFFFu}, {0x14B, 0x177, 2, 0xFFFFFFFFu}, {0x17A, 0x17E, 2, 0xFFFFFFFFu}, {0x17F, 0x17F, 1, 0xFFFFFED4u},
    {0x180, 0x180, 1, 0xC3u}, {0x183, 0x185, 2, 0xFFFFFFFFu}, {0x188, 0x188, 1, 0xFFFFFFFFu}, {0x18C, 0x18C, 1, 0xFFFFFFFFu},
    {0x192, 0x192, 1, 0xFFFFFFFFu}, {0x195, 0x195, 1, 0x61u}, {0x199, 0x199, 1, 0xFFFFFFFFu}, {0x19A, 0x19A, 1, 0xA3u},
    {0x19E, 0x19E, 1, 0x82u}, {0x1A1, 0x1A5, 2, 0xFFFFFFFFu}, {0x1A8, 0x1A8, 1, 0xFFFFFFFFu}, {0x1AD, 0x1AD, 1, 0xFFFFFFFFu},
    {0x1B0, 0x1B0, 1, 0xFFFFFFFFu}, {0x1B4, 0x1B6, 2, 0xFFFFFFFFu}, {0x1B9, 0x1B9, 1, 0xFFFFFFFFu}, {0x1BD, 0x1BD, 1, 0xFFFFFFFFu},
    {0x1BF, 0x1BF, 1, 0x38u}, {0x1C5, 0x1C5, 1, 0xFFFFFFFFu}, {0x1C6, 0x1C6, 1, 0xFFFFFFFEu}, {0x1C8, 0x1C8, 1, 0xFFFFFFFFu},
    {0x1C9, 0x1C9, 1, 0xFFFFFFFEu}, {0x1CB, 0x1CB, 1, 0xFFFFFFFFu}, {0x1CC, 0x1CC, 1, 0xFFFFFFFEu}, {0x1CE, 0x1DC, 2, 0xFFFFFFFFu},
    {0x1DD, 0x1DD, 1, 0xFFFFFFB1u}, {0x1DF, 0x1EF, 2, 0xFFFFFFFFu}, {0x1F2, 0x1F2, 1, 0xFFFFFFFFu}, {0x1F3, 0x1F3, 1, 0xFFFFFFFEu},
    {0x1F5, 0x1F5, 1, 0xFFFFFFFFu}, {0x1F9, 0x21F, 2, 0xFFFFFFFFu}, {0x223, 0x233, 2, 0xFFFFFFFFu}, {0x23C, 0x23C, 1, 0xFFFFFFFFu},
    {0x23F, 0x240, 1, 0x2A3Fu}, {0x242, 0x242, 1, 0xFFFFFFFFu}, {0x247, 0x24F, 2, 0xFFFFFFFFu}, {0x250, 0x250, 1, 0x2A1Fu},
    {0x251, 0x251, 1, 0x2A1Cu}, {0x252, 0x252, 1, 0x2A1Eu}, {0x253, 0x253, 1, 0xFFFFFF2Eu}, {0x254, 0x254, 1, 0xFFFFFF32u},
    {0x256, 0x257, 1, 0xFFFFFF33u}, {0x259, 0x259, 1, 0xFFFFFF36u}, {0x25B, 0x25B, 1, 0xFFFFFF35u}, {0x25C, 0x25C, 1, 0xA54Fu},
    {0x260, 0x260, 1, 0xFFFFFF33u}, {0x261, 0x261, 1, 0xA54Bu}, {0x263, 0x263, 1, 0xFFFFFF31u}, {0x265, 0x265, 1, 0xA528u},
    {0x266, 0x266, 1, 0xA544u}, {0x268, 0x268, 1, 0xFFFFFF2Fu}, {0x269, 0x269, 1, 0xFFFFFF2Du}, {0x26A, 0x26A, 1, 0xA544u},
    {0x26B, 0x26B, 1, 0x29F7u}, {0x26C, 0x26C, 1, 0xA541u}, {0x26F, 0x26F, 1, 0xFFFFFF2Du}, {0x271, 0x271, 1, 0x29FDu},
    {0x272, 0x272, 1, 0xFFFFFF2Bu}, {0x275, 0x275, 1, 0xFFFFFF2Au}, {0x27D, 0x27D, 1, 0x29E7u}, {0x280, 0x280, 1, 0xFFFFFF26u},
    {0x282, 0x282, 1, 0xA543u}, {0x283, 0x283, 1, 0xFFFFFF26u}, {0x287, 0x287, 1, 0xA52Au}, {0x288, 0x288, 1, 0xFFFFFF26u},
    {0x289, 0x289, 1, 0xFFFFFFBBu}, {0x28A, 0x28B, 1, 0xFFFFFF27u}, {0x28C, 0x28C, 1, 0xFFFFFFB9u}, {0x292, 0x292, 1, 0xFFFFFF25u},
    {0x29D, 0x29D, 1, 0xA515u}, {0x29E, 0x29E, 1, 0xA512u}, {0x345, 0x345, 1, 0x54u}, {0x371, 0x373, 2, 0xFFFFFFFFu},
    {0x377, 0x377, 1, 0xFFFFFFFFu}, {0x37B, 0x37D, 1, 0x82u}, {0x3AC, 0x3AC, 1, 0xFFFFFFDAu}, {0x3AD, 0x3AF, 1, 0xFFFFFFDBu},
    {0x3B1, 0x3C1, 1, 0xFFFFFFE0u}, {0x3C2, 0x3C2, 1, 0xFFFFFFE1u}, {0x3C3, 0x3CB, 1, 0xFFFFFFE0u}, {0x3CC, 0x3CC, 1, 0xFFFFFFC0u},
    {0x3CD, 0x3CE, 1, 0xFFFFFFC1u}, {0x3D0, 0x3D0, 1, 0xFFFFFFC2u}, {0x3D1, 0x3D1, 1, 0xFFFFFFC7u}, {0x3D5, 0x3D5, 1, 0xFFFFFFD1u},
    {0x3D6, 0x3D6, 1, 0xFFFFFFCAu}, {0x3D7, 0x3D7, 1, 0xFFFFFFF8u}, {0x3D9, 0x3EF, 2, 0xFFFFFFFFu}, {0x3F0, 0x3F0, 1, 0xFFFFFFAAu},
    {0x3F1, 0x3F1, 1, 0xFFFFFFB0u}, {0x3F2, 0x3F2, 1, 0x7u}, {0x3F3, 0x3F3, 1, 0xFFFFFF8Cu}, {0x3F5, 0x3F5, 1, 0xFFFFFFA0u},
    {0x3F8, 0x3F8, 1, 0xFFFFFFFFu}, {0x3FB, 0x3FB, 1, 0xFFFFFFFFu}, {0x430, 0x44F, 1, 0xFFFFFFE0u}, {0x450, 0x45F, 1, 0xFFFFFFB0u},
    {0x461, 0x481, 2, 0xFFFFFFFFu}, {0x48B, 0x4BF, 2, 0xFFFFFFFFu}, {0x4C2, 0x4CE, 2, 0xFFFFFFFFu}, {0x4CF, 0x4CF, 1, 0xFFFFFFF1u},
    {0x4D1, 0x52F, 2, 0xFFFFFFFFu}, {0x561, 0x586, 1, 0xFFFFFFD0u}, {0x10D0, 0x10FA, 1, 0xBC0u}, {0x10FD, 0x10FF, 1, 0xBC0u},
    {0x13F8, 0x13FD, 1, 0xFFFFFFF8u}, {0x1C80, 0x1C80, 1, 0xFFFFE792u}, {0x1C81, 0x1C81, 1, 0xFFFFE793u}, {0x1C82, 0x1C82, 1, 0xFFFFE79Cu},
    {0x1C83, 0x1C84, 1, 0xFFFFE79Eu}, {0x1C85, 0x1C85, 1, 0xFFFFE79Du}, {0x1C86, 0x1C86, 1, 0xFFFFE7A4u}, {0x1C87, 0x1C87, 1, 0xFFFFE7DBu},
    {0x1C88, 0x1C88, 1, 0x89C2u}, {0x1D79, 0x1D79, 1, 0x8A04u}, {0x1D7D, 0x1D7D, 1, 0xEE6u}, {0x1D8E, 0x1D8E, 1, 0x8A38u},
    {0x1E01, 0x1E95, 2, 0xFFFFFFFFu}, {0x1E9B, 0x1E9B, 1, 0xFFFFFFC5u}, {0x1EA1, 0x1EFF, 2, 0xFFFFFFFFu}, {0x1F00, 0x1F07, 1, 0x8u},
    {0x1F10, 0x1F15, 1, 0x8u}, {0x1F20, 0x1F27, 1, 0x8u}, {0x1F30, 0x1F37, 1, 0x8u}, {0x1F40, 0x1F45, 1, 0x8u},
    {0x1F51, 0x1F57, 2, 0x8u}, {0x1F60, 0x1F67, 1, 0x8u}, {0x1F70, 0x1F71, 1, 0x4Au}, {0x1F72, 0x1F75, 1, 0x56u},
    {0x1F76, 0x1F77, 1, 0x64u}, {0x1F78, 0x1F79, 1, 0x80u}, {0x1F7A, 0x1F7B, 1, 0x70u}, {0x1F7C, 0x1F7D, 1, 0x7Eu},
    {0x1FB0, 0x1FB1, 1, 0x8u}, {0x1FBE, 0x1FBE, 1, 0xFFFFE3DBu}, {0x1FD0, 0x1FD1, 1, 0x8u}, {0x1FE0, 0x1FE1, 1, 0x8u},
    {0x1FE5, 0x1FE5, 1, 0x7u}, {0x214E, 0x214E, 1, 0xFFFFFFE4u}, {0x2170, 0x217F, 1, 0xFFFFFFF0u}, {0x2184, 0x2184, 1, 0xFFFFFFFFu},
    {0x24D0, 0x24E9, 1, 0xFFFFFFE6u}, {0x2C30, 0x2C5F, 1, 0xFFFFFFD0u}, {0x2C61, 0x2C61, 1, 0xFFFFFFFFu}, {0x2C65, 0x2C65, 1, 0xFFFFD5D5u},
    {0x2C66, 0x2C66, 1, 0xFFFFD5D8u}, {0x2C68, 0x2C6C, 2, 0xFFFFFFFFu}, {0x2C73, 0x2C73, 1, 0xFFFFFFFFu}, {0x2C76, 0x2C76, 1, 0xFFFFFFFFu},
    {0x2C81, 0x2CE3, 2, 0xFFFFFFFFu}, {0x2CEC, 0x2CEE, 2, 0xFFFFFFFFu}, {0x2CF3, 0x2CF3, 1, 0xFFFFFFFFu}, {0x2D00, 0x2D25, 1, 0xFFFFE3A0u},
    {0x2D27, 0x2D27, 1, 0xFFFFE3A0u}, {0x2D2D, 0x2D2D, 1, 0xFFFFE3A0u}, {0xA641, 0xA66D, 2, 0xFFFFFFFFu}, {0xA681, 0xA69B, 2, 0xFFFFFFFFu},
    {0xA723, 0xA72F, 2, 0xFFFFFFFFu}, {0xA733, 0xA76F, 2, 0xFFFFFFFFu}, {0xA77A, 0xA77C, 2, 0xFFFFFFFFu}, {0xA77F, 0xA787, 2, 0xFFFFFFFFu},
    {0xA78C, 0xA78C, 1, 0xFFFFFFFFu}, {0xA791, 0xA793, 2, 0xFFFFFFFFu}, {0xA794, 0xA794, 1, 0x30u}, {0xA797, 0xA7A9, 2, 0xFFFFFFFFu},
    {0xA7B5, 0xA7C3, 2, 0xFFFFFFFFu}, {0xA7C8, 0xA7CA, 2, 0xFFFFFFFFu}, {0xA7D1, 0xA7D1, 1, 0xFFFFFFFFu}, {0xA7D7, 0xA7D9, 2, 0xFFFFFFFFu},
    {0xA7F6, 0xA7F6, 1, 0xFFFFFFFFu}, {0xAB53, 0xAB53, 1, 0xFFFFFC60u}, {0xAB70, 0xABBF, 1, 0xFFFF6830u}, {0xFF41, 0xFF5A, 1, 0xFFFFFFE0u},
    {0x10428, 0x1044F, 1, 0xFFFFFFD8u}, {0x104D8, 0x104FB, 1, 0xFFFFFFD8u}, {0x10597, 0x105A1, 1, 0xFFFFFFD9u}, {0x105A3, 0x105B1, 1, 0xFFFFFFD9u},
    {0x105B3, 0x105B9, 1, 0xFFFFFFD9u}, {0x105BB, 0x105BC, 1, 0xFFFFFFD9u}, {0x10CC0, 0x10CF2, 1, 0xFFFFFFC0u}, {0x118C0, 0x118DF, 1, 0xFFFFFFE0u},
    {0x16E60, 0x16E7F, 1, 0xFFFFFFE0u}, {0x1E922, 0x1E943, 1, 0xFFFFFFDEu},
};
static const uint32_t _pf_case_lower_simple[][4] = {
    {0x41, 0x5A, 1, 0x20u}, {0xC0, 0xD6, 1, 0x20u}, {0xD8, 0xDE, 1, 0x20u}, {0x100, 0x12E, 2, 0x1u},
    {0x132, 0x136, 2, 0x1u}, {0x139, 0x147, 2, 0x1u}, {0x14A, 0x176, 2, 0x1u}, {0x178, 0x178, 1, 0xFFFFFF87u},
    {0x179, 0x17D, 2, 0x1u}, {0x181, 0x181, 1, 0xD2u}, {0x182, 0x184, 2, 0x1u}, {0x186, 0x186, 1, 0xCEu},
    {0x187, 0x187, 1, 0x1u}, {0x189, 0x18A, 1, 0xCDu}, {0x18B, 0x18B, 1, 0x1u}, {0x18E, 0x18E, 1, 0x4Fu},
    {0x18F, 0x18F, 1, 0xCAu}, {0x190, 0x190, 1, 0xCBu}, {0x191, 0x191, 1, 0x1u}, {0x193, 0x193, 1, 0xCDu},
    {0x194, 0x194, 1, 0xCFu}, {0x196, 0x196, 1, 0xD3u}, {0x197, 0x197, 1, 0xD1u}, {0x198, 0x198, 1, 0x1u},
    {0x19C, 0x19C, 1, 0xD3u}, {0x19D, 0x19D, 1, 0xD5u}, {0x19F, 0x19F, 1, 0xD6u}, {0x1A0, 0x1A4, 2, 0x1u},
    {0x1A6, 0x1A6, 1, 0xDAu}, {0x1A7, 0x1A7, 1, 0x1u}, {0x1A9, 0x1A9, 1, 0xDAu}, {0x1AC, 0x1AC, 1, 0x1u},
    {0x1AE, 0x1AE, 1, 0xDAu}, {0x1AF, 0x1AF, 1, 0x1u}, {0x1B1, 0x1B2, 1, 0xD9u}, {0x1B3, 0x1B5, 2, 0x1u},
    {0x1B7, 0x1B7, 1, 0xDBu}, {0x1B8, 0x1B8, 1, 0x1u}, {0x1BC, 0x1BC, 1, 0x1u}, {0x1C4, 0x1C4, 1, 0x2u},
    {0x1C5, 0x1C5, 1, 0x1u}, {0x1C7, 0x1C7, 1, 0x2u}, {0x1C8, 0x1C8, 1, 0x1u}, {0x1CA, 0x1CA, 1, 0x2u},
    {0x1CB, 0x1DB, 2, 0x1u}, {0x1DE, 0x1EE, 2, 0x1u}, {0x1F1, 0x1F1, 1, 0x2u}, {0x1F2, 0x1F4, 2, 0x1u},
    {0x1F6, 0x1F6, 1, 0xFFFFFF9Fu}, {0x1F7, 0x1F7, 1, 0xFFFFFFC8u}, {0x1F8, 0x21E, 2, 0x1u}, {0x220, 0x220, 1, 0xFFFFFF7Eu},
    {0x222, 0x232, 2, 0x1u}, {0x23A, 0x23A, 1, 0x2A2Bu}, {0x23B, 0x23B, 1, 0x1u}, {0x23D, 0x23D, 1, 0xFFFFFF5Du},
    {0x23E, 0x23E, 1, 0x2A28u}, {0x241, 0x241, 1, 0x1u}, {0x243, 0x243, 1, 0xFFFFFF3Du}, {0x244, 0x244, 1, 0x45u},
    {0x245, 0x245, 1, 0x47u}, {0x246, 0x24E, 2, 0x1u}, {0x370, 0x372, 2, 0x1u}, {0x376, 0x376, 1, 0x1u},
    {0x37F, 0x37F, 1, 0x74u}, {0x386, 0x386, 1, 0x26u}, {0x388, 0x38A, 1, 0x25u}, {0x38C, 0x38C, 1, 0x40u},
    {0x38E, 0x38F, 1, 0x3Fu}, {0x391, 0x3A1, 1, 0x20u}, {0x3A3, 0x3AB, 1, 0x20u}, {0x3CF, 0x3CF, 1, 0x8u},
    {0x3D8, 0x3EE, 2, 0x1u}, {0x3F4, 0x3F4, 1, 0xFFFFFFC4u}, {0x3F7, 0x3F7, 1, 0x1u}, {0x3F9, 0x3F9, 1, 0xFFFFFFF9u},
    {0x3FA, 0x3FA, 1, 0x1u}, {0x3FD, 0x3FF, 1, 0xFFFFFF7Eu}, {0x400, 0x40F, 1, 0x50u}, {0x410, 0x42F, 1, 0x20u},
    {0x460, 0x480, 2, 0x1u}, {0x48A, 0x4BE, 2, 0x1u}, {0x4C0, 0x4C0, 1, 0xFu}, {0x4C1, 0x4CD, 2, 0x1u},
    {0x4D0, 0x52E, 2, 0x1u}, {0x531, 0x556, 1, 0x30u}, {0x10A0, 0x10C5, 1, 0x1C60u}, {0x10C7, 0x10C7, 1, 0x1C60u},
    {0x10CD, 0x10CD, 1, 0x1C60u}, {0x13A0, 0x13EF, 1, 0x97D0u}, {0x13F0, 0x13F5, 1, 0x8u}, {0x1C90, 0x1CBA, 1, 0xFFFFF440u},
    {0x1CBD, 0x1CBF, 1, 0xFFFFF440u}, {0x1E00, 0x1E94, 2, 0x1u}, {0x1E9E, 0x1E9E, 1, 0xFFFFE241u}, {0x1EA0, 0x1EFE, 2, 0x1u},
    {0x1F08, 0x1F0F, 1, 0xFFFFFFF8u}, {0x1F18, 0x1F1D, 1, 0xFFFFFFF8u}, {0x1F28, 0x1F2F, 1, 0xFFFFFFF8u}, {0x1F38, 0x1F3F, 1, 0xFFFFFFF8u},
    {0x1F48, 0x1F4D, 1, 0xFFFFFFF8u}, {0x1F59, 0x1F5F, 2, 0xFFFFFFF8u}, {0x1F68, 0x1F6F, 1, 0xFFFFFFF8u}, {0x1F88, 0x1F8F, 1, 0xFFFFFFF8u},
    {0x1F98, 0x1F9F, 1, 0xFFFFFFF8u}, {0x1FA8, 0x1FAF, 1, 0xFFFFFFF8u}, {0x1FB8, 0x1FB9, 1, 0xFFFFFFF8u}, {0x1FBA, 0x1FBB, 1, 0xFFFFFFB6u},
    {0x1FBC, 0x1FBC, 1, 0xFFFFFFF7u}, {0x1FC8, 0x1FCB, 1, 0xFFFFFFAAu}, {0x1FCC, 0x1FCC, 1, 0xFFFFFFF7u}, {0x1FD8, 0x1FD9, 1, 0xFFFFFFF8u},
    {0x1FDA, 0x1FDB, 1, 0xFFFFFF9Cu}, {0x1FE8, 0x1FE9, 1, 0xFFFFFFF8u}, {0x1FEA, 0x1FEB, 1, 0xFFFFFF90u}, {0x1FEC, 0x1FEC, 1, 0xFFFFFFF9u},
    {0x1FF8, 0x1FF9, 1, 0xFFFFFF80u}, {0x1FFA, 0x1FFB, 1, 0xFFFFFF82u}, {0x1FFC, 0x1FFC, 1, 0xFFFFFFF7u}, {0x2126, 0x2126, 1, 0xFFFFE2A3u},
    {0x212A, 0x212A, 1, 0xFFFFDF41u}, {0x212B, 0x212B, 1, 0xFFFFDFBAu}, {0x2132, 0x2132, 1, 0x1Cu}, {0x2160, 0x216F, 1, 0x10u},
    {0x2183, 0x2183, 1, 0x1u}, {0x24B6, 0x24CF, 1, 0x1Au}, {0x2C00, 0x2C2F, 1, 0x30u}, {0x2C60, 0x2C60, 1, 0x1u},
    {0x2C62, 0x2C62, 1, 0xFFFFD609u}, {0x2C63, 0x2C63, 1, 0xFFFFF11Au}, {0x2C64, 0x2C64, 1, 0xFFFFD619u}, {0x2C67, 0x2C6B, 2, 0x1u},
    {0x2C6D, 0x2C6D, 1, 0xFFFFD5E4u}, {0x2C6E, 0x2C6E, 1, 0xFFFFD603u}, {0x2C6F, 0x2C6F, 1, 0xFFFFD5E1u}, {0x2C70, 0x2C70, 1, 0xFFFFD5E2u},
    {0x2C72, 0x2C72, 1, 0x1u}, {0x2C75, 0x2C75, 1, 0x1u}, {0x2C7E, 0x2C7F, 1, 0xFFFFD5C1u}, {0x2C80, 0x2CE2, 2, 0x1u},
    {0x2CEB, 0x2CED, 2, 0x1u}, {0x2CF2, 0x2CF2, 1, 0x1u}, {0xA640, 0xA66C, 2, 0x1u}, {0xA680, 0xA69A, 2, 0x1u},
    {0xA722, 0xA72E, 2, 0x1u}, {0xA732, 0xA76E, 2, 0x1u}, {0xA779, 0xA77B, 2, 0x1u}, {0xA77D, 0xA77D, 1, 0xFFFF75FCu},
    {0xA77E, 0xA786, 2, 0x1u}, {0xA78B, 0xA78B, 1, 0x1u}, {0xA78D, 0xA78D, 1, 0xFFFF5AD8u}, {0xA790, 0xA792, 2, 0x1u},
    {0xA796, 0xA7A8, 2, 0x1u}, {0xA7AA, 0xA7AA, 1, 0xFFFF5ABCu}, {0xA7AB, 0xA7AB, 1, 0xFFFF5AB1u}, {0xA7AC, 0xA7AC, 1, 0xFFFF5AB5u},
    {0xA7AD, 0xA7AD, 1, 0xFFFF5ABFu}, {0xA7AE, 0xA7AE, 1, 0xFFFF5ABCu}, {0xA7B0, 0xA7B0, 1, 0xFFFF5AEEu}, {0xA7B1, 0xA7B1, 1, 0xFFFF5AD6u},
    {0xA7B2, 0xA7B2, 1, 0xFFFF5AEBu}, {0xA7B3, 0xA7B3, 1, 0x3A0u}, {0xA7B4, 0xA7C2, 2, 0x1u}, {0xA7C4, 0xA7C4, 1, 0xFFFFFFD0u},
    {0xA7C5, 0xA7C5, 1, 0xFFFF5ABDu}, {0xA7C6, 0xA7C6, 1, 0xFFFF75C8u}, {0xA7C7, 0xA7C9, 2, 0x1u}, {0xA7D0, 0xA7D0, 1, 0x1u},
    {0xA7D6, 0xA7D8, 2, 0x1u}, {0xA7F5, 0xA7F5, 1, 0x1u}, {0xFF21, 0xFF3A, 1, 0x20u}, {0x10400, 0x10427, 1, 0x28u},
    {0x104B0, 0x104D3, 1, 0x28u}, {0x10570, 0x1057A, 1, 0x27u}, {0x1057C, 0x1058A, 1, 0x27u}, {0x1058C, 0x10592, 1, 0x27u},
    {0x10594, 0x10595, 1, 0x27u}, {0x10C80, 0x10CB2, 1, 0x40u}, {0x118A0, 0x118BF, 1, 0x20u}, {0x16E40, 0x16E5F, 1, 0x20u},
    {0x1E900, 0x1E921, 1, 0x22u},
};
// Full mappings that give more than one code point: {code point, count, c0, c1, c2}.
// A code point listed here is looked up here first.
static const uint32_t _pf_case_upper_full[][5] = {
    {0xDF, 2, 0x53, 0x53, 0x0},
    {0x149, 2, 0x2BC, 0x4E, 0x0},
    {0x1F0, 2, 0x4A, 0x30C, 0x0},
    {0x390, 3, 0x399, 0x308, 0x301},
    {0x3B0, 3, 0x3A5, 0x308, 0x301},
    {0x587, 2, 0x535, 0x552, 0x0},
    {0x1E96, 2, 0x48, 0x331, 0x0},
    {0x1E97, 2, 0x54, 0x308, 0x0},
    {0x1E98, 2, 0x57, 0x30A, 0x0},
    {0x1E99, 2, 0x59, 0x30A, 0x0},
    {0x1E9A, 2, 0x41, 0x2BE, 0x0},
    {0x1F50, 2, 0x3A5, 0x313, 0x0},
    {0x1F52, 3, 0x3A5, 0x313, 0x300},
    {0x1F54, 3, 0x3A5, 0x313, 0x301},
    {0x1F56, 3, 0x3A5, 0x313, 0x342},
    {0x1F80, 2, 0x1F08, 0x399, 0x0},
    {0x1F81, 2, 0x1F09, 0x399, 0x0},
    {0x1F82, 2, 0x1F0A, 0x399, 0x0},
    {0x1F83, 2, 0x1F0B, 0x399, 0x0},
    {0x1F84, 2, 0x1F0C, 0x399, 0x0},
    {0x1F85, 2, 0x1F0D, 0x399, 0x0},
    {0x1F86, 2, 0x1F0E, 0x399, 0x0},
    {0x1F87, 2, 0x1F0F, 0x399, 0x0},
    {0x1F88, 2, 0x1F08, 0x399, 0x0},
    {0x1F89, 2, 0x1F09, 0x399, 0x0},
    {0x1F8A, 2, 0x1F0A, 0x399, 0x0},
    {0x1F8B, 2, 0x1F0B, 0x399, 0x0},
    {0x1F8C, 2, 0x1F0C, 0x399, 0x0},
    {0x1F8D, 2, 0x1F0D, 0x399, 0x0},
    {0x1F8E, 2, 0x1F0E, 0x399, 0x0},
    {0x1F8F, 2, 0x1F0F, 0x399, 0x0},
    {0x1F90, 2, 0x1F28, 0x399, 0x0},
    {0x1F91, 2, 0x1F29, 0x399, 0x0},
    {0x1F92, 2, 0x1F2A, 0x399, 0x0},
    {0x1F93, 2, 0x1F2B, 0x399, 0x0},
    {0x1F94, 2, 0x1F2C, 0x399, 0x0},
    {0x1F95, 2, 0x1F2D, 0x399, 0x0},
    {0x1F96, 2, 0x1F2E, 0x399, 0x0},
    {0x1F97, 2, 0x1F2F, 0x399, 0x0},
    {0x1F98, 2, 0x1F28, 0x399, 0x0},
    {0x1F99, 2, 0x1F29, 0x399, 0x0},
    {0x1F9A, 2, 0x1F2A, 0x399, 0x0},
    {0x1F9B, 2, 0x1F2B, 0x399, 0x0},
    {0x1F9C, 2, 0x1F2C, 0x399, 0x0},
    {0x1F9D, 2, 0x1F2D, 0x399, 0x0},
    {0x1F9E, 2, 0x1F2E, 0x399, 0x0},
    {0x1F9F, 2, 0x1F2F, 0x399, 0x0},
    {0x1FA0, 2, 0x1F68, 0x399, 0x0},
    {0x1FA1, 2, 0x1F69, 0x399, 0x0},
    {0x1FA2, 2, 0x1F6A, 0x399, 0x0},
    {0x1FA3, 2, 0x1F6B, 0x399, 0x0},
    {0x1FA4, 2, 0x1F6C, 0x399, 0x0},
    {0x1FA5, 2, 0x1F6D, 0x399, 0x0},
    {0x1FA6, 2, 0x1F6E, 0x399, 0x0},
    {0x1FA7, 2, 0x1F6F, 0x399, 0x0},
    {0x1FA8, 2, 0x1F68, 0x399, 0x0},
    {0x1FA9, 2, 0x1F69, 0x399, 0x0},
    {0x1FAA, 2, 0x1F6A, 0x399, 0x0},
    {0x1FAB, 2, 0x1F6B, 0x399, 0x0},
    {0x1FAC, 2, 0x1F6C, 0x399, 0x0},
    {0x1FAD, 2, 0x1F6D, 0x399, 0x0},
    {0x1FAE, 2, 0x1F6E, 0x399, 0x0},
    {0x1FAF, 2, 0x1F6F, 0x399, 0x0},
    {0x1FB2, 2, 0x1FBA, 0x399, 0x0},
    {0x1FB3, 2, 0x391, 0x399, 0x0},
    {0x1FB4, 2, 0x386, 0x399, 0x0},
    {0x1FB6, 2, 0x391, 0x342, 0x0},
    {0x1FB7, 3, 0x391, 0x342, 0x399},
    {0x1FBC, 2, 0x391, 0x399, 0x0},
    {0x1FC2, 2, 0x1FCA, 0x399, 0x0},
    {0x1FC3, 2, 0x397, 0x399, 0x0},
    {0x1FC4, 2, 0x389, 0x399, 0x0},
    {0x1FC6, 2, 0x397, 0x342, 0x0},
    {0x1FC7, 3, 0x397, 0x342, 0x399},
    {0x1FCC, 2, 0x397, 0x399, 0x0},
    {0x1FD2, 3, 0x399, 0x308, 0x300},
    {0x1FD3, 3, 0x399, 0x308, 0x301},
    {0x1FD6, 2, 0x399, 0x342, 0x0},
    {0x1FD7, 3, 0x399, 0x308, 0x342},
    {0x1FE2, 3, 0x3A5, 0x308, 0x300},
    {0x1FE3, 3, 0x3A5, 0x308, 0x301},
    {0x1FE4, 2, 0x3A1, 0x313, 0x0},
    {0x1FE6, 2, 0x3A5, 0x342, 0x0},
    {0x1FE7, 3, 0x3A5, 0x308, 0x342},
    {0x1FF2, 2, 0x1FFA, 0x399, 0x0},
    {0x1FF3, 2, 0x3A9, 0x399, 0x0},
    {0x1FF4, 2, 0x38F, 0x399, 0x0},
    {0x1FF6, 2, 0x3A9, 0x342, 0x0},
    {0x1FF7, 3, 0x3A9, 0x342, 0x399},
    {0x1FFC, 2, 0x3A9, 0x399, 0x0},
    {0xFB00, 2, 0x46, 0x46, 0x0},
    {0xFB01, 2, 0x46, 0x49, 0x0},
    {0xFB02, 2, 0x46, 0x4C, 0x0},
    {0xFB03, 3, 0x46, 0x46, 0x49},
    {0xFB04, 3, 0x46, 0x46, 0x4C},
    {0xFB05, 2, 0x53, 0x54, 0x0},
    {0xFB06, 2, 0x53, 0x54, 0x0},
    {0xFB13, 2, 0x544, 0x546, 0x0},
    {0xFB14, 2, 0x544, 0x535, 0x0},
    {0xFB15, 2, 0x544, 0x53B, 0x0},
    {0xFB16, 2, 0x54E, 0x546, 0x0},
    {0xFB17, 2, 0x544, 0x53D, 0x0},
};
static const uint32_t _pf_case_lower_full[][5] = {
    {0x130, 2, 0x69, 0x307, 0x0},
};
// Ranges {first, last} of Cased and of Case_Ignorable code points: the final sigma rule reads them.
static const uint32_t _pf_case_cased[][2] = {
    {0x41, 0x5A}, {0x61, 0x7A}, {0xAA, 0xAA}, {0xB5, 0xB5}, {0xBA, 0xBA}, {0xC0, 0xD6},
    {0xD8, 0xF6}, {0xF8, 0x1BA}, {0x1BC, 0x1BF}, {0x1C4, 0x293}, {0x295, 0x2B8}, {0x2C0, 0x2C1},
    {0x2E0, 0x2E4}, {0x345, 0x345}, {0x370, 0x373}, {0x376, 0x377}, {0x37A, 0x37D}, {0x37F, 0x37F},
    {0x386, 0x386}, {0x388, 0x38A}, {0x38C, 0x38C}, {0x38E, 0x3A1}, {0x3A3, 0x3F5}, {0x3F7, 0x481},
    {0x48A, 0x52F}, {0x531, 0x556}, {0x560, 0x588}, {0x10A0, 0x10C5}, {0x10C7, 0x10C7}, {0x10CD, 0x10CD},
    {0x10D0, 0x10FA}, {0x10FC, 0x10FF}, {0x13A0, 0x13F5}, {0x13F8, 0x13FD}, {0x1C80, 0x1C88}, {0x1C90, 0x1CBA},
    {0x1CBD, 0x1CBF}, {0x1D00, 0x1DBF}, {0x1E00, 0x1F15}, {0x1F18, 0x1F1D}, {0x1F20, 0x1F45}, {0x1F48, 0x1F4D},
    {0x1F50, 0x1F57}, {0x1F59, 0x1F59}, {0x1F5B, 0x1F5B}, {0x1F5D, 0x1F5D}, {0x1F5F, 0x1F7D}, {0x1F80, 0x1FB4},
    {0x1FB6, 0x1FBC}, {0x1FBE, 0x1FBE}, {0x1FC2, 0x1FC4}, {0x1FC6, 0x1FCC}, {0x1FD0, 0x1FD3}, {0x1FD6, 0x1FDB},
    {0x1FE0, 0x1FEC}, {0x1FF2, 0x1FF4}, {0x1FF6, 0x1FFC}, {0x2071, 0x2071}, {0x207F, 0x207F}, {0x2090, 0x209C},
    {0x2102, 0x2102}, {0x2107, 0x2107}, {0x210A, 0x2113}, {0x2115, 0x2115}, {0x2119, 0x211D}, {0x2124, 0x2124},
    {0x2126, 0x2126}, {0x2128, 0x2128}, {0x212A, 0x212D}, {0x212F, 0x2134}, {0x2139, 0x2139}, {0x213C, 0x213F},
    {0x2145, 0x2149}, {0x214E, 0x214E}, {0x2160, 0x217F}, {0x2183, 0x2184}, {0x24B6, 0x24E9}, {0x2C00, 0x2CE4},
    {0x2CEB, 0x2CEE}, {0x2CF2, 0x2CF3}, {0x2D00, 0x2D25}, {0x2D27, 0x2D27}, {0x2D2D, 0x2D2D}, {0xA640, 0xA66D},
    {0xA680, 0xA69D}, {0xA722, 0xA787}, {0xA78B, 0xA78E}, {0xA790, 0xA7CA}, {0xA7D0, 0xA7D1}, {0xA7D3, 0xA7D3},
    {0xA7D5, 0xA7D9}, {0xA7F2, 0xA7F6}, {0xA7F8, 0xA7FA}, {0xAB30, 0xAB5A}, {0xAB5C, 0xAB69}, {0xAB70, 0xABBF},
    {0xFB00, 0xFB06}, {0xFB13, 0xFB17}, {0xFF21, 0xFF3A}, {0xFF41, 0xFF5A}, {0x10400, 0x1044F}, {0x104B0, 0x104D3},
    {0x104D8, 0x104FB}, {0x10570, 0x1057A}, {0x1057C, 0x1058A}, {0x1058C, 0x10592}, {0x10594, 0x10595}, {0x10597, 0x105A1},
    {0x105A3, 0x105B1}, {0x105B3, 0x105B9}, {0x105BB, 0x105BC}, {0x10780, 0x10780}, {0x10783, 0x10785}, {0x10787, 0x107B0},
    {0x107B2, 0x107BA}, {0x10C80, 0x10CB2}, {0x10CC0, 0x10CF2}, {0x118A0, 0x118DF}, {0x16E40, 0x16E7F}, {0x1D400, 0x1D454},
    {0x1D456, 0x1D49C}, {0x1D49E, 0x1D49F}, {0x1D4A2, 0x1D4A2}, {0x1D4A5, 0x1D4A6}, {0x1D4A9, 0x1D4AC}, {0x1D4AE, 0x1D4B9},
    {0x1D4BB, 0x1D4BB}, {0x1D4BD, 0x1D4C3}, {0x1D4C5, 0x1D505}, {0x1D507, 0x1D50A}, {0x1D50D, 0x1D514}, {0x1D516, 0x1D51C},
    {0x1D51E, 0x1D539}, {0x1D53B, 0x1D53E}, {0x1D540, 0x1D544}, {0x1D546, 0x1D546}, {0x1D54A, 0x1D550}, {0x1D552, 0x1D6A5},
    {0x1D6A8, 0x1D6C0}, {0x1D6C2, 0x1D6DA}, {0x1D6DC, 0x1D6FA}, {0x1D6FC, 0x1D714}, {0x1D716, 0x1D734}, {0x1D736, 0x1D74E},
    {0x1D750, 0x1D76E}, {0x1D770, 0x1D788}, {0x1D78A, 0x1D7A8}, {0x1D7AA, 0x1D7C2}, {0x1D7C4, 0x1D7CB}, {0x1DF00, 0x1DF09},
    {0x1DF0B, 0x1DF1E}, {0x1DF25, 0x1DF2A}, {0x1E030, 0x1E06D}, {0x1E900, 0x1E943}, {0x1F130, 0x1F149}, {0x1F150, 0x1F169},
    {0x1F170, 0x1F189},
};
static const uint32_t _pf_case_ignorable[][2] = {
    {0x27, 0x27}, {0x2E, 0x2E}, {0x3A, 0x3A}, {0x5E, 0x5E}, {0x60, 0x60}, {0xA8, 0xA8},
    {0xAD, 0xAD}, {0xAF, 0xAF}, {0xB4, 0xB4}, {0xB7, 0xB8}, {0x2B0, 0x36F}, {0x374, 0x375},
    {0x37A, 0x37A}, {0x384, 0x385}, {0x387, 0x387}, {0x483, 0x489}, {0x559, 0x559}, {0x55F, 0x55F},
    {0x591, 0x5BD}, {0x5BF, 0x5BF}, {0x5C1, 0x5C2}, {0x5C4, 0x5C5}, {0x5C7, 0x5C7}, {0x5F4, 0x5F4},
    {0x600, 0x605}, {0x610, 0x61A}, {0x61C, 0x61C}, {0x640, 0x640}, {0x64B, 0x65F}, {0x670, 0x670},
    {0x6D6, 0x6DD}, {0x6DF, 0x6E8}, {0x6EA, 0x6ED}, {0x70F, 0x70F}, {0x711, 0x711}, {0x730, 0x74A},
    {0x7A6, 0x7B0}, {0x7EB, 0x7F5}, {0x7FA, 0x7FA}, {0x7FD, 0x7FD}, {0x816, 0x82D}, {0x859, 0x85B},
    {0x888, 0x888}, {0x890, 0x891}, {0x898, 0x89F}, {0x8C9, 0x902}, {0x93A, 0x93A}, {0x93C, 0x93C},
    {0x941, 0x948}, {0x94D, 0x94D}, {0x951, 0x957}, {0x962, 0x963}, {0x971, 0x971}, {0x981, 0x981},
    {0x9BC, 0x9BC}, {0x9C1, 0x9C4}, {0x9CD, 0x9CD}, {0x9E2, 0x9E3}, {0x9FE, 0x9FE}, {0xA01, 0xA02},
    {0xA3C, 0xA3C}, {0xA41, 0xA42}, {0xA47, 0xA48}, {0xA4B, 0xA4D}, {0xA51, 0xA51}, {0xA70, 0xA71},
    {0xA75, 0xA75}, {0xA81, 0xA82}, {0xABC, 0xABC}, {0xAC1, 0xAC5}, {0xAC7, 0xAC8}, {0xACD, 0xACD},
    {0xAE2, 0xAE3}, {0xAFA, 0xAFF}, {0xB01, 0xB01}, {0xB3C, 0xB3C}, {0xB3F, 0xB3F}, {0xB41, 0xB44},
    {0xB4D, 0xB4D}, {0xB55, 0xB56}, {0xB62, 0xB63}, {0xB82, 0xB82}, {0xBC0, 0xBC0}, {0xBCD, 0xBCD},
    {0xC00, 0xC00}, {0xC04, 0xC04}, {0xC3C, 0xC3C}, {0xC3E, 0xC40}, {0xC46, 0xC48}, {0xC4A, 0xC4D},
    {0xC55, 0xC56}, {0xC62, 0xC63}, {0xC81, 0xC81}, {0xCBC, 0xCBC}, {0xCBF, 0xCBF}, {0xCC6, 0xCC6},
    {0xCCC, 0xCCD}, {0xCE2, 0xCE3}, {0xD00, 0xD01}, {0xD3B, 0xD3C}, {0xD41, 0xD44}, {0xD4D, 0xD4D},
    {0xD62, 0xD63}, {0xD81, 0xD81}, {0xDCA, 0xDCA}, {0xDD2, 0xDD4}, {0xDD6, 0xDD6}, {0xE31, 0xE31},
    {0xE34, 0xE3A}, {0xE46, 0xE4E}, {0xEB1, 0xEB1}, {0xEB4, 0xEBC}, {0xEC6, 0xEC6}, {0xEC8, 0xECE},
    {0xF18, 0xF19}, {0xF35, 0xF35}, {0xF37, 0xF37}, {0xF39, 0xF39}, {0xF71, 0xF7E}, {0xF80, 0xF84},
    {0xF86, 0xF87}, {0xF8D, 0xF97}, {0xF99, 0xFBC}, {0xFC6, 0xFC6}, {0x102D, 0x1030}, {0x1032, 0x1037},
    {0x1039, 0x103A}, {0x103D, 0x103E}, {0x1058, 0x1059}, {0x105E, 0x1060}, {0x1071, 0x1074}, {0x1082, 0x1082},
    {0x1085, 0x1086}, {0x108D, 0x108D}, {0x109D, 0x109D}, {0x10FC, 0x10FC}, {0x135D, 0x135F}, {0x1712, 0x1714},
    {0x1732, 0x1733}, {0x1752, 0x1753}, {0x1772, 0x1773}, {0x17B4, 0x17B5}, {0x17B7, 0x17BD}, {0x17C6, 0x17C6},
    {0x17C9, 0x17D3}, {0x17D7, 0x17D7}, {0x17DD, 0x17DD}, {0x180B, 0x180F}, {0x1843, 0x1843}, {0x1885, 0x1886},
    {0x18A9, 0x18A9}, {0x1920, 0x1922}, {0x1927, 0x1928}, {0x1932, 0x1932}, {0x1939, 0x193B}, {0x1A17, 0x1A18},
    {0x1A1B, 0x1A1B}, {0x1A56, 0x1A56}, {0x1A58, 0x1A5E}, {0x1A60, 0x1A60}, {0x1A62, 0x1A62}, {0x1A65, 0x1A6C},
    {0x1A73, 0x1A7C}, {0x1A7F, 0x1A7F}, {0x1AA7, 0x1AA7}, {0x1AB0, 0x1ACE}, {0x1B00, 0x1B03}, {0x1B34, 0x1B34},
    {0x1B36, 0x1B3A}, {0x1B3C, 0x1B3C}, {0x1B42, 0x1B42}, {0x1B6B, 0x1B73}, {0x1B80, 0x1B81}, {0x1BA2, 0x1BA5},
    {0x1BA8, 0x1BA9}, {0x1BAB, 0x1BAD}, {0x1BE6, 0x1BE6}, {0x1BE8, 0x1BE9}, {0x1BED, 0x1BED}, {0x1BEF, 0x1BF1},
    {0x1C2C, 0x1C33}, {0x1C36, 0x1C37}, {0x1C78, 0x1C7D}, {0x1CD0, 0x1CD2}, {0x1CD4, 0x1CE0}, {0x1CE2, 0x1CE8},
    {0x1CED, 0x1CED}, {0x1CF4, 0x1CF4}, {0x1CF8, 0x1CF9}, {0x1D2C, 0x1D6A}, {0x1D78, 0x1D78}, {0x1D9B, 0x1DFF},
    {0x1FBD, 0x1FBD}, {0x1FBF, 0x1FC1}, {0x1FCD, 0x1FCF}, {0x1FDD, 0x1FDF}, {0x1FED, 0x1FEF}, {0x1FFD, 0x1FFE},
    {0x200B, 0x200F}, {0x2018, 0x2019}, {0x2024, 0x2024}, {0x2027, 0x2027}, {0x202A, 0x202E}, {0x2060, 0x2064},
    {0x2066, 0x206F}, {0x2071, 0x2071}, {0x207F, 0x207F}, {0x2090, 0x209C}, {0x20D0, 0x20F0}, {0x2C7C, 0x2C7D},
    {0x2CEF, 0x2CF1}, {0x2D6F, 0x2D6F}, {0x2D7F, 0x2D7F}, {0x2DE0, 0x2DFF}, {0x2E2F, 0x2E2F}, {0x3005, 0x3005},
    {0x302A, 0x302D}, {0x3031, 0x3035}, {0x303B, 0x303B}, {0x3099, 0x309E}, {0x30FC, 0x30FE}, {0xA015, 0xA015},
    {0xA4F8, 0xA4FD}, {0xA60C, 0xA60C}, {0xA66F, 0xA672}, {0xA674, 0xA67D}, {0xA67F, 0xA67F}, {0xA69C, 0xA69F},
    {0xA6F0, 0xA6F1}, {0xA700, 0xA721}, {0xA770, 0xA770}, {0xA788, 0xA78A}, {0xA7F2, 0xA7F4}, {0xA7F8, 0xA7F9},
    {0xA802, 0xA802}, {0xA806, 0xA806}, {0xA80B, 0xA80B}, {0xA825, 0xA826}, {0xA82C, 0xA82C}, {0xA8C4, 0xA8C5},
    {0xA8E0, 0xA8F1}, {0xA8FF, 0xA8FF}, {0xA926, 0xA92D}, {0xA947, 0xA951}, {0xA980, 0xA982}, {0xA9B3, 0xA9B3},
    {0xA9B6, 0xA9B9}, {0xA9BC, 0xA9BD}, {0xA9CF, 0xA9CF}, {0xA9E5, 0xA9E6}, {0xAA29, 0xAA2E}, {0xAA31, 0xAA32},
    {0xAA35, 0xAA36}, {0xAA43, 0xAA43}, {0xAA4C, 0xAA4C}, {0xAA70, 0xAA70}, {0xAA7C, 0xAA7C}, {0xAAB0, 0xAAB0},
    {0xAAB2, 0xAAB4}, {0xAAB7, 0xAAB8}, {0xAABE, 0xAABF}, {0xAAC1, 0xAAC1}, {0xAADD, 0xAADD}, {0xAAEC, 0xAAED},
    {0xAAF3, 0xAAF4}, {0xAAF6, 0xAAF6}, {0xAB5B, 0xAB5F}, {0xAB69, 0xAB6B}, {0xABE5, 0xABE5}, {0xABE8, 0xABE8},
    {0xABED, 0xABED}, {0xFB1E, 0xFB1E}, {0xFBB2, 0xFBC2}, {0xFE00, 0xFE0F}, {0xFE13, 0xFE13}, {0xFE20, 0xFE2F},
    {0xFE52, 0xFE52}, {0xFE55, 0xFE55}, {0xFEFF, 0xFEFF}, {0xFF07, 0xFF07}, {0xFF0E, 0xFF0E}, {0xFF1A, 0xFF1A},
    {0xFF3E, 0xFF3E}, {0xFF40, 0xFF40}, {0xFF70, 0xFF70}, {0xFF9E, 0xFF9F}, {0xFFE3, 0xFFE3}, {0xFFF9, 0xFFFB},
    {0x101FD, 0x101FD}, {0x102E0, 0x102E0}, {0x10376, 0x1037A}, {0x10780, 0x10785}, {0x10787, 0x107B0}, {0x107B2, 0x107BA},
    {0x10A01, 0x10A03}, {0x10A05, 0x10A06}, {0x10A0C, 0x10A0F}, {0x10A38, 0x10A3A}, {0x10A3F, 0x10A3F}, {0x10AE5, 0x10AE6},
    {0x10D24, 0x10D27}, {0x10EAB, 0x10EAC}, {0x10EFD, 0x10EFF}, {0x10F46, 0x10F50}, {0x10F82, 0x10F85}, {0x11001, 0x11001},
    {0x11038, 0x11046}, {0x11070, 0x11070}, {0x11073, 0x11074}, {0x1107F, 0x11081}, {0x110B3, 0x110B6}, {0x110B9, 0x110BA},
    {0x110BD, 0x110BD}, {0x110C2, 0x110C2}, {0x110CD, 0x110CD}, {0x11100, 0x11102}, {0x11127, 0x1112B}, {0x1112D, 0x11134},
    {0x11173, 0x11173}, {0x11180, 0x11181}, {0x111B6, 0x111BE}, {0x111C9, 0x111CC}, {0x111CF, 0x111CF}, {0x1122F, 0x11231},
    {0x11234, 0x11234}, {0x11236, 0x11237}, {0x1123E, 0x1123E}, {0x11241, 0x11241}, {0x112DF, 0x112DF}, {0x112E3, 0x112EA},
    {0x11300, 0x11301}, {0x1133B, 0x1133C}, {0x11340, 0x11340}, {0x11366, 0x1136C}, {0x11370, 0x11374}, {0x11438, 0x1143F},
    {0x11442, 0x11444}, {0x11446, 0x11446}, {0x1145E, 0x1145E}, {0x114B3, 0x114B8}, {0x114BA, 0x114BA}, {0x114BF, 0x114C0},
    {0x114C2, 0x114C3}, {0x115B2, 0x115B5}, {0x115BC, 0x115BD}, {0x115BF, 0x115C0}, {0x115DC, 0x115DD}, {0x11633, 0x1163A},
    {0x1163D, 0x1163D}, {0x1163F, 0x11640}, {0x116AB, 0x116AB}, {0x116AD, 0x116AD}, {0x116B0, 0x116B5}, {0x116B7, 0x116B7},
    {0x1171D, 0x1171F}, {0x11722, 0x11725}, {0x11727, 0x1172B}, {0x1182F, 0x11837}, {0x11839, 0x1183A}, {0x1193B, 0x1193C},
    {0x1193E, 0x1193E}, {0x11943, 0x11943}, {0x119D4, 0x119D7}, {0x119DA, 0x119DB}, {0x119E0, 0x119E0}, {0x11A01, 0x11A0A},
    {0x11A33, 0x11A38}, {0x11A3B, 0x11A3E}, {0x11A47, 0x11A47}, {0x11A51, 0x11A56}, {0x11A59, 0x11A5B}, {0x11A8A, 0x11A96},
    {0x11A98, 0x11A99}, {0x11C30, 0x11C36}, {0x11C38, 0x11C3D}, {0x11C3F, 0x11C3F}, {0x11C92, 0x11CA7}, {0x11CAA, 0x11CB0},
    {0x11CB2, 0x11CB3}, {0x11CB5, 0x11CB6}, {0x11D31, 0x11D36}, {0x11D3A, 0x11D3A}, {0x11D3C, 0x11D3D}, {0x11D3F, 0x11D45},
    {0x11D47, 0x11D47}, {0x11D90, 0x11D91}, {0x11D95, 0x11D95}, {0x11D97, 0x11D97}, {0x11EF3, 0x11EF4}, {0x11F00, 0x11F01},
    {0x11F36, 0x11F3A}, {0x11F40, 0x11F40}, {0x11F42, 0x11F42}, {0x13430, 0x13440}, {0x13447, 0x13455}, {0x16AF0, 0x16AF4},
    {0x16B30, 0x16B36}, {0x16B40, 0x16B43}, {0x16F4F, 0x16F4F}, {0x16F8F, 0x16F9F}, {0x16FE0, 0x16FE1}, {0x16FE3, 0x16FE4},
    {0x1AFF0, 0x1AFF3}, {0x1AFF5, 0x1AFFB}, {0x1AFFD, 0x1AFFE}, {0x1BC9D, 0x1BC9E}, {0x1BCA0, 0x1BCA3}, {0x1CF00, 0x1CF2D},
    {0x1CF30, 0x1CF46}, {0x1D167, 0x1D169}, {0x1D173, 0x1D182}, {0x1D185, 0x1D18B}, {0x1D1AA, 0x1D1AD}, {0x1D242, 0x1D244},
    {0x1DA00, 0x1DA36}, {0x1DA3B, 0x1DA6C}, {0x1DA75, 0x1DA75}, {0x1DA84, 0x1DA84}, {0x1DA9B, 0x1DA9F}, {0x1DAA1, 0x1DAAF},
    {0x1E000, 0x1E006}, {0x1E008, 0x1E018}, {0x1E01B, 0x1E021}, {0x1E023, 0x1E024}, {0x1E026, 0x1E02A}, {0x1E030, 0x1E06D},
    {0x1E08F, 0x1E08F}, {0x1E130, 0x1E13D}, {0x1E2AE, 0x1E2AE}, {0x1E2EC, 0x1E2EF}, {0x1E4EB, 0x1E4EF}, {0x1E8D0, 0x1E8D6},
    {0x1E944, 0x1E94B}, {0x1F3FB, 0x1F3FF}, {0xE0001, 0xE0001}, {0xE0020, 0xE007F}, {0xE0100, 0xE01EF},
};

inline bool _pf_case_range_contains(uint32_t code, const uint32_t (*ranges)[2],
                                    std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (code >= ranges[i][0] && code <= ranges[i][1]) return true;
    return false;
}

inline bool _pf_case_full_map(uint32_t code, bool upper, std::vector<uint32_t>& out) {
    const uint32_t (*table)[5] = upper ? _pf_case_upper_full : _pf_case_lower_full;
    const std::size_t count = upper
        ? sizeof(_pf_case_upper_full) / sizeof(_pf_case_upper_full[0])
        : sizeof(_pf_case_lower_full) / sizeof(_pf_case_lower_full[0]);
    for (std::size_t i = 0; i < count; ++i) {
        if (table[i][0] != code) continue;
        for (uint32_t n = 0; n < table[i][1]; ++n) out.push_back(table[i][2 + n]);
        return true;
    }
    return false;
}

inline uint32_t _pf_case_simple_map(uint32_t code, bool upper) {
    const uint32_t (*table)[4] = upper ? _pf_case_upper_simple : _pf_case_lower_simple;
    const std::size_t count = upper
        ? sizeof(_pf_case_upper_simple) / sizeof(_pf_case_upper_simple[0])
        : sizeof(_pf_case_lower_simple) / sizeof(_pf_case_lower_simple[0]);
    for (std::size_t i = 0; i < count; ++i) {
        const uint32_t first = table[i][0];
        const uint32_t last = table[i][1];
        const uint32_t stride = table[i][2];
        if (code >= first && code <= last && (code - first) % stride == 0)
            return code + table[i][3];
    }
    return code;
}

inline bool _pf_case_decode(const std::string& text, std::size_t at,
                            uint32_t& code, std::size_t& width) {
    const unsigned char lead = static_cast<unsigned char>(text[at]);
    if (lead < 0x80u) {
        code = lead;
        width = 1;
        return true;
    }
    const std::size_t wanted = lead >= 0xF0u ? 4 : lead >= 0xE0u ? 3 : lead >= 0xC0u ? 2 : 1;
    if (wanted == 1 || wanted > text.size() - at) {
        code = lead;
        width = 1;
        return false;
    }
    const unsigned char second = static_cast<unsigned char>(text[at + 1]);
    if ((second & 0xC0u) != 0x80u
        || (wanted == 2 && lead < 0xC2u)
        || (wanted == 3 && ((lead == 0xE0u && second < 0xA0u)
                            || (lead == 0xEDu && second >= 0xA0u)))
        || (wanted == 4 && (lead > 0xF4u
                            || (lead == 0xF0u && second < 0x90u)
                            || (lead == 0xF4u && second >= 0x90u)))) {
        code = lead;
        width = 1;
        return false;
    }
    uint32_t value = lead & (0xFFu >> (wanted + 1));
    for (std::size_t i = 1; i < wanted; ++i) {
        const unsigned char byte = static_cast<unsigned char>(text[at + i]);
        if ((byte & 0xC0u) != 0x80u) {
            code = lead;
            width = 1;
            return false;
        }
        value = (value << 6) | (byte & 0x3Fu);
    }
    code = value;
    width = wanted;
    return true;
}

inline void _pf_case_encode(uint32_t code, std::string& out) {
    if (code < 0x80u) {
        out.push_back(static_cast<char>(code));
    } else if (code < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (code >> 6)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    } else if (code < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (code >> 12)));
        out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (code >> 18)));
        out.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    }
}

struct _pf_case_char {
    uint32_t code;
    std::size_t at;
    std::size_t width;
    bool valid;
};

inline bool _pf_case_before_cased(const std::vector<_pf_case_char>& chars, std::size_t at) {
    for (std::size_t i = at; i-- > 0;) {
        if (!chars[i].valid) return false;
        if (_pf_case_range_contains(chars[i].code, _pf_case_ignorable,
                                    sizeof(_pf_case_ignorable) / sizeof(_pf_case_ignorable[0])))
            continue;
        return _pf_case_range_contains(chars[i].code, _pf_case_cased,
                                       sizeof(_pf_case_cased) / sizeof(_pf_case_cased[0]));
    }
    return false;
}

inline bool _pf_case_after_cased(const std::vector<_pf_case_char>& chars, std::size_t at) {
    for (std::size_t i = at + 1; i < chars.size(); ++i) {
        if (!chars[i].valid) return false;
        if (_pf_case_range_contains(chars[i].code, _pf_case_ignorable,
                                    sizeof(_pf_case_ignorable) / sizeof(_pf_case_ignorable[0])))
            continue;
        return _pf_case_range_contains(chars[i].code, _pf_case_cased,
                                       sizeof(_pf_case_cased) / sizeof(_pf_case_cased[0]));
    }
    return false;
}

inline std::string _pf_case_map(const std::string& text, bool upper) {
    bool ascii = true;
    for (const char byte : text) {
        if (static_cast<unsigned char>(byte) >= 0x80u) {
            ascii = false;
            break;
        }
    }
    if (ascii) {
        std::string out = text;
        for (char& byte : out) {
            const unsigned char value = static_cast<unsigned char>(byte);
            if (upper && value >= static_cast<unsigned char>('a') &&
                value <= static_cast<unsigned char>('z'))
                byte = static_cast<char>(value - ('a' - 'A'));
            if (!upper && value >= static_cast<unsigned char>('A') &&
                value <= static_cast<unsigned char>('Z'))
                byte = static_cast<char>(value + ('a' - 'A'));
        }
        return out;
    }

    std::vector<_pf_case_char> chars;
    for (std::size_t at = 0; at < text.size();) {
        uint32_t code = 0;
        std::size_t width = 1;
        const bool valid = _pf_case_decode(text, at, code, width);
        chars.push_back({code, at, width, valid});
        at += width;
    }

    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < chars.size(); ++i) {
        const _pf_case_char& item = chars[i];
        if (!item.valid) {
            out.push_back(text[item.at]);
            continue;
        }
        if (!upper && item.code == 0x3A3u) {
            const uint32_t sigma = _pf_case_before_cased(chars, i) &&
                                   !_pf_case_after_cased(chars, i)
                ? 0x3C2u : 0x3C3u;
            _pf_case_encode(sigma, out);
            continue;
        }
        std::vector<uint32_t> mapped;
        if (!_pf_case_full_map(item.code, upper, mapped)) {
            mapped.push_back(_pf_case_simple_map(item.code, upper));
        }
        for (const uint32_t code : mapped) _pf_case_encode(code, out);
    }
    return out;
}

inline std::string _pf_case_upper(const std::string& text) {
    return _pf_case_map(text, true);
}

inline std::string _pf_case_lower(const std::string& text) {
    return _pf_case_map(text, false);
}


// --- syminfo derivation helpers (PineForge G2) ---
static inline std::string _pf_derive_prefix(const std::string& tickerid) {
    std::size_t colon = tickerid.find(':');
    return (colon == std::string::npos) ? tickerid : tickerid.substr(0, colon);
}

static inline std::string _pf_derive_main_tickerid(const std::string& tickerid) {
    // Strip trailing digits (optionally followed by '!') from the symbol part.
    // e.g. "CME_MINI:ES1!" -> "CME_MINI:ES", "NYMEX:CL2!" -> "NYMEX:CL"
    std::string result = tickerid;
    std::size_t colon = result.find(':');
    std::size_t start = (colon == std::string::npos) ? 0 : colon + 1;
    // Find end of base symbol (strip trailing digits + optional '!')
    std::size_t end = result.size();
    if (end > start && result[end - 1] == '!') {
        --end;
    }
    while (end > start && std::isdigit((unsigned char)result[end - 1])) {
        --end;
    }
    return result.substr(0, end);
}

static inline std::string _pf_derive_country(const std::string& tickerid) {
    // Lookup country by exchange prefix (text before ':').
    std::size_t colon = tickerid.find(':');
    std::string prefix = (colon == std::string::npos)
        ? tickerid : tickerid.substr(0, colon);
    static const std::unordered_map<std::string, std::string> _tbl = {
        {"AMEX", "US"},
        {"AQUIS", "GB"},
        {"ARCA", "US"},
        {"ASX", "AU"},
        {"B3", "BR"},
        {"BMF", "BR"},
        {"BMFBOVESPA", "BR"},
        {"BSE", "IN"},
        {"CBOE", "US"},
        {"CBOT", "US"},
        {"CME", "US"},
        {"CME_MINI", "US"},
        {"COINBASE", "US"},
        {"COMEX", "US"},
        {"HKEX", "HK"},
        {"JSE", "ZA"},
        {"KOSPI", "KR"},
        {"KRX", "KR"},
        {"LSE", "GB"},
        {"MOEX", "RU"},
        {"NASDAQ", "US"},
        {"NSE", "IN"},
        {"NYMEX", "US"},
        {"NYSE", "US"},
        {"OSE", "JP"},
        {"OTC", "US"},
        {"SGX", "SG"},
        {"SIX", "CH"},
        {"SSE", "CN"},
        {"SZSE", "CN"},
        {"TSE", "JP"},
        {"TSX", "CA"},
        {"UPBIT", "KR"},
        {"VENTURE", "CA"},
        {"XETRA", "DE"}
    };
    auto it = _tbl.find(prefix);
    return (it != _tbl.end()) ? it->second : na<std::string>();
}
// --- end syminfo derivation helpers ---

class GeneratedStrategy : public pineforge::source::PineStrategyHost {
public:
    pineforge::source::PineEma _ta_ema_1;
    std::vector<double> _precalc__ta_ema_1;
    pineforge::source::PineEma _ta_ema_2;
    std::vector<double> _precalc__ta_ema_2;
    pineforge::source::PineFixedRsi _ta_rsi_3;
    std::vector<double> _precalc__ta_rsi_3;
    pineforge::source::PineFixedAtr _ta_atr_4;
    std::vector<double> _precalc__ta_atr_4;
    ta::Crossover _ta_crossover_5;
    ta::Crossunder _ta_crossunder_6;
    bool _use_precalc = false;
    std::string configuration = std::string("");
    int fastLength = 0;
    int slowLength = 0;
    int atrLength = 0;
    double maximumAtrLoss = 0.0;
    std::string normalized = std::string("");
    bool trendRulePresent = false;
    bool confirmationRequested = false;
    bool guardedRisk = false;
    double fastLine = 0.0;
    double slowLine = 0.0;
    double rsiValue = 0.0;
    double atrValue = 0.0;
    double confirmationLevel = 0.0;
    double effectiveRisk = 0.0;
    bool enterLong = false;
    bool regimeEnded = false;
    bool riskExceeded = false;
    bool _ta_initialized_ = false;
    bool _inputs_initialized_ = false;

    struct _PFScriptState {
        decltype(GeneratedStrategy::_ta_ema_1) _pf_value_0;
        decltype(GeneratedStrategy::_ta_ema_2) _pf_value_1;
        decltype(GeneratedStrategy::_ta_rsi_3) _pf_value_2;
        decltype(GeneratedStrategy::_ta_atr_4) _pf_value_3;
        decltype(GeneratedStrategy::_ta_crossover_5) _pf_value_4;
        decltype(GeneratedStrategy::_ta_crossunder_6) _pf_value_5;
        decltype(GeneratedStrategy::configuration) _pf_value_6;
        decltype(GeneratedStrategy::fastLength) _pf_value_7;
        decltype(GeneratedStrategy::slowLength) _pf_value_8;
        decltype(GeneratedStrategy::atrLength) _pf_value_9;
        decltype(GeneratedStrategy::maximumAtrLoss) _pf_value_10;
        decltype(GeneratedStrategy::normalized) _pf_value_11;
        decltype(GeneratedStrategy::trendRulePresent) _pf_value_12;
        decltype(GeneratedStrategy::confirmationRequested) _pf_value_13;
        decltype(GeneratedStrategy::guardedRisk) _pf_value_14;
        decltype(GeneratedStrategy::fastLine) _pf_value_15;
        decltype(GeneratedStrategy::slowLine) _pf_value_16;
        decltype(GeneratedStrategy::rsiValue) _pf_value_17;
        decltype(GeneratedStrategy::atrValue) _pf_value_18;
        decltype(GeneratedStrategy::confirmationLevel) _pf_value_19;
        decltype(GeneratedStrategy::effectiveRisk) _pf_value_20;
        decltype(GeneratedStrategy::enterLong) _pf_value_21;
        decltype(GeneratedStrategy::regimeEnded) _pf_value_22;
        decltype(GeneratedStrategy::riskExceeded) _pf_value_23;
        decltype(GeneratedStrategy::_ta_initialized_) _pf_value_24;
        decltype(GeneratedStrategy::_inputs_initialized_) _pf_value_25;
    };
    static_assert(std::is_copy_constructible_v<_PFScriptState>, "generated Pine state must be deep-copy constructible");
    static_assert(std::is_copy_assignable_v<_PFScriptState>, "generated Pine state must be deep-copy assignable");
    std::optional<_PFScriptState> _pf_script_state_checkpoint_;

    void snapshot_script_state() override {
        _pf_script_state_checkpoint_.emplace(_PFScriptState{
            _ta_ema_1,
            _ta_ema_2,
            _ta_rsi_3,
            _ta_atr_4,
            _ta_crossover_5,
            _ta_crossunder_6,
            configuration,
            fastLength,
            slowLength,
            atrLength,
            maximumAtrLoss,
            normalized,
            trendRulePresent,
            confirmationRequested,
            guardedRisk,
            fastLine,
            slowLine,
            rsiValue,
            atrValue,
            confirmationLevel,
            effectiveRisk,
            enterLong,
            regimeEnded,
            riskExceeded,
            _ta_initialized_,
            _inputs_initialized_,
        });
    }

    void restore_script_state() override {
        if (!_pf_script_state_checkpoint_) return;
        this->_ta_ema_1 = _pf_script_state_checkpoint_->_pf_value_0;
        this->_ta_ema_2 = _pf_script_state_checkpoint_->_pf_value_1;
        this->_ta_rsi_3 = _pf_script_state_checkpoint_->_pf_value_2;
        this->_ta_atr_4 = _pf_script_state_checkpoint_->_pf_value_3;
        this->_ta_crossover_5 = _pf_script_state_checkpoint_->_pf_value_4;
        this->_ta_crossunder_6 = _pf_script_state_checkpoint_->_pf_value_5;
        this->configuration = _pf_script_state_checkpoint_->_pf_value_6;
        this->fastLength = _pf_script_state_checkpoint_->_pf_value_7;
        this->slowLength = _pf_script_state_checkpoint_->_pf_value_8;
        this->atrLength = _pf_script_state_checkpoint_->_pf_value_9;
        this->maximumAtrLoss = _pf_script_state_checkpoint_->_pf_value_10;
        this->normalized = _pf_script_state_checkpoint_->_pf_value_11;
        this->trendRulePresent = _pf_script_state_checkpoint_->_pf_value_12;
        this->confirmationRequested = _pf_script_state_checkpoint_->_pf_value_13;
        this->guardedRisk = _pf_script_state_checkpoint_->_pf_value_14;
        this->fastLine = _pf_script_state_checkpoint_->_pf_value_15;
        this->slowLine = _pf_script_state_checkpoint_->_pf_value_16;
        this->rsiValue = _pf_script_state_checkpoint_->_pf_value_17;
        this->atrValue = _pf_script_state_checkpoint_->_pf_value_18;
        this->confirmationLevel = _pf_script_state_checkpoint_->_pf_value_19;
        this->effectiveRisk = _pf_script_state_checkpoint_->_pf_value_20;
        this->enterLong = _pf_script_state_checkpoint_->_pf_value_21;
        this->regimeEnded = _pf_script_state_checkpoint_->_pf_value_22;
        this->riskExceeded = _pf_script_state_checkpoint_->_pf_value_23;
        this->_ta_initialized_ = _pf_script_state_checkpoint_->_pf_value_24;
        this->_inputs_initialized_ = _pf_script_state_checkpoint_->_pf_value_25;
    }

    void commit_script_state() override {
        snapshot_script_state();
    }

    explicit GeneratedStrategy() : _ta_ema_1(18), _ta_ema_2(54), _ta_rsi_3(14), _ta_atr_4(16) {
#if defined(PINEFORGE_HAS_EXPLICIT_PINE_EXECUTION_ADAPTER_V1)
        pineforge::source::PineStrategyHost::attach_pine_execution_adapter();
#elif defined(PINEFORGE_HAS_EXPLICIT_PINE_CAP_V1)
        pineforge::source::PineStrategyHost::enable_pine_intraday_cap();
#endif
        pineforge::source::PineStrategyConfig cfg{};
        cfg.initial_capital = 100000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 2.0;
        cfg.pyramiding = 0;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.05;
        cfg.slippage = 1;
        cfg.margin_long = 100.0;
        cfg.margin_short = 100.0;
#if defined(PINEFORGE_HAS_TRADE_HISTORY_POLICY_V1)
        this->set_trade_history_streamable(true);
#endif
        this->configure_pine_strategy(cfg);
    }

    void set_strategy_override(const std::string& key, const std::string& value) {
        pineforge::source::StrategyOverrides overrides{};
        if (key == "initial_capital") {
            overrides.initial_capital = std::stod(value);
        } else if (key == "commission_value") {
            overrides.commission_value = std::stod(value);
        } else if (key == "default_qty_value") {
            overrides.default_qty_value = std::stod(value);
        } else if (key == "pyramiding") {
            overrides.pyramiding = std::stoi(value);
        } else if (key == "slippage") {
            overrides.slippage = std::stoi(value);
        } else if (key == "process_orders_on_close") {
            overrides.process_orders_on_close = (value == "true" || value == "1");
        } else if (key == "calc_on_order_fills") {
            overrides.calc_on_order_fills = (value == "true" || value == "1");
        } else if (key == "close_entries_rule") {
            overrides.close_entries_rule = (value == "ANY" || value == "any" || value == "1");
        } else if (key == "default_qty_type") {
            if (value == "fixed" || value == "strategy.fixed" || value == "0") overrides.default_qty_type = static_cast<int>(QtyType::FIXED);
            else if (value == "percent_of_equity" || value == "strategy.percent_of_equity" || value == "1") overrides.default_qty_type = static_cast<int>(QtyType::PERCENT_OF_EQUITY);
            else if (value == "cash" || value == "strategy.cash" || value == "2") overrides.default_qty_type = static_cast<int>(QtyType::CASH);
            else return;
        } else if (key == "commission_type") {
            if (value == "percent" || value == "strategy.commission.percent" || value == "0") overrides.commission_type = static_cast<int>(CommissionType::PERCENT);
            else if (value == "cash_per_order" || value == "strategy.commission.cash_per_order" || value == "1") overrides.commission_type = static_cast<int>(CommissionType::CASH_PER_ORDER);
            else if (value == "cash_per_contract" || value == "strategy.commission.cash_per_contract" || value == "2") overrides.commission_type = static_cast<int>(CommissionType::CASH_PER_CONTRACT);
            else return;
        } else {
            return;
        }
        pineforge::source::PineStrategyHost::set_strategy_override(overrides);
    }
    bool _pf_setting_failed_ = false;
    std::string _pf_setting_failure_;
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
    ::pineforge::RunFailureInfo _pf_setting_failure_info_{::pineforge::RunFailureCode::none, {}};
#ifdef PF_SETTINGS_API_VERSION
    using _pf_setting_error_base = ::pineforge::checked_settings::LatchedSettingsFailure;
#else
    using _pf_setting_error_base = std::runtime_error;
#endif
    struct _pf_latched_setting_error : _pf_setting_error_base, ::pineforge::RunFailureInfo {
        _pf_latched_setting_error(const std::string& text, const ::pineforge::RunFailureInfo& info)
            : _pf_setting_error_base(text), ::pineforge::RunFailureInfo(info) {}
    };
#endif
    void _pf_record_failure(const char* entrypoint, const char* message) noexcept {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure_unknown(*this, entrypoint); } catch (...) {}
#else
        try { last_error_ = entrypoint; last_error_ += ": "; last_error_ += message; } catch (...) {}
#endif
    }
    void _pf_record_failure(const char* entrypoint, const std::exception& error) noexcept {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure(*this, entrypoint, error); } catch (...) {}
#else
        _pf_record_failure(entrypoint, error.what());
#endif
    }
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
    template <typename FailureInfo>
    void _pf_record_setting_failure(const char* entrypoint, const char* message, FailureInfo failure_info) noexcept {
#else
    void _pf_record_setting_failure(const char* entrypoint, const char* message) noexcept {
#endif
        if (!_pf_setting_failed_) {
            _pf_setting_failed_ = true;
            try { _pf_setting_failure_ = entrypoint; _pf_setting_failure_ += ": "; _pf_setting_failure_ += message; } catch (...) {}
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
            try { _pf_setting_failure_info_ = failure_info(); }
            catch (...) { _pf_setting_failure_info_ = ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::out_of_memory, {}); }
#endif
        }
        _pf_refuse_failed_setting(nullptr);
    }
    void _pf_require_settings_ok() const {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        if (_pf_setting_failed_) throw _pf_latched_setting_error(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_, _pf_setting_failure_info_);
#elif defined(PF_SETTINGS_API_VERSION)
        if (_pf_setting_failed_) throw ::pineforge::checked_settings::LatchedSettingsFailure(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_);
#else
        if (_pf_setting_failed_) throw std::runtime_error(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_);
#endif
    }
    bool _pf_refuse_failed_setting(ReportC* out) noexcept {
        if (!_pf_setting_failed_) return false;
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure(*this, _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_, _pf_setting_failure_info_.run_failure()); } catch (...) {}
#else
        try { last_error_ = _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_; } catch (...) {}
#endif
        if (out) *out = ReportC{};
        return true;
    }
#ifdef PF_SETTINGS_API_VERSION
    static pineforge::source::PineStrategyConfig _pf_settings_declared_config() {
        pineforge::source::PineStrategyConfig cfg{};
        cfg.initial_capital = 100000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 2.0;
        cfg.pyramiding = 0;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.05;
        cfg.slippage = 1;
        cfg.margin_long = 100.0;
        cfg.margin_short = 100.0;
        return cfg;
    }
    std::vector<::pineforge::checked_settings::Setting> _pf_settings_inputs() const {
        return {
            {"Configuration Label", "string", std::string("Trend:Confirmed|Risk:Guarded"), {}, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "string"},
            {"Fast EMA Length", "int", ::pineforge::checked_settings::number(18), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Slow EMA Length", "int", ::pineforge::checked_settings::number(54), {}, 5, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"ATR Length", "int", ::pineforge::checked_settings::number(16), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Maximum ATR Loss", "float", ::pineforge::checked_settings::number(2.2), {}, 0.5, std::numeric_limits<double>::quiet_NaN(), 0.1, 32, true, {}, "float"},
        };
    }
    std::vector<::pineforge::checked_settings::Setting> _pf_settings_overrides() const {
        const double _pf_nan = std::numeric_limits<double>::quiet_NaN();
        const auto _pf_defaults = _pf_settings_declared_config();
        return {
            {"initial_capital", "float", ::pineforge::checked_settings::number(_pf_defaults.initial_capital), {}, 0.0},
            {"commission_value", "float", ::pineforge::checked_settings::number(_pf_defaults.commission_value), {}, 0.0},
            {"default_qty_value", "float", ::pineforge::checked_settings::number(_pf_defaults.default_qty_value), {}, 0.0},
            {"pyramiding", "int", ::pineforge::checked_settings::number(_pf_defaults.pyramiding), {}, 0.0},
            {"slippage", "int", ::pineforge::checked_settings::number(_pf_defaults.slippage), {}, 0.0},
            {"process_orders_on_close", "bool", ::pineforge::checked_settings::number(_pf_defaults.process_orders_on_close), {}, _pf_nan},
            {"calc_on_order_fills", "bool", ::pineforge::checked_settings::number(_pf_defaults.calc_on_order_fills), {}, _pf_nan},
            {"close_entries_rule", "string", _pf_close_entries_rule_word(_pf_defaults.close_entries_rule_any), {"FIFO", "ANY"}, _pf_nan},
            {"default_qty_type", "string", _pf_default_qty_type_word(_pf_defaults.default_qty_type), {"fixed", "percent_of_equity", "cash"}, _pf_nan},
            {"commission_type", "string", _pf_commission_type_word(_pf_defaults.commission_type), {"percent", "cash_per_order", "cash_per_contract"}, _pf_nan},
        };
    }
    static std::string _pf_close_entries_rule_word(int _pf_value) {
        if (_pf_value == 0) return "FIFO";
        if (_pf_value == 1) return "ANY";
        return "invalid";
    }
    static std::string _pf_default_qty_type_word(int _pf_value) {
        if (_pf_value == 0) return "fixed";
        if (_pf_value == 1) return "percent_of_equity";
        if (_pf_value == 2) return "cash";
        return "invalid";
    }
    static std::string _pf_commission_type_word(int _pf_value) {
        if (_pf_value == 0) return "percent";
        if (_pf_value == 1) return "cash_per_order";
        if (_pf_value == 2) return "cash_per_contract";
        return "invalid";
    }
    void _pf_set_input_checked(const std::string& _pf_key, const std::string& _pf_value) {
        if (_pf_refuse_failed_setting(nullptr)) throw ::pineforge::checked_settings::Error{PF_SETTINGS_RUN_FAILED, last_error_.c_str()};
        ::pineforge::checked_settings::require(script_bars_processed() == 0 && stream_phase_ == StreamPhase::IDLE, "settings are frozen after execution begins", PF_SETTINGS_UNSUPPORTED);
        const auto _pf_inputs = _pf_settings_inputs();
        const ::pineforge::checked_settings::Setting* _pf_match = nullptr;
        for (const auto& _pf_input : _pf_inputs) {
            if (_pf_input.name != _pf_key) continue;
            ::pineforge::checked_settings::require(_pf_match == nullptr, "ambiguous input key", PF_SETTINGS_UNSUPPORTED);
            _pf_match = &_pf_input;
        }
        ::pineforge::checked_settings::require(_pf_match != nullptr, "unknown input key");
        const auto _pf_canonical = ::pineforge::checked_settings::validate(*_pf_match, _pf_value);
        set_input(_pf_key, _pf_canonical);
        ::pineforge::checked_settings::require(inputs_.count(_pf_key) && inputs_.at(_pf_key) == _pf_canonical, "input was not installed", PF_SETTINGS_UNSUPPORTED);
    }
    void _pf_set_override_checked(const std::string& _pf_key, const std::string& _pf_value) {
        if (_pf_refuse_failed_setting(nullptr)) throw ::pineforge::checked_settings::Error{PF_SETTINGS_RUN_FAILED, last_error_.c_str()};
        ::pineforge::checked_settings::require(script_bars_processed() == 0 && stream_phase_ == StreamPhase::IDLE, "settings are frozen after execution begins", PF_SETTINGS_UNSUPPORTED);
        for (const auto& _pf_override : _pf_settings_overrides()) {
            if (_pf_override.name != _pf_key) continue;
            auto _pf_alias = _pf_value;
            if (_pf_key == "close_entries_rule") {
                if (_pf_value == "0" || _pf_value == "fifo") _pf_alias = "FIFO";
                if (_pf_value == "1" || _pf_value == "any") _pf_alias = "ANY";
            }
            if (_pf_key == "default_qty_type") {
                if (_pf_value == "0" || _pf_value == "strategy.fixed") _pf_alias = "fixed";
                if (_pf_value == "1" || _pf_value == "strategy.percent_of_equity") _pf_alias = "percent_of_equity";
                if (_pf_value == "2" || _pf_value == "strategy.cash") _pf_alias = "cash";
            }
            if (_pf_key == "commission_type") {
                if (_pf_value == "0" || _pf_value == "strategy.commission.percent") _pf_alias = "percent";
                if (_pf_value == "1" || _pf_value == "strategy.commission.cash_per_order") _pf_alias = "cash_per_order";
                if (_pf_value == "2" || _pf_value == "strategy.commission.cash_per_contract") _pf_alias = "cash_per_contract";
            }
            const auto _pf_canonical = ::pineforge::checked_settings::validate(_pf_override, _pf_alias);
            set_strategy_override(_pf_key, _pf_canonical);
            return;
        }
        throw ::pineforge::checked_settings::Error{PF_SETTINGS_INVALID_ARGUMENT, "unknown override key"};
    }
    std::string _pf_settings_receipt() const {
        ::pineforge::checked_settings::require(!_pf_setting_failed_, _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_.c_str(), PF_SETTINGS_RUN_FAILED);
        std::string _pf_document = "{\"version\":1,\"inputs\":[";
        const auto _pf_inputs = _pf_settings_inputs();
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[0], get_input_string("Configuration Label", std::string("Trend:Confirmed|Risk:Guarded")));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[1], ::pineforge::checked_settings::number(get_input_int("Fast EMA Length", 18)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[2], ::pineforge::checked_settings::number(get_input_int("Slow EMA Length", 54)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[3], ::pineforge::checked_settings::number(get_input_int("ATR Length", 16)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[4], ::pineforge::checked_settings::number(get_input_double("Maximum ATR Loss", 2.2)));
        _pf_document += "],\"overrides\":[";
        const auto _pf_overrides = _pf_settings_overrides();
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[0], ::pineforge::checked_settings::number((std::isnan(override_.initial_capital) ? config_.initial_capital : override_.initial_capital)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[1], ::pineforge::checked_settings::number((std::isnan(override_.commission_value) ? config_.commission_value : override_.commission_value)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[2], ::pineforge::checked_settings::number((std::isnan(override_.default_qty_value) ? config_.default_qty_value : override_.default_qty_value)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[3], ::pineforge::checked_settings::number((override_.pyramiding < 0 ? config_.pyramiding : override_.pyramiding)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[4], ::pineforge::checked_settings::number((override_.slippage < 0 ? config_.slippage : override_.slippage)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[5], ::pineforge::checked_settings::number(static_cast<bool>((override_.process_orders_on_close < 0 ? config_.process_orders_on_close : override_.process_orders_on_close))));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[6], ::pineforge::checked_settings::number(static_cast<bool>((override_.calc_on_order_fills < 0 ? config_.calc_on_order_fills : override_.calc_on_order_fills))));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[7], _pf_close_entries_rule_word((override_.close_entries_rule < 0 ? config_.close_entries_rule_any : override_.close_entries_rule)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[8], _pf_default_qty_type_word((override_.default_qty_type < 0 ? config_.default_qty_type : override_.default_qty_type)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[9], _pf_commission_type_word((override_.commission_type < 0 ? config_.commission_type : override_.commission_type)));
        return _pf_document + "]}";
    }
#endif

#ifndef PINEFORGE_HAS_SCRIPT_RUN_PREPARE_V1
#error "Generated lifecycle reset requires a matching PineForge engine; rebuild with script-run preparation support"
#endif
    void prepare_script_run(const Bar* bars, int n, bool allow_precalculation) override {
        _pf_require_settings_ok();
        _pf_script_state_checkpoint_.reset();
        this->_ta_ema_1 = decltype(this->_ta_ema_1)(18);
        this->_precalc__ta_ema_1 = decltype(this->_precalc__ta_ema_1){};
        this->_ta_ema_2 = decltype(this->_ta_ema_2)(54);
        this->_precalc__ta_ema_2 = decltype(this->_precalc__ta_ema_2){};
        this->_ta_rsi_3 = decltype(this->_ta_rsi_3)(14);
        this->_precalc__ta_rsi_3 = decltype(this->_precalc__ta_rsi_3){};
        this->_ta_atr_4 = decltype(this->_ta_atr_4)(16);
        this->_precalc__ta_atr_4 = decltype(this->_precalc__ta_atr_4){};
        this->_ta_crossover_5 = decltype(this->_ta_crossover_5){};
        this->_ta_crossunder_6 = decltype(this->_ta_crossunder_6){};
        this->_use_precalc = false;
        this->configuration = std::string("");
        this->fastLength = 0;
        this->slowLength = 0;
        this->atrLength = 0;
        this->maximumAtrLoss = 0.0;
        this->normalized = std::string("");
        this->trendRulePresent = false;
        this->confirmationRequested = false;
        this->guardedRisk = false;
        this->fastLine = 0.0;
        this->slowLine = 0.0;
        this->rsiValue = 0.0;
        this->atrValue = 0.0;
        this->confirmationLevel = 0.0;
        this->effectiveRisk = 0.0;
        this->enterLong = false;
        this->regimeEnded = false;
        this->riskExceeded = false;
        this->_ta_initialized_ = false;
        this->_inputs_initialized_ = false;
        if (allow_precalculation) precalculate(bars, n);
    }

    void on_source_bar(const Bar& bar) override {
        if (!_inputs_initialized_) {
            configuration = get_input_string("Configuration Label", std::string("Trend:Confirmed|Risk:Guarded"));
            fastLength = get_input_int("Fast EMA Length", 18);
            slowLength = get_input_int("Slow EMA Length", 54);
            atrLength = get_input_int("ATR Length", 16);
            maximumAtrLoss = get_input_double("Maximum ATR Loss", 2.2);
            _inputs_initialized_ = true;
        }
        if (!_ta_initialized_) {
            _ta_ema_1 = pineforge::source::PineEma(get_input_int("Fast EMA Length", 18));
            _ta_ema_2 = pineforge::source::PineEma(get_input_int("Slow EMA Length", 54));
            _ta_atr_4 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 16));
            _ta_initialized_ = true;
        }
        normalized = _pf_case_lower(configuration);
        trendRulePresent = (_pf_u8_match(normalized, std::string("trend:[a-z]+")) != std::string(""));
        confirmationRequested = (_pf_u8_match(normalized, std::string("trend:confirmed")) != std::string(""));
        guardedRisk = (_pf_u8_match(normalized, std::string("risk:guarded")) != std::string(""));
        fastLine = (history_advances_new_bar() ? _ta_ema_1.compute(current_bar_.close) : _ta_ema_1.recompute(current_bar_.close));
        slowLine = (history_advances_new_bar() ? _ta_ema_2.compute(current_bar_.close) : _ta_ema_2.recompute(current_bar_.close));
        rsiValue = (history_advances_new_bar() ? _ta_rsi_3.compute(current_bar_.close) : _ta_rsi_3.recompute(current_bar_.close));
        atrValue = (history_advances_new_bar() ? _ta_atr_4.compute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()) : _ta_atr_4.recompute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()));
        confirmationLevel = ((confirmationRequested) ? (57.0) : (51.0));
        effectiveRisk = ((guardedRisk) ? (maximumAtrLoss) : ((maximumAtrLoss * 1.4)));
        enterLong = ((trendRulePresent && (history_advances_new_bar() ? _ta_crossover_5.compute(fastLine, slowLine) : _ta_crossover_5.recompute(fastLine, slowLine))) && ([&]{ auto _pna_l = (rsiValue); auto _pna_r = (confirmationLevel); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        regimeEnded = ((history_advances_new_bar() ? _ta_crossunder_6.compute(fastLine, slowLine) : _ta_crossunder_6.recompute(fastLine, slowLine)) || ([&]{ auto _pna_l = (rsiValue); auto _pna_r = (44); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        riskExceeded = (([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (((signed_position_size() == 0.0 ? na<double>() : position_entry_price_) - (atrValue * effectiveRisk))); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && (_pfc_eq); }()) && enterLong)) {
            strategy_entry(std::string("Glyph Long"), true, na<double>(), na<double>(), na<double>(), "");
        } else
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && (regimeEnded || riskExceeded))) {
            strategy_close(std::string("Glyph Long"), ((riskExceeded) ? (std::string("Regex risk")) : (std::string("Regex regime"))), na<double>(), na<double>(), false, 167503724563ULL);
        }
    }

    void precalculate(const Bar* bars, int n) {
        _use_precalc = false;
        if (n <= 0 || bars == nullptr) return;

        _precalc__ta_ema_1.resize(n);
        _precalc__ta_ema_2.resize(n);
        _precalc__ta_rsi_3.resize(n);
        _precalc__ta_atr_4.resize(n);

        _ta_ema_1 = pineforge::source::PineEma(get_input_int("Fast EMA Length", 18));
        _ta_ema_2 = pineforge::source::PineEma(get_input_int("Slow EMA Length", 54));
        _ta_rsi_3 = pineforge::source::PineFixedRsi(14);
        _ta_atr_4 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 16));


        try {
            for (int i = 0; i < n; ++i) {
                if (_src_series_active_) {
                    const double _pc_o = bars[i].open;
                    const double _pc_h = bars[i].high;
                    const double _pc_l = bars[i].low;
                    const double _pc_c = bars[i].close;
                    const double _pc_v = bars[i].volume;
                    _src_open_.push(_pc_o);   _src_high_.push(_pc_h);   _src_low_.push(_pc_l);
                    _src_close_.push(_pc_c);  _src_volume_.push(_pc_v);
                    _src_hl2_.push((_pc_h + _pc_l) / 2.0);
                    _src_hlc3_.push((_pc_h + _pc_l + _pc_c) / 3.0);
                    _src_ohlc4_.push((_pc_o + _pc_h + _pc_l + _pc_c) / 4.0);
                    _src_hlcc4_.push((_pc_h + _pc_l + _pc_c + _pc_c) / 4.0);
                }
                _precalc__ta_ema_1[i] = _ta_ema_1.compute(bars[i].close);
                _precalc__ta_ema_2[i] = _ta_ema_2.compute(bars[i].close);
                _precalc__ta_rsi_3[i] = _ta_rsi_3.compute(bars[i].close);
                _precalc__ta_atr_4[i] = _ta_atr_4.compute(bars[i].high, bars[i].low, bars[i].close, (i > 0 ? bars[i - 1].close : na<double>()));
            }
            _use_precalc = true;
        } catch (const std::exception& _pf_precalc_error) {
            const auto* _pf_precalc_failure =
                dynamic_cast<const pineforge::RunFailureInfo*>(&_pf_precalc_error);
            if (!_pf_precalc_failure ||
                _pf_precalc_failure->run_failure_code() !=
                    pineforge::RunFailureCode::pine_invalid_argument) throw;
            // The real bar path checks the length at the original call.
            _precalc__ta_ema_1.clear();
            _precalc__ta_ema_2.clear();
            _precalc__ta_rsi_3.clear();
            _precalc__ta_atr_4.clear();
        }

        _ta_ema_1 = pineforge::source::PineEma(get_input_int("Fast EMA Length", 18));
        _ta_ema_2 = pineforge::source::PineEma(get_input_int("Slow EMA Length", 54));
        _ta_rsi_3 = pineforge::source::PineFixedRsi(14);
        _ta_atr_4 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 16));

    }


};

extern "C" {
#if defined(PINEFORGE_HAS_RUN_FAILURE_CODES_V1) && defined(PF_SETTINGS_API_VERSION)
    int strategy_create_checked(const char* params_json, void** out, char* error, size_t error_capacity);
#endif
    void* strategy_create(const char* params_json) {
#if defined(PINEFORGE_HAS_RUN_FAILURE_CODES_V1) && defined(PF_SETTINGS_API_VERSION)
        void* out = nullptr;
        strategy_create_checked(nullptr, &out, nullptr, 0);
        return out;
#else
        try { return new GeneratedStrategy(); } catch (...) { return nullptr; }
#endif
    }
    void run_backtest(void* s, Bar* bars, int n, ReportC* out) {
        try {
        auto* strat = static_cast<GeneratedStrategy*>(s);
#ifndef PF_SETTINGS_API_VERSION
        if (strat->_pf_refuse_failed_setting(out)) return;
#endif
        strat->run(bars, n);
        if (!strat->_pf_refuse_failed_setting(out)) strat->fill_report(out);
        } catch (const std::exception& _pf_error) {
            if (out) *out = ReportC{};
            if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest", _pf_error);
        } catch (...) {
            if (out) *out = ReportC{};
            if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest", "unknown C++ exception");
        }
    }
    static void _pf_run_backtest_full_impl(void* s, Bar* bars, int n,
                           const char* input_tf, const char* script_tf,
                           int bar_magnifier, int magnifier_samples,
                           int magnifier_dist,
                           ReportC* out) {
        auto* strat = static_cast<GeneratedStrategy*>(s);
#ifndef PF_SETTINGS_API_VERSION
        if (strat->_pf_refuse_failed_setting(out)) return;
#endif
        std::string itf = input_tf ? input_tf : "";
        std::string stf = script_tf ? script_tf : "";
        bool needs_full_run = (bar_magnifier != 0)
            || !itf.empty() || !stf.empty();
        if (!needs_full_run) {
            strat->run(bars, n);
        } else {
            strat->run(bars, n, itf, stf, bar_magnifier != 0, magnifier_samples,
                       static_cast<MagnifierDistribution>(magnifier_dist));
        }
        if (!strat->_pf_refuse_failed_setting(out)) strat->fill_report(out);
    }
    void run_backtest_full(void* s, Bar* bars, int n, const char* input_tf, const char* script_tf,
                           int bar_magnifier, int magnifier_samples, int magnifier_dist, ReportC* out) {
        try { _pf_run_backtest_full_impl(s, bars, n, input_tf, script_tf, bar_magnifier, magnifier_samples, magnifier_dist, out); }
        catch (const std::exception& _pf_error) { if (out) *out = ReportC{}; if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest_full", _pf_error); }
        catch (...) { if (out) *out = ReportC{}; if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest_full", "unknown C++ exception"); }
    }
    void strategy_free(void* s) {
        try { delete static_cast<GeneratedStrategy*>(s); } catch (...) {}
    }
    void report_free(ReportC* report) {
        try { BacktestEngine::free_report(report); } catch (...) {}
    }
    void strategy_set_input(void* s, const char* key, const char* value) {
        if (!s || !key || !value) return;
        try { static_cast<GeneratedStrategy*>(s)->set_input(key, value); }
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_input", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_input", "unknown C++ exception", nullptr); }
    }
    void strategy_set_override(void* s, const char* key, const char* value) {
        if (!s || !key || !value) return;
        try { static_cast<GeneratedStrategy*>(s)->set_strategy_override(key, value); }
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        catch (const std::invalid_argument& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), "unparseable_value"); }
        catch (const std::out_of_range& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), "unparseable_value"); }
#endif
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", "unknown C++ exception", nullptr); }
    }
    void strategy_set_magnifier_volume_weighted(void* s, int on) {
        if (!s) return;
        try { static_cast<GeneratedStrategy*>(s)->set_magnifier_volume_weighted(on != 0); }
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_magnifier_volume_weighted", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_magnifier_volume_weighted", "unknown C++ exception", nullptr); }
    }
#ifdef PF_SETTINGS_API_VERSION
    uint32_t strategy_settings_api_version(void) { return PF_SETTINGS_API_VERSION; }
    int strategy_create_checked(const char* params_json, void** out, char* error, size_t error_capacity) {
        if (out) *out = nullptr;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(out != nullptr, "strategy output pointer is null");
            ::pineforge::checked_settings::require(!params_json || !*params_json, "params_json is reserved; use checked setters", PF_SETTINGS_UNSUPPORTED);
            *out = new GeneratedStrategy();
        });
    }
    int strategy_set_input_checked(void* s, const char* key, const char* value, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && key && value, "null strategy, key or value");
            static_cast<GeneratedStrategy*>(s)->_pf_set_input_checked(key, value);
        });
    }
    int strategy_set_override_checked(void* s, const char* key, const char* value, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && key && value, "null strategy, key or value");
            static_cast<GeneratedStrategy*>(s)->_pf_set_override_checked(key, value);
        });
    }
    int strategy_get_effective_settings(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt(static_cast<GeneratedStrategy*>(s)->_pf_settings_receipt(), json, capacity, required);
        });
    }
    int run_backtest_full_checked(void* s, Bar* bars, int n, const char* input_tf, const char* script_tf, int bar_magnifier, int magnifier_samples, int magnifier_dist, ReportC* out, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && out && n >= 0 && (n == 0 || bars), "invalid batch arguments");
            _pf_run_backtest_full_impl(s, bars, n, input_tf, script_tf, bar_magnifier, magnifier_samples, magnifier_dist, out);
            const auto& _pf_error = static_cast<GeneratedStrategy*>(s)->last_error();
            ::pineforge::checked_settings::require(_pf_error.empty(), _pf_error.c_str(), PF_SETTINGS_RUN_FAILED);
        });
    }
#endif
#ifdef PF_SETTINGS_API_VERSION
#ifdef PF_CAPABILITIES_API_VERSION
    uint32_t strategy_capabilities_api_version(void) { return PF_CAPABILITIES_API_VERSION; }
    int strategy_capabilities_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"declarations\":{\"backtest_fill_limits_assumption\":0,\"calc_on_every_history_tick\":false,\"calc_on_every_tick\":false,\"calc_on_order_fills\":false,\"currency\":\"currency.NONE\",\"dynamic_requests\":true,\"fill_orders_on_standard_ohlc\":false,\"process_orders_on_close\":false,\"timeframe\":\"\",\"timeframe_gaps\":true,\"use_bar_magnifier\":false},\"requests\":[],\"requirements\":{\"auxiliary_security_feeds\":false,\"fx_curve\":false,\"historical_probe_overrides\":false,\"intrabar_persistence\":false,\"native_security_feeds\":false,\"recorded_series\":false},\"unresolved\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_confirmed_bar_api_version(void) { return 1u; }
    int strategy_confirmed_bar_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"intrabar_persistence\":false,\"orders\":[\"entry:market\",\"strategy.close (unproven order shape)\"],\"requests\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_order_shapes_api_version(void) { return 1u; }
    int strategy_order_shapes_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"calls\":[{\"call\":\"entry\",\"comment\":\"absent\",\"context\":\"straight\",\"direction\":\"long\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"absent\",\"qty_type\":\"absent\",\"site\":0,\"stop\":\"absent\"},{\"call\":\"close\",\"comment\":\"dynamic\",\"context\":\"straight\",\"id\":\"literal\",\"immediately\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":1,\"target\":\"long\"}],\"entry_ids\":{\"long\":1,\"multi_site\":0,\"shared\":0,\"short\":0},\"host_reads\":[\"StreamPhase\",\"_src_close_\",\"_src_high_\",\"_src_hl2_\",\"_src_hlc3_\",\"_src_hlcc4_\",\"_src_low_\",\"_src_ohlc4_\",\"_src_open_\",\"_src_series_active_\",\"_src_volume_\",\"commit_script_state\",\"config_\",\"configure_pine_strategy\",\"current_bar_\",\"fill_report\",\"get_input_double\",\"get_input_int\",\"get_input_string\",\"history_advances_new_bar\",\"inputs_\",\"last_error\",\"last_error_\",\"on_source_bar\",\"override_\",\"position_entry_price_\",\"prepare_script_run\",\"prev_chart_close\",\"restore_script_state\",\"run\",\"script_bars_processed\",\"set_input\",\"set_magnifier_volume_weighted\",\"set_strategy_override\",\"set_trade_history_streamable\",\"signed_position_size\",\"snapshot_script_state\",\"strategy_close\",\"strategy_entry\",\"stream_phase_\"],\"process_orders_on_close\":false,\"settings\":{\"close_entries_rule\":\"FIFO\",\"commission_type\":\"percent\",\"commission_value\":0.05,\"default_qty_type\":\"fixed\",\"default_qty_value\":2.0,\"initial_capital\":100000.0,\"margin_long\":100.0,\"margin_short\":100.0,\"pyramiding\":0,\"slippage\":1},\"unmodeled\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_id_sites_api_version(void) { return 1u; }
    int strategy_id_sites_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"strategy\":{\"ids\":{\"freshPerBar\":0}},\"version\":1}", json, capacity, required);
        });
    }
#endif
#endif
    int strategy_reads_trade_history(void) {
        return 0;
    }
}
