#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "wat/ast.hpp"

namespace wat {

// The name space a `$name` is looked up in. The other names (types, tables,
// memories, tags, segments and fields) are not linked.
enum class NameSpace { None, Function, Global, Local, Label };

NameSpace nameSpaceOf(const ast::Use& use);

// A file sees its own names only, each in the name space its place asks for.
class WatScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace wat
