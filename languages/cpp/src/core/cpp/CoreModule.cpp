// Installs the services of the cpp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cpp/CoreServices.hpp"
#include "cpp/generated/Cpp/Module.hpp"
#include "cpp/validation/CppValidator.hpp"

namespace cpp {

void install_core_module(CppCoreServices& services) {
  cpp::generated::Cpp::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cpp
