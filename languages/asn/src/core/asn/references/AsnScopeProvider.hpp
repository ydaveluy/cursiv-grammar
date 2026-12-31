#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace asn {

// The module whose `IMPORTS` list `name`, seen from `node`, or nothing.
[[nodiscard]] std::string_view importedFrom(const cursiv::AstNode& node,
                                            std::string_view name);

// The module that a reference names itself: the one after `FROM` for a name of
// `IMPORTS`, or the one written before the dot.
[[nodiscard]] std::string_view writtenModule(
    const cursiv::ReferenceInfo& reference);

// The other module that a reference takes `name` from: the one of its
// `IMPORTS` entry, or the one written before the dot. Nothing for a local name.
[[nodiscard]] std::string_view sourceModule(
    const cursiv::ReferenceInfo& reference, std::string_view name);

// A name links to its module first, then to the module it is imported from,
// however many modules hand it on.
class AsnScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  // The assignment `name` that the module `from` declares or imports.
  bool visitImported(
      const cursiv::ReferenceInfo& reference, std::string_view from,
      std::string_view name,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const;
};

}  // namespace asn
