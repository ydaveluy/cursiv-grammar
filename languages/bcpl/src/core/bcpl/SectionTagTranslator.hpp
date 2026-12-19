#pragma once

#include <string_view>

#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace bcpl {

// Richards §2.1.4: a tagged close also closes sections nested inside the
// matching opener. Keep the written tags; insert only the implicit closers.
class SectionTagTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view uri, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& cancelToken) const override;
};

}  // namespace bcpl
