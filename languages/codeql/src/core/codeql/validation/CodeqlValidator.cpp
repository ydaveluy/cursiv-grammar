#include "codeql/validation/CodeqlValidator.hpp"

#include <memory>

#include "codeql/CoreServices.hpp"

namespace codeql {

void register_validation_checks(CodeqlCoreServices& services) {
  services.validator = std::make_unique<const CodeqlValidator>(services);
}

}  // namespace codeql
