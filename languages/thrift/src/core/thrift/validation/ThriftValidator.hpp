#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "thrift/ast.hpp"

namespace thrift {

class ThriftValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkStruct(const ast::StructDef&, cursiv::ValidationAcceptor&) const;
  void checkFunction(const ast::Function&, cursiv::ValidationAcceptor&) const;
};

struct ThriftCoreServices;
void register_validation_checks(ThriftCoreServices& services);

}  // namespace thrift
