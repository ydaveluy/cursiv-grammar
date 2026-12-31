#include "thrift/ThriftRenameProvider.hpp"

#include <string>
#include <utility>

#include "cursiv/references/References.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "thrift/ast.hpp"

namespace thrift {

std::optional<cursiv::Range> ThriftRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto& text = document.textDocument();
  const auto found = services.references->findDeclarations(
      document, text.offsetAt(position, token), token);
  auto [begin, end] = found.span;
  if (begin >= end) return std::nullopt;
  if (found && !cursiv::ast_cast<ast::TypeAnnotation>(found.targets.front()))
    begin += text.getText().substr(begin, end - begin).rfind('.') + 1;
  return text.rangeAt(begin, end, token);
}

std::vector<ThriftRenameProvider::RenameSite> ThriftRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  // Only an annotation is declared with dots: `cpp.type`.
  if (cursiv::ast_cast<ast::TypeAnnotation>(targets.front()))
    return DefaultRenameProvider::renameSites(targets, newName, token);
  std::vector<RenameSite> sites;
  if (newName.find('.') != newName.npos) return sites;

  // Rewrites the last part of the names of `nodes`, or the part before it
  // where it is `enumName`.
  const auto collect = [&](std::span<const cursiv::AstNode* const> nodes,
                           std::string_view enumName = {}) {
    const bool last = enumName.empty();
    for (const auto& row : services.references->findReferences(
             nodes, {last, cursiv::kNoDocument}, token)) {
      cursiv::throwIfCancelled(token);
      const auto source = shared.documents->getDocument(row.sourceDocumentId);
      if (!source) continue;
      std::string name(source->textDocument().getText().substr(
          row.sourceBegin, row.sourceEnd - row.sourceBegin));
      const auto end = last ? name.size() : name.rfind('.');
      const auto begin = name.rfind('.', end - 1) + 1;
      if (!last &&
          std::string_view(name).substr(begin, end - begin) != enumName)
        continue;
      name.replace(begin, end - begin, newName);
      sites.push_back(
          {source->id, {row.sourceBegin, row.sourceEnd}, std::move(name)});
    }
  };
  collect(targets);
  if (const auto* const renamed =
          cursiv::ast_cast<ast::EnumDef>(targets.front())) {
    const std::vector<const cursiv::AstNode*> values(renamed->fields.begin(),
                                                     renamed->fields.end());
    collect(values, renamed->name);
  }
  return sites;
}

}  // namespace thrift
