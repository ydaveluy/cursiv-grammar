#include "moo/validation/MooValidator.hpp"

#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "moo/CoreServices.hpp"

namespace moo {

void MooValidator::checkRestTargets(const ast::Scatter& scatter,
                                    cursiv::ValidationAcceptor& accept) const {
  bool seen = false;
  for (const ast::ScatterItem* item : scatter.items) {
    if (!item->rest) continue;
    if (seen)
      accept.error(*item, "Only one '@' target may stand in an assignment.");
    seen = true;
  }
}

void register_validation_checks(MooCoreServices& services) {
  using V = MooValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkRestTargets>(
      *services.validator);
}

}  // namespace moo
