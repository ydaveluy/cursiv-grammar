// Installs the services of the csv language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "csv/CoreServices.hpp"
#include "csv/generated/Csv/Module.hpp"
#include "csv/validation/CsvValidator.hpp"

namespace csv {

void install_core_module(CsvCoreServices& services) {
  csv::generated::Csv::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace csv
