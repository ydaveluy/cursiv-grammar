#pragma once

#include <string_view>

#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace java {

// Java's Unicode-input translation (JLS 3.3), with javac's rules: the parser
// reads the translated text, while every offset stays the document's.
class UnicodeEscapeTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view uri, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& cancelToken) const override;
};

}  // namespace java
