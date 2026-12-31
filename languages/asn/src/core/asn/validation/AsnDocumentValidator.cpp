#include "asn/validation/AsnDocumentValidator.hpp"

#include <algorithm>
#include <array>
#include <string_view>

#include "asn/ast.hpp"
#include "asn/references/AsnScopeProvider.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/IndexManager.hpp"

namespace asn {
namespace {

// The types and classes of the language that are read as names.
constexpr std::array<std::string_view, 28> kBuiltins{
    "ABSTRACT-SYNTAX",  "ANY",
    "BMPString",        "DATE",
    "DATE-TIME",        "DURATION",
    "EXTERNAL",         "GeneralString",
    "GeneralizedTime",  "GraphicString",
    "IA5String",        "ISO646String",
    "NumericString",    "OID-IRI",
    "ObjectDescriptor", "PrintableString",
    "RELATIVE-OID",     "RELATIVE-OID-IRI",
    "T61String",        "TIME",
    "TIME-OF-DAY",      "TYPE-IDENTIFIER",
    "TeletexString",    "UTCTime",
    "UTF8String",       "UniversalString",
    "VideotexString",   "VisibleString"};

}  // namespace

std::optional<cursiv::Diagnostic> AsnDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  const std::string_view name = site.referenceText;
  if (!cursiv::ast_cast<ast::Symbol>(site.container)) {
    if (std::ranges::find(kBuiltins, name) != kBuiltins.end() ||
        (writtenModule(site).empty() &&
         !importedFrom(*site.container, name).empty()) ||
        (name.front() >= 'a' && name.front() <= 'z' &&
         cursiv::ast_cast<ast::ActualParameter>(site.container->parent)))
      return std::nullopt;
  }
  // A module that nobody has loaded may declare any name. One that imports the
  // name reports it on its own `IMPORTS` line.
  if (const std::string_view from = sourceModule(site, name); !from.empty()) {
    const auto* const module = shared.indexManager->findByName({from, true});
    if (module == nullptr || !importedFrom(*module->node, name).empty())
      return std::nullopt;
  }
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace asn
