#pragma once

#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/utils/DocumentCache.hpp"

namespace cto {

// A type is one that an `import` of its namespace names, or else one of the
// file.
class CtoScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit CtoScopeProvider(const cursiv::CoreServices& services);

  // Whether a file outside the workspace could declare the name of `reference`.
  [[nodiscard]] bool mayBeOutside(const cursiv::ReferenceInfo& reference) const;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  // A declared name in a namespace.
  struct Source {
    std::string_view space, name;
  };
  // What a file imports: names under the name it uses for them, and whole
  // namespaces.
  struct Imports {
    std::unordered_map<std::string_view, Source> names;
    std::vector<std::string_view> wildcards;
  };
  [[nodiscard]] std::shared_ptr<const Imports> importsOf(
      const cursiv::Document& document) const;
  // The declaration that `written` asks for, unless only a wildcard can.
  [[nodiscard]] std::optional<Source> sourceOf(
      const cursiv::ReferenceInfo& reference, std::string_view written) const;
  [[nodiscard]] bool hasNamespace(const cursiv::ReferenceInfo& reference,
                                  std::string_view space) const;

  cursiv::DocumentCache<std::shared_ptr<const Imports>> _imports;
};

}  // namespace cto
