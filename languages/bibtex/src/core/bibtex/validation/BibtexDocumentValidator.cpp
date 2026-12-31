#include "bibtex/validation/BibtexDocumentValidator.hpp"

#include <algorithm>
#include <string_view>

#include "cursiv/utils/CaseFold.hpp"

namespace bibtex {
namespace {
// The months and journals that plain.bst and its relatives define.
constexpr std::string_view kStyleMacros[] = {
    "jan",   "feb",    "mar",      "apr",    "may",    "jun",   "jul",
    "aug",   "sep",    "oct",      "nov",    "dec",    "acmcs", "acta",
    "cacm",  "ibmjrd", "ibmsj",    "ieeese", "ieeetc", "ipl",   "jacm",
    "jcss",  "scp",    "sicomp",   "tocs",   "tods",   "tog",   "toms",
    "toois", "toplas", "ieeetcad", "tcs"};
}  // namespace

std::optional<cursiv::Diagnostic> BibtexDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (std::ranges::any_of(kStyleMacros, [&](std::string_view macro) {
        return cursiv::foldedEqual(macro, site.referenceText);
      }))
    return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace bibtex
