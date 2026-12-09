// Checks that use the parsed tree or source positions.
#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "zig/ast.hpp"

namespace zig {

class ZigValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  void checkUniqueContainerFields(const ast::ContainerMembers& members,
                                  cursiv::ValidationAcceptor& accept) const;
  void checkFieldOrder(const ast::ContainerMembers& members,
                       cursiv::ValidationAcceptor& accept) const;
  void checkModifier(const ast::TypeModifier& modifier,
                     cursiv::ValidationAcceptor& accept) const;
  void checkNumber(const ast::NumberLiteral& number,
                   cursiv::ValidationAcceptor& accept) const;
  void checkDocComments(const ast::ContainerMembers& members,
                        cursiv::ValidationAcceptor& accept) const;
};

struct ZigCoreServices;
void register_validation_checks(ZigCoreServices& services);

}  // namespace zig
