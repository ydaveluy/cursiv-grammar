// Installs the services of the capnproto language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "capnproto/CoreServices.hpp"
#include "capnproto/generated/Capnproto/Module.hpp"
#include "capnproto/validation/CapnprotoValidator.hpp"

namespace capnproto {

void install_core_module(CapnprotoCoreServices& services) {
  capnproto::generated::Capnproto::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace capnproto
