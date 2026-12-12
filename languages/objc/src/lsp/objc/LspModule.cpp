#include "objc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "objc/CoreServices.hpp"

namespace objc {

void install_lsp_module(ObjcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ObjcServices,
                                ObjcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace objc
