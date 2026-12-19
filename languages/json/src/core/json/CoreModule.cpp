// Installs the services of the json language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "json/CoreServices.hpp"
#include "json/generated/Json/Module.hpp"
#include "json/validation/JsonValidator.hpp"

namespace json {

void install_core_module(JsonCoreServices& services) {
  json::generated::Json::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace json
