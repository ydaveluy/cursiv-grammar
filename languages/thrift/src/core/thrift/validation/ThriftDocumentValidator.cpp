#include "thrift/validation/ThriftDocumentValidator.hpp"

#include <algorithm>
#include <string>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "thrift/ast.hpp"
#include "thrift/references/Includes.hpp"

namespace thrift {

std::optional<cursiv::Diagnostic> ThriftDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (const auto* const document = site.getDocument();
      document != nullptr &&
      std::ranges::any_of(includedFiles(*document, site.referenceText),
                          [&](const std::string& uri) {
                            return !shared.documents->hasDocument(uri);
                          }))
    return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic && cursiv::ast_cast<ast::ConstRef>(site.container) != nullptr)
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace thrift
