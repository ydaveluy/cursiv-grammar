#include "asn/references/AsnScopeComputation.hpp"

#include "asn/ast.hpp"
#include "cursiv/workspace/Document.hpp"

namespace asn {

std::vector<cursiv::AstNodeDescription>
AsnScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  // The modules themselves come from the default.
  auto exported =
      DefaultScopeComputation::collectExportedSymbols(document, token);
  const auto* const root = document.parseResult.valueAs<ast::Modules>();
  if (root == nullptr) return exported;
  for (const ast::Module* const module : root->modules) {
    const auto add = [&](cursiv::AstNode& node, std::string_view name) {
      cursiv::throwIfCancelled(token);
      exported.push_back(cursiv::describe(
          node, document.keepText(module->name, ".", name), document.id));
    };
    for (ast::Decl* const decl : module->assignments) add(*decl, decl->name);
    for (const ast::ImportsFromModule* const list : module->imports)
      for (ast::Symbol* const symbol : list->symbols)
        add(*symbol, symbol->name.refText);
  }
  return exported;
}

void AsnScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (const auto* const symbol = cursiv::ast_cast<ast::Symbol>(&node)) {
    if (const auto* const list =
            cursiv::ast_cast<ast::ImportsFromModule>(symbol->parent))
      symbols.add(list->parent,
                  cursiv::describe(node, symbol->name.refText, document.id));
    return;
  }
  DefaultScopeComputation::addLocalSymbol(node, document, symbols);
}

}  // namespace asn
