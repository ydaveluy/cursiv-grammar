#pragma once

#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

#include "cursiv/text/scalar_at.hpp"
#include "cursiv/text/unicode/UnicodeRanges.hpp"

namespace fen {
inline std::optional<std::string> counter_value(std::string_view text) {
  bool negative = false;
  if (text.starts_with('+') || text.starts_with('-')) {
    negative = text.front() == '-';
    text.remove_prefix(1);
  }
  std::string result;
  bool digit = false;
  const auto* range = std::begin(cursiv::unicode::kNd);
  while (!text.empty()) {
    const auto b = static_cast<unsigned char>(text.front());
    if (b == '_') {
      if (!digit) return {};
      text.remove_prefix(1);
      digit = false;
      continue;
    }
    std::size_t length = 1;
    if (b >= '0' && b <= '9') {
      result += static_cast<char>(b);
    } else {
      if (b < 0x80) return {};
      const auto cp = cursiv::scalarAt(text.data(), text.size(), length);
      if (cp < range->lo || cp > range->hi) {
        range = std::ranges::lower_bound(cursiv::unicode::kNd, cp, {},
                                         &cursiv::unicode::Range::hi);
        if (range == std::end(cursiv::unicode::kNd) || cp < range->lo) return {};
      }
      result += static_cast<char>('0' + (cp - range->lo) % 10);
    }
    text.remove_prefix(length);
    digit = true;
  }
  if (!digit) return {};
  const auto start = result.find_first_not_of('0');
  if (start == result.npos) return std::string("0");
  if (negative) return {};
  if (start) result.erase(0, start);
  return result;
}
}  // namespace fen
