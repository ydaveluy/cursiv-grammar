// Installs the services of the mdx language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "mdx/CoreServices.hpp"
#include "mdx/validation/MdxValidator.hpp"
#include "mdx/generated/Mdx/Module.hpp"

namespace mdx {

void install_core_module(MdxCoreServices& services) {
  mdx::generated::Mdx::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace mdx
