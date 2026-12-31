// Installs the services of the csv language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "csv/CoreServices.hpp"
#include "csv/generated/Csv/Module.hpp"
#include "csv/validation/CsvValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace csv {

void install_core_module(CsvCoreServices& services) {
  csv::generated::Csv::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace csv
