#include "protobuf/ProtobufRenameProvider.hpp"

#include <string>

#include "cursiv/references/References.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "protobuf/ast.hpp"

namespace protobuf {
namespace {

// The part of a dotted name in `span` that has `after` parts after it, or an
// empty range when the name is not written that far.
cursiv::TextRange namePart(const cursiv::Cst& cst, cursiv::TextRange span,
                           std::size_t after) {
  for (auto at = cst.leafAfter(span.end - 1);; at = cst.leafBefore(at)) {
    if (at < cst.size()) {
      const auto& leaf = cst[at];
      if (leaf.begin < span.begin) break;
      if (!leaf.isHidden() && cst.text(leaf) != "." && after-- == 0)
        return {leaf.begin, leaf.end};
    }
    if (at == 0) break;
  }
  return {span.begin, span.begin};
}

}  // namespace

std::optional<cursiv::Range> ProtobufRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto& text = document.textDocument();
  const auto found = services.references->findDeclarations(
      document, text.offsetAt(position, token), token);
  if (found && cursiv::ast_cast<ast::Package>(found.targets.front()))
    return std::nullopt;
  if (found && (cursiv::ast_cast<ast::MessageDef>(found.targets.front()) ||
                cursiv::ast_cast<ast::EnumDef>(found.targets.front()))) {
    const auto part = namePart(document.parseResult.cst(), found.span, 0);
    return text.rangeAt(part.begin, part.end, token);
  }
  return DefaultRenameProvider::prepareRename(document, position, token);
}

std::vector<ProtobufRenameProvider::RenameSite>
ProtobufRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  if (cursiv::ast_cast<ast::Package>(targets.front())) return {};
  const auto* const renamed =
      cursiv::ast_cast<ast::MessageDef>(targets.front());
  const auto* const enumeration =
      cursiv::ast_cast<ast::EnumDef>(targets.front());
  if (renamed == nullptr && enumeration == nullptr)
    return DefaultRenameProvider::renameSites(targets, newName, token);
  std::vector<RenameSite> sites;

  // Rewrites the part of each name of `node` that is followed by `depth` parts.
  const auto collect = [&](const cursiv::AstNode* node, std::size_t depth) {
    for (const auto& row : services.references->findReferences(
             {&node, 1}, {depth == 0, cursiv::kNoDocument}, token)) {
      cursiv::throwIfCancelled(token);
      const auto source = shared.documents->getDocument(row.sourceDocumentId);
      if (!source) continue;
      const cursiv::TextRange span{row.sourceBegin, row.sourceEnd};
      const auto part = namePart(source->parseResult.cst(), span, depth);
      if (part.begin == part.end) continue;
      std::string name(source->textDocument().getText().substr(
          span.begin, span.end - span.begin));
      name.replace(part.begin - span.begin, part.end - part.begin, newName);
      sites.push_back({source->id, span, std::move(name)});
    }
  };
  collect(targets.front(), 0);
  const auto* const home = targets.front()->getDocument();
  if (renamed == nullptr || home == nullptr) return sites;
  // The types declared inside the message, which names reach through it.
  for (const cursiv::AstNode* node : home->parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    if (!cursiv::ast_cast<ast::MessageDef>(node) &&
        !cursiv::ast_cast<ast::EnumDef>(node))
      continue;
    std::size_t depth = 0;
    for (const auto* around = node->parent; around; around = around->parent) {
      if (!cursiv::ast_cast<ast::MessageDef>(around)) continue;
      ++depth;
      if (around == renamed) {
        collect(node, depth);
        break;
      }
    }
  }
  return sites;
}

}  // namespace protobuf
