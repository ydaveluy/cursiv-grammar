#include "protobuf/references/ProtobufScopeComputation.hpp"

#include <string>
#include <string_view>

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "protobuf/references/Names.hpp"

namespace protobuf {

std::vector<cursiv::AstNodeDescription>
ProtobufScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  std::vector<cursiv::AstNodeDescription> exported;
  const auto* const root = document.parseResult.valueAs<ast::Document>();
  if (root == nullptr) return exported;
  for (cursiv::AstNode* const node : document.parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    std::string_view name;
    if (const auto* message = cursiv::ast_cast<ast::MessageDef>(node))
      name = message->name;
    else if (const auto* enumeration = cursiv::ast_cast<ast::EnumDef>(node))
      name = enumeration->name;
    else if (const auto* service = cursiv::ast_cast<ast::ServiceDef>(node))
      name = service->name;
    if (name.empty()) continue;
    const std::string scope = scopeOf(node->parent, packageOf(*root));
    if (!scope.empty()) name = document.keepText(scope, ".", name);
    exported.push_back(cursiv::describe(*node, name, document.id));
  }
  return exported;
}

}  // namespace protobuf
