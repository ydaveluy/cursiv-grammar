#include "erlang/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "erlang/CoreServices.hpp"

namespace erlang {

void install_lsp_module(ErlangServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ErlangServices,
                                ErlangSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace erlang
