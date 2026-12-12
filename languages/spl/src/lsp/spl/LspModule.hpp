#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "spl/LspServices.hpp"

namespace spl {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(SplServices& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace spl
