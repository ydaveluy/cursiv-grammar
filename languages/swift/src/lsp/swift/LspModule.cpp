#include "swift/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "swift/CoreServices.hpp"

namespace swift {

void install_lsp_module(SwiftServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SwiftServices,
                                SwiftSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace swift
