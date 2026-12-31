// Installs the services of the thrift language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "thrift/CoreServices.hpp"
#include "thrift/generated/Thrift/Module.hpp"
#include "thrift/references/ThriftScopeComputation.hpp"
#include "thrift/references/ThriftScopeProvider.hpp"
#include "thrift/validation/ThriftDocumentValidator.hpp"
#include "thrift/validation/ThriftValidator.hpp"

namespace thrift {

void install_core_module(ThriftCoreServices& services) {
  thrift::generated::Thrift::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<ThriftScopeComputation>(services);
  services.scopeProvider = std::make_unique<ThriftScopeProvider>(services);
  services.documentValidator =
      std::make_unique<ThriftDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace thrift
