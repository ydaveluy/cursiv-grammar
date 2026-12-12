// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "mdx/CoreServices.hpp"

namespace mdx {

struct MdxSharedServices : MdxSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MdxServices final
    : cursiv::LspServicesFor<MdxCoreServices, MdxSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace mdx
