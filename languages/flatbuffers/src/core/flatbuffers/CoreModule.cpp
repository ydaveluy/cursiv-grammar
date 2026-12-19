// Installs the services of the flatbuffers language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "flatbuffers/CoreServices.hpp"
#include "flatbuffers/generated/Flatbuffers/Module.hpp"
#include "flatbuffers/validation/FlatbuffersValidator.hpp"

namespace flatbuffers {

void install_core_module(FlatbuffersCoreServices& services) {
  flatbuffers::generated::Flatbuffers::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace flatbuffers
