#pragma once
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "pbm/Bitmap.hpp"

namespace pbm {
namespace detail {

constexpr bool magic(std::string_view text) {
  return text.size() >= 2 && text[0] == 'P' && text[1] >= '0' && text[1] <= '9';
}

inline void separator(std::string_view& text) {
  if (text.starts_with('#')) {
    const auto end = text.find_first_of("\r\n");
    if (end == text.npos) {
      text = {};
      return;
    }
    text.remove_prefix(end);
  }
  if (!text.empty()) text.remove_prefix(1);
}

inline std::optional<std::uint32_t> number(std::string_view& text) {
  while (!text.empty() && (text.front() == ' ' || text.front() == '\t' ||
                           text.front() == '\r' || text.front() == '\n' ||
                           text.front() == '#'))
    separator(text);
  return readDimension(text);
}

inline std::optional<std::uint64_t> rasterSize(std::string_view& text,
                                               bool binary) {
  const auto width = number(text);
  if (!width || text.empty()) return {};
  separator(text);
  const auto height = number(text);
  if (!height || text.empty()) return {};
  separator(text);
  const Bitmap size{*width, *height, {}, {}, {}};
  return binary ? size.stride() * *height : size.pixelCount();
}

enum class End { Last, Empty, More };

// A new magic number must follow the last padded row.
inline std::size_t nextFrame(std::string_view text, std::uint64_t count) {
  if (count >= text.size()) return text.npos;
  if (magic(text.substr(count))) return count;
  const auto at = text.find_first_not_of(" \t\r\n\f\v", count);
  return at != text.npos && magic(text.substr(at)) ? at : text.npos;
}

template <End Kind>
inline std::size_t binaryDigit(std::string_view text) {
  if (!text.starts_with('4')) return 0;
  text.remove_prefix(1);
  const auto count = rasterSize(text, true);
  const auto at = count ? nextFrame(text, *count) : text.npos;
  const auto end = at == text.npos ? End::Last : at == 0 ? End::Empty : End::More;
  return end == Kind ? 1 : 0;
}

inline std::size_t sizedRaster(std::string_view text) {
  std::size_t size;
  const auto end = text.data() + text.size();
  const auto [colon, error] = std::from_chars(text.data(), end, size);
  if (error != std::errc{} || colon == end || *colon != ':') return 0;
  const auto prefix = std::size_t(colon + 1 - text.data());
  return size <= text.size() - prefix ? prefix + size : 0;
}

inline std::size_t raster(std::string_view text) {
  std::size_t incomplete = text.npos;
  for (auto i = text.find('P', 1); i != text.npos; i = text.find('P', i + 1)) {
    if (!magic(text.substr(i))) continue;
    auto header = text.substr(i + 2);
    if (text[i + 1] == '4' && header.starts_with('!')) return i;
    const auto count = rasterSize(header, text[i + 1] == '4');
    if (count && *count <= header.size()) return i;
    incomplete = i;
  }
  return incomplete == text.npos ? text.size() : incomplete;
}

}  // namespace detail
}  // namespace pbm
