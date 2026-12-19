// The checks of this language: none -- a call's name and arguments carry no
// symbol table or convention a grammar-level check could judge.
#pragma once

#include "callable/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace callable {

class CallableValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
};

struct CallableCoreServices;
void register_validation_checks(CallableCoreServices& services);

}  // namespace callable
