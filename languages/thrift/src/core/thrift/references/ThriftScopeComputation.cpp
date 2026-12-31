#include "thrift/references/ThriftScopeComputation.hpp"

#include <string>
#include <string_view>

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "thrift/ast.hpp"
#include "thrift/references/Includes.hpp"

namespace thrift {

std::vector<cursiv::AstNodeDescription>
ThriftScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  std::vector<cursiv::AstNodeDescription> exported;
  const auto* const root = document.parseResult.valueAs<ast::Document>();
  if (root == nullptr) return exported;
  const std::string file = cursiv::uriFileName(document.uri);
  const std::string_view program = programName(file);
  for (ast::Definition* const definition : root->definitions) {
    cursiv::throwIfCancelled(token);
    const auto name = services.nameProvider->getName(*definition);
    if (!name || name->empty()) continue;
    const std::string_view qualified = document.keepText(program, ".", *name);
    exported.push_back(cursiv::describe(*definition, qualified, document.id));
    if (const auto* const owner = cursiv::ast_cast<ast::EnumDef>(definition))
      for (ast::EnumField* const value : owner->fields)
        exported.push_back(cursiv::describe(
            *value, document.keepText(qualified, ".", value->name),
            document.id));
  }
  return exported;
}

void ThriftScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (const auto* const value = cursiv::ast_cast<ast::EnumField>(&node)) {
    const auto* const owner = cursiv::ast_cast<ast::EnumDef>(value->parent);
    if (owner != nullptr && !owner->name.empty())
      symbols.add(owner->parent,
                  cursiv::describe(
                      node, symbols.keepText(owner->name, ".", value->name),
                      document.id));
  } else if (cursiv::ast_cast<ast::Definition>(&node) != nullptr) {
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
}

}  // namespace thrift
