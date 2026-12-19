// Installs the services of the csharp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "csharp/CoreServices.hpp"
#include "csharp/generated/CSharp/Module.hpp"
#include "csharp/validation/CSharpValidator.hpp"

namespace csharp {

void install_core_module(CSharpCoreServices& services) {
  csharp::generated::CSharp::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace csharp
