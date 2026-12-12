#include "xsdregex/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "xsdregex/CoreServices.hpp"

namespace xsdregex {

void install_lsp_module(XsdRegexServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<XsdRegexServices,
                                XsdRegexSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace xsdregex
