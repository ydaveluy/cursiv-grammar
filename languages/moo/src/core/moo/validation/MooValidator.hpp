// Checks the targets of a scattering assignment. Native
// name/type/loop-scope/error-code and database-dependent command rules need
// further validation.
#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "moo/ast.hpp"

namespace moo {

class MooValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  // One target at most takes the rest of the list.
  void checkRestTargets(const ast::Scatter& scatter,
                        cursiv::ValidationAcceptor& accept) const;
};

struct MooCoreServices;
void register_validation_checks(MooCoreServices& services);

}  // namespace moo
