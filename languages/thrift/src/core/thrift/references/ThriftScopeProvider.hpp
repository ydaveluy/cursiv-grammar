#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace thrift {

// A file sees its own names, then those of the files it includes itself. A
// constant or a service of the file is seen below its declaration only.
class ThriftScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  // Where an enum is expected, a dotted name that nothing else answers to is
  // the value of that enum named by its last part.
  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;
};

}  // namespace thrift
