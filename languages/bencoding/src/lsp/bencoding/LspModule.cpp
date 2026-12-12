#include "bencoding/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bencoding/CoreServices.hpp"

namespace bencoding {

void install_lsp_module(BencodingServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BencodingServices,
                                BencodingSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bencoding
