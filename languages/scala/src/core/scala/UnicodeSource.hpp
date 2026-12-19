#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace scala {
struct UnicodeSourceEscape {
  std::size_t end;
  std::uint16_t unit;
  bool valid;
};
// One eligible escape at this source offset, not a second preprocessing pass.
std::optional<UnicodeSourceEscape> unicode_escape_at(std::string_view source,
                                                     std::size_t begin);
// The parser reads the text with every eligible escape replaced.
class UnicodeEscapeTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view uri, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& cancelToken) const override;
};
}  // namespace scala
