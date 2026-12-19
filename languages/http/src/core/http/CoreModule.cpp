// Installs the services of the http language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "http/CoreServices.hpp"
#include "http/generated/Http/Module.hpp"
#include "http/validation/HttpValidator.hpp"

namespace http {

void install_core_module(HttpCoreServices& services) {
  http::generated::Http::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace http
