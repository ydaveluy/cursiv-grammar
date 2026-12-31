#include "flatbuffers/references/FlatbuffersScopeComputation.hpp"

#include <string_view>

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "flatbuffers/ast.hpp"
#include "flatbuffers/references/Namespaces.hpp"

namespace flatbuffers {

std::vector<cursiv::AstNodeDescription>
FlatbuffersScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  std::vector<cursiv::AstNodeDescription> exported;
  const auto* const schema = document.parseResult.valueAs<ast::Schema>();
  if (schema == nullptr) return exported;
  for (ast::Decl* const decl : schema->declarations) {
    cursiv::throwIfCancelled(token);
    auto name = services.nameProvider->getName(*decl);
    if (!name || name->empty()) continue;
    const std::string_view space = namespaceOf(*schema, *decl);
    if (!space.empty()) name = document.keepText(space, ".", *name);
    exported.push_back(cursiv::describe(*decl, *name, document.id));
  }
  return exported;
}

}  // namespace flatbuffers
