#include "bicep/validation/BicepDocumentValidator.hpp"

#include <string>
#include <string_view>

#include "bicep/ast.hpp"
#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/workspace/Document.hpp"

namespace bicep {
namespace {

bool isImported(const ast::Program& program, std::string_view name) {
  for (const ast::Stmt* const statement : program.body) {
    if (const auto* import = cursiv::ast_cast<ast::ImportDecl>(statement)) {
      // An extension without an alias is known by its own name.
      const auto* const own =
          cursiv::ast_cast<ast::Ident>(import->specification);
      if (import->alias == name ||
          (import->alias.empty() && own && own->symbol.refText == name))
        return true;
    } else if (const auto* from =
                   cursiv::ast_cast<ast::CompileTimeImportDecl>(statement)) {
      if (from->alias == name) return true;
      for (const ast::ImportedSymbol* const symbol : from->symbols)
        if ((symbol->alias.empty() ? symbol->name : symbol->alias) == name)
          return true;
    }
  }
  return false;
}

}  // namespace

std::optional<cursiv::Diagnostic> BicepDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  const auto name = site.referenceText;
  // `extension kubernetes` names the extension itself.
  if (name == "az" || name == "sys" || name == "this" ||
      cursiv::ast_cast<ast::ImportDecl>(site.container->parent))
    return std::nullopt;
  const auto* const program =
      site.getDocument()->parseResult.valueAs<ast::Program>();
  if (program && isImported(*program, name)) return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic)
    diagnostic->message = "The name \"" + std::string(name) +
                          "\" does not exist in the current context.";
  return diagnostic;
}

}  // namespace bicep
