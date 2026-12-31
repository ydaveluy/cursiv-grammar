#include "bibtex/references/BibtexScopeProvider.hpp"

#include "bibtex/ast.hpp"
#include "cursiv/utils/CaseFold.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"

namespace bibtex {

const cursiv::AstNodeDescription* BibtexScopeProvider::getScopeEntry(
    const cursiv::ReferenceInfo& reference, std::string_view name) const {
  const cursiv::AstNodeDescription* last = nullptr;
  (void)visitScopeEntries(reference, name,
                          [&](const cursiv::AstNodeDescription& entry) {
                            if (!last || entry.documentId == last->documentId)
                              last = &entry;
                            return true;
                          });
  return last;
}

bool BibtexScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  // Completion asks from a node it made, which stands where its parent does.
  const cursiv::AstNode* at = reference.container;
  while (at->cstNodeId == cursiv::kNoNode) at = at->parent;
  if (target.documentId == reference.getDocument()->id &&
      target.symbolId >= at->cstNodeId)
    return false;
  for (; at; at = at->parent)
    if (const auto* const own = cursiv::ast_cast<ast::StringMacro>(at))
      return !cursiv::foldedEqual(own->name, target.name);
  return true;
}

}  // namespace bibtex
