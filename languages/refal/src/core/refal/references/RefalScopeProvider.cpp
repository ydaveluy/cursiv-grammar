#include "refal/references/RefalScopeProvider.hpp"

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "refal/workspace/RefalWorkspaceManager.hpp"

namespace refal {

bool RefalScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const document = reference.getDocument();
  return (document && target.documentId == document->id) ||
         shared.documents->getDocumentUri(target.documentId) == kLibraryUri;
}

}  // namespace refal
