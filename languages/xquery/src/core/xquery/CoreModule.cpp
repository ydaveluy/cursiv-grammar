// Installs the services of the xquery language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "xquery/CoreServices.hpp"
#include "xquery/validation/XQueryValidator.hpp"
#include "xquery/generated/XQuery/Module.hpp"

namespace xquery {

void install_core_module(XQueryCoreServices& services) {
  xquery::generated::XQuery::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace xquery
