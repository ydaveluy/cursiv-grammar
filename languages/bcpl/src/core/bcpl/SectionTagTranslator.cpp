#include "bcpl/SectionTagTranslator.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace bcpl {
namespace {
bool space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' ||
         c == '\v';
}
std::size_t tag_end(std::string_view source, std::size_t at) {
  while (at < source.size()) {
    const char c = source[at];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '_' ||
        (c == '.' && (at + 1 == source.size() || source[at + 1] != '.')))
      ++at;
    else
      break;
  }
  return at;
}
std::size_t line_comment_end(std::string_view source, std::size_t at,
                             char other) {
  while (at < source.size() && source[at] != '\n' && source[at] != other) ++at;
  return at;
}
std::size_t quoted_end(std::string_view source, std::size_t at) {
  const char quote = source[at++];
  // A character literal or a continuation takes its next byte as data,
  // even when that byte is the delimiter.
  bool literal = quote == '\'';
  const auto skipCR = [&](std::size_t pos) {
    while (pos < source.size() && source[pos] == '\r') ++pos;
    return pos;
  };
  while (at < source.size()) {
    const char c = source[at++];
    if (c == '\r') continue;
    if (c == quote && !literal) return at;
    literal = false;
    if (c != '*') continue;
    at = skipCR(at);
    if (at == source.size()) break;
    if (source[at] == '#') {
      const auto mode = skipCR(at + 1);
      if (mode < source.size() && std::string_view("uUgG").find(source[mode]) !=
                                      std::string_view::npos) {
        at = mode + 1;
        literal = true;
        continue;
      }
    }
    std::size_t next = at;
    while (next < source.size()) {
      if (space(source[next])) {
        ++next;
      } else if (source[next] == '/') {
        next = skipCR(next + 1);
        if (next == source.size() || source[next] != '/') break;
        next = line_comment_end(source, next + 1, '\f');
      } else
        break;
    }
    literal = next != at && next < source.size() && source[next] == '*';
    at = literal ? next + 1 : at + 1;
  }
  return at;
}
}  // namespace

void SectionTagTranslator::translate(
    std::string_view /*uri*/, std::string_view source,
    cursiv::SourceTranslation& out,
    const cursiv::CancellationToken& /*cancelToken*/) const {
  std::vector<std::string_view> stack;
  for (std::size_t at = 0; at < source.size();) {
    const char c = source[at];
    if (c == '/') {
      ++at;
      if (at == source.size()) break;
      if (source[at] == '/') {
        at = line_comment_end(source, at + 1, '\r');
      } else if (source[at] == '*') {
        ++at;
        std::size_t depth = 1;
        while (at + 1 < source.size() && depth) {
          if (source[at] == '/' && source[at + 1] == '*') {
            ++depth;
            at += 2;
          } else if (source[at] == '*' && source[at + 1] == '/') {
            --depth;
            at += 2;
          } else
            ++at;
        }
        if (depth) break;
      }
      continue;
    }
    if (c == '"' || c == '\'') {
      at = quoted_end(source, at);
      continue;
    }
    bool open = c == '{';
    auto end = at + 1;
    std::string_view tag;
    if (c == '$') {
      if (end == source.size() || (source[end] != '(' && source[end] != ')')) {
        ++at;
        continue;
      }
      open = source[end] == '(';
      end = tag_end(source, at + 2);
      tag = source.substr(at + 2, end - at - 2);
    } else if (!open && c != '}') {
      ++at;
      continue;
    }
    if (open)
      stack.push_back(tag);
    else if (tag.empty()) {
      if (stack.empty())
        out.error(at, end, "Section closer has no opener.");
      else {
        if (!stack.back().empty())
          out.error(at, end, "A tagged BCPL section needs a tagged closer.");
        stack.pop_back();
      }
    } else {
      std::size_t match = stack.size();
      while (match && stack[match - 1] != tag) --match;
      if (!match) {
        // Conservative local diagnostic. Historical front ends may recover
        // differently here; no native rejection equivalence is claimed.
        out.error(at, end, "Section tag has no matching open section.");
      } else {
        std::string closers;
        for (std::size_t i = match; i < stack.size(); ++i) closers += "} ";
        if (!closers.empty()) out.replace(at, at, closers);
        stack.resize(match - 1);
      }
    }
    at = end;
  }
}

}  // namespace bcpl
