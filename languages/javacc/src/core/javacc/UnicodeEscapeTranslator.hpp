#pragma once
#include <string_view>

#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace javacc {
// JavaCC7 JavaCharStream, before tokenization; source remapping is Cursiv's.
class UnicodeEscapeTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view uri, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& cancelToken) const override;
};
}  // namespace javacc
