// The checks of this language: consistency no single node can see on its own.
#pragma once

#include "csv/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace csv {

class CsvValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  void checkRowFieldCount(const ast::Row& row,
                          cursiv::ValidationAcceptor& accept) const;
};

struct CsvCoreServices;
void register_validation_checks(CsvCoreServices& services);

}  // namespace csv
