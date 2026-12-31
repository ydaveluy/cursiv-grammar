// The checks of this language: what the grammar reads but C refuses.
#pragma once

#include "c/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace c {

class CValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  void checkInference(const ast::Specifiers& node,
                      cursiv::ValidationAcceptor& accept) const;
  void checkEnumBase(const ast::EnumType& type,
                     cursiv::ValidationAcceptor& accept) const;
  void checkDocument(const cursiv::Document&, cursiv::ValidationAcceptor&,
                     const cursiv::CancellationToken&) const;
};

struct CCoreServices;
void register_validation_checks(CCoreServices& services);

}  // namespace c
