#include "golang/validation/GolangValidator.hpp"

#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "golang/CoreServices.hpp"

namespace golang {

void GolangValidator::checkSignature(const ast::Signature& signature,
                                     cursiv::ValidationAcceptor& accept) const {
  const auto check = [&](const auto& list, bool input) {
    if (list.empty()) return;
    const bool unnamed = list.front()->names.empty();
    for (const auto* param : list) {
      if (param->names.empty() != unnamed)
        accept.error(*param, "Named and unnamed parameters cannot be mixed.",
                     "golang.parameter-name");
      if (param->variadic
          && (!input || param != list.back() || param->names.size() > 1))
        accept.error(*param, "Only the last input parameter can be variadic.",
                     "golang.variadic");
    }
  };
  check(signature.params, true);
  check(signature.results, false);
}

void register_validation_checks(GolangCoreServices& services) {
  using V = GolangValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkSignature>(
      *services.validator);
}

}  // namespace golang
