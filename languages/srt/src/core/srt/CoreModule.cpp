// Installs the services of the srt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "srt/CoreServices.hpp"
#include "srt/validation/SrtValidator.hpp"
#include "srt/generated/Srt/Module.hpp"

namespace srt {

void install_core_module(SrtCoreServices& services) {
  srt::generated::Srt::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace srt
