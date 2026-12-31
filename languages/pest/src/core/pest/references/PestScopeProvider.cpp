#include "pest/references/PestScopeProvider.hpp"

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "pest/workspace/PestWorkspaceManager.hpp"

namespace pest {

bool PestScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const document = reference.getDocument();
  return (document && target.documentId == document->id) ||
         shared.documents->getDocumentUri(target.documentId) == kLibraryUri;
}

}  // namespace pest
