// The checks of this language: none yet, everything here parses.
#pragma once

#include "alef/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace alef {

class AlefValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
};

struct AlefCoreServices;
void register_validation_checks(AlefCoreServices& services);

}  // namespace alef
