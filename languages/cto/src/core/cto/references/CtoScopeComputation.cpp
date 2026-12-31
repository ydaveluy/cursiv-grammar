#include "cto/references/CtoScopeComputation.hpp"

#include "cto/ast.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"

namespace cto {

std::vector<cursiv::AstNodeDescription>
CtoScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  auto exported =
      DefaultScopeComputation::collectExportedSymbols(document, token);
  if (auto* const model = document.parseResult.valueAs<ast::Model>();
      model != nullptr && !model->namespaceName.empty())
    exported.push_back(
        cursiv::describe(*model, model->namespaceName, document.id));
  return exported;
}

}  // namespace cto
