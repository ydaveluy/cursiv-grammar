#include "bison/references/BisonScopeProvider.hpp"

#include "bison/workspace/BisonWorkspaceManager.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace bison {

bool BisonScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto library = shared.documents->getDocumentId(kLibraryUri);
  return DefaultScopeProvider::visitGlobalScope(
      reference, query, [&](const cursiv::AstNodeDescription& entry) {
        return entry.documentId != library || visitor(entry);
      });
}

}  // namespace bison
