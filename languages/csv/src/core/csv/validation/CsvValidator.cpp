#include "csv/validation/CsvValidator.hpp"

#include <memory>

#include "csv/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace csv {

void CsvValidator::checkRowFieldCount(
    const ast::Doc& doc, cursiv::ValidationAcceptor& accept) const {
  if (doc.rows.empty() || !doc.rows.front()) return;
  const auto count = doc.rows.front()->fields.size();
  for (const auto* row : doc.rows)
    if (row && row->fields.size() != count)
      accept.warning(*row,
                     "Row has a different number of fields than the first row.");
}

void register_validation_checks(CsvCoreServices& services) {
  using V = CsvValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkRowFieldCount>(
      *services.validator);
}

}  // namespace csv
