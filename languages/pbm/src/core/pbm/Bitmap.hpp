#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "pbm/ast.hpp"
namespace pbm {
namespace detail {
inline std::optional<std::uint32_t> readDimension(std::string_view& text) {
  std::uint64_t value = 0;
  std::size_t end = 0;
  while (end < text.size() && text[end] >= '0' && text[end] <= '9') {
    value = value * 10 + (text[end++] - '0');
    if (value > 2147483637) return {};
  }
  if (end == 0) return {};
  text.remove_prefix(end);
  return static_cast<std::uint32_t>(value);
}
}  // namespace detail

inline std::optional<std::uint32_t> dimension(std::string_view text) {
  const auto value = detail::readDimension(text);
  return text.empty() ? value : std::nullopt;
}
struct Bitmap {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<bool> pixels;
  std::string_view code;
  std::string_view message;
  explicit operator bool() const { return code.empty(); }
  std::uint64_t stride() const { return (std::uint64_t(width) + 7) / 8; }
  std::uint64_t pixelCount() const { return std::uint64_t(width) * height; }
};
inline Bitmap validateBitmap(const ast::Image& image) {
  Bitmap out;
  const auto fail = [&](std::string_view code, std::string_view message) {
    out.code = code;
    out.message = message;
    return out;
  };
  if (image.magic != "P1" && image.magic != "P4")
    return fail("pbm.magic", "Expected a P1 or P4 bitmap.");
  const auto width = dimension(image.width), height = dimension(image.height);
  if (!width || !height)
    return fail(
        "pbm.dimension",
        "A dimension needs decimal digits and must not exceed 2147483637.");
  out.width = *width;
  out.height = *height;
  if (image.separator.empty() ||
      (image.separator.front() == '#' && image.separator.back() != '\n' &&
       image.separator.back() != '\r'))
    return fail(
        "pbm.header",
        "The height needs a terminating byte or a complete comment line.");
  const bool binary = image.magic == "P4";
  const auto expected = binary ? out.stride() * out.height : out.pixelCount();
  const auto actual = binary ? image.raster.size() : image.table.size();
  if (actual < expected) {
    if (!binary && !image.raster.empty()) {
      if (!image.raster.starts_with('#'))
        return fail("pbm.pixel", "A plain pixel must be 0 or 1.");
      if (image.raster.find_first_of("\r\n") == std::string_view::npos)
        return fail("pbm.comment", "A comment needs a line ending.");
    }
    return fail("pbm.raster",
                binary ? "The binary raster needs ceil(width / 8) bytes per row."
                       : "The plain raster needs width * height pixels.");
  }
  const auto tail = binary ? image.raster.substr(expected) : image.raster;
  if ((!binary && actual > expected) ||
      (!tail.empty() && tail.find_first_not_of(" \t\n\r\f\v") != tail.npos))
    return fail("pbm.trailing", "Unexpected data after the raster.");
  return out;
}
inline Bitmap read_bitmap(const ast::Image& image) {
  Bitmap out = validateBitmap(image);
  if (!out || out.pixelCount() == 0) return out;
  if (image.magic == "P4") {
    const auto stride = out.stride();
    out.pixels.reserve(static_cast<std::size_t>(out.pixelCount()));
    for (std::uint32_t row = 0; row < out.height; ++row)
      for (std::uint32_t col = 0; col < out.width; ++col)
        out.pixels.push_back(
            (static_cast<unsigned char>(image.raster[row * stride + col / 8]) >>
             (7 - col % 8)) &
            1);
  } else {
    out.pixels.assign(image.table.begin(), image.table.end());
  }
  return out;
}
}  // namespace pbm
