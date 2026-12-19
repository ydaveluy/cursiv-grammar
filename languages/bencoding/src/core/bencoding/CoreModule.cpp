// Installs the services of the bencoding language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bencoding/CoreServices.hpp"
#include "bencoding/generated/Bencoding/Module.hpp"
#include "bencoding/validation/BencodingValidator.hpp"

namespace bencoding {

void install_core_module(BencodingCoreServices& services) {
  bencoding::generated::Bencoding::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bencoding
