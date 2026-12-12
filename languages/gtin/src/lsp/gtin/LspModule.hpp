#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "gtin/LspServices.hpp"

namespace gtin {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(GtinServices& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace gtin
