// The checks of this language.
#pragma once

#include "action/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace action {

class ActionValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  // A function returns a value, a procedure does not.
  void checkReturn(const ast::ReturnStmt& statement,
                   cursiv::ValidationAcceptor& accept) const;
};

struct ActionCoreServices;
void register_validation_checks(ActionCoreServices& services);

}  // namespace action
