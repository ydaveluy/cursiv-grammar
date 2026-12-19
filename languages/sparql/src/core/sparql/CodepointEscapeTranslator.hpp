#pragma once

#include <string_view>

#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace sparql {

// SPARQL1.0 Annex A.2: one global pass before tokenization, not a string or
// identifier escape. Every offset stays the document's.
class CodepointEscapeTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view uri, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& cancelToken) const override;
};

}  // namespace sparql
