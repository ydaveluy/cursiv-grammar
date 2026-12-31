#pragma once

#include <charconv>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace newick {
inline std::optional<double> length_value(std::string_view text) {
  const auto space = [](char c) { return c == ' ' || (c >= '\t' && c <= '\r'); };
  while (!text.empty() && space(text.front())) text.remove_prefix(1);
  while (!text.empty() && space(text.back())) text.remove_suffix(1);
  if (text.empty()) return std::nullopt;
  std::string normalized;
  if (text.find('_') != std::string_view::npos) {
    for (std::size_t i = 0; i < text.size(); ++i) {
      if (text[i] != '_')
        normalized += text[i];
      else if (i == 0 || i + 1 == text.size() || text[i - 1] < '0' ||
               text[i - 1] > '9' || text[i + 1] < '0' || text[i + 1] > '9')
        return std::nullopt;
    }
    text = normalized;
  }
  const bool negative = text.starts_with('-');
  if (negative || text.starts_with('+')) {
    text.remove_prefix(1);
    if (text.empty() || text.starts_with('-') || text.starts_with('+'))
      return std::nullopt;
  }
  if ((text.front() >= 'a' && text.front() <= 'z') ||
      (text.front() >= 'A' && text.front() <= 'Z')) {
    std::string word(text);
    for (char& c : word)
      if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (word != "inf" && word != "infinity" && word != "nan")
      return std::nullopt;
  }
  double value = 0;
  const auto [end, ec] =
      std::from_chars(text.data(), text.data() + text.size(), value);
  if (end != text.data() + text.size()) return std::nullopt;
  if (ec == std::errc::result_out_of_range) {
    std::istringstream input{std::string(text)};
    input.imbue(std::locale::classic());
    input >> value;
    if (value == std::numeric_limits<double>::max())
      value = std::numeric_limits<double>::infinity();
  } else if (ec != std::errc{})
    return std::nullopt;
  return negative ? -value : value;
}
}  // namespace newick
