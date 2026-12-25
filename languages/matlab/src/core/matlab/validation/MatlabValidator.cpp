#include "matlab/validation/MatlabValidator.hpp"

#include <memory>

#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "matlab/CoreServices.hpp"

namespace matlab {

void MatlabValidator::checkEnd(const ast::EndExpr& end,
                               cursiv::ValidationAcceptor& accept) const {
  if (!cursiv::containerOfType<ast::IndexArg>(&end))
    accept.error(end, "'end' has a value only inside an index.");
}

void MatlabValidator::checkIgnoredOutput(
    const ast::IgnoredOutput& output,
    cursiv::ValidationAcceptor& accept) const {
  const auto* list = cursiv::containerOfType<ast::ArrayLit>(&output);
  const auto* assignment =
      list ? cursiv::ast_cast<ast::AssignStmt>(cursiv::parentOf(*list))
           : nullptr;
  if (!assignment || assignment->target != list || list->rows.size() != 1)
    accept.error(output, "'~' ignores an output only in an output list.");
}

void register_validation_checks(MatlabCoreServices& services) {
  using V = MatlabValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkEnd, &V::checkIgnoredOutput>(
          *services.validator);
}

}  // namespace matlab
