#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "fdo91/ast.hpp"

namespace fdo91 {

class Fdo91Validator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkPiped(const ast::Piped& node,
                  cursiv::ValidationAcceptor& accept) const;
  void checkNumber(const ast::Number& node,
                   cursiv::ValidationAcceptor& accept) const;
};

struct Fdo91CoreServices;
void register_validation_checks(Fdo91CoreServices& services);

}  // namespace fdo91
