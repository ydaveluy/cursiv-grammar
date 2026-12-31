#pragma once
#include <cstddef>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
namespace restructuredtext {
template <std::size_t Left, std::size_t Right>
inline constexpr auto inline_text = [](std::string_view t) {
  const auto body = t.substr(Left, t.size() - Left - Right);
  if (body.find('\\') == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    char c = body[i];
    if (c == '\\' && i + 1 < body.size()) {
      c = body[++i];
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
    }
    out += c;
  }
  return out;
};
// A name as targets and uses are compared: no escapes, no outer blanks, and one
// space for each run of blanks.
inline std::string normalized_name(std::string_view t) {
  const std::string text = inline_text<0, 0>(t);
  std::string out;
  out.reserve(text.size());
  bool blank = false;
  for (const char c : text) {
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      blank = !out.empty();
      continue;
    }
    if (blank) out += ' ';
    blank = false;
    out += c;
  }
  return out;
}
inline constexpr auto target_name = [](std::string_view t) {
  t = t.substr(1, t.size() - 2);  // underscore and colon
  if (t.size() >= 2 && t.front() == '`' && t.back() == '`')
    t = t.substr(1, t.size() - 2);
  return normalized_name(t);
};
// _`target name`
inline constexpr auto inline_target_name = [](std::string_view t) {
  return normalized_name(t.substr(2, t.size() - 3));
};
}  // namespace restructuredtext
