#include "thrift/validation/ThriftValidator.hpp"

#include <bit>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "thrift/CoreServices.hpp"

namespace thrift {
namespace {

void checkFields(std::span<ast::Field* const> fields,
                 cursiv::ValidationAcceptor& accept) {
  if (fields.empty()) return;
  if (fields.size() == 1) {
    if (fields.front()) checkFields(fields.front()->xsdAttrs, accept);
    return;
  }
  // At most half the slots are occupied, so linear probing always terminates.
  std::vector<const ast::Field*> names(std::bit_ceil(2 * fields.size()));
  const auto mask = names.size() - 1;
  std::int64_t previous = 0;
  bool increasing = true;
  for (const auto* field : fields) {
    if (!field) continue;
    if (!field->xsdAttrs.empty()) checkFields(field->xsdAttrs, accept);
    auto slot = std::hash<std::string_view>{}(field->name) & mask;
    while (names[slot] && names[slot]->name != field->name)
      slot = (slot + 1) & mask;
    if (names[slot])
      accept.error(*field, "Duplicate field name.", "thrift.field-name")
          .property<&ast::Field::name>();
    else
      names[slot] = field;
    if (field->id && *field->id > 0) {
      increasing &= *field->id > previous;
      previous = *field->id;
    }
  }
  if (increasing) return;
  // The default compiler assigns fresh keys to nonpositive field IDs.
  std::unordered_set<std::int64_t> ids(fields.size());
  for (const auto* field : fields) {
    if (field && field->id && *field->id > 0 && !ids.insert(*field->id).second)
      accept.error(*field, "Duplicate field identifier.", "thrift.field-id")
          .property<&ast::Field::id>();
  }
}

}  // namespace

void ThriftValidator::checkStruct(const ast::StructDef& type,
                                  cursiv::ValidationAcceptor& accept) const {
  checkFields(type.fields, accept);
}

void ThriftValidator::checkFunction(const ast::Function& fn,
                                    cursiv::ValidationAcceptor& accept) const {
  checkFields(fn.params, accept);
  checkFields(fn.throws, accept);
  if (!fn.oneway) return;
  if (!fn.throws.empty())
    accept
        .error(fn, "A oneway method cannot throw exceptions.",
               "thrift.oneway-throws")
        .property<&ast::Function::throws>(0);
  if (fn.returnType && !cursiv::ast_cast<ast::VoidType>(fn.returnType))
    accept
        .warning(fn, "A oneway method should return void.",
                 "thrift.oneway-return")
        .property<&ast::Function::returnType>();
}

void register_validation_checks(ThriftCoreServices& services) {
  services.validator = std::make_unique<const ThriftValidator>(services);
  services.validationRegistry->registerBeforeDocument(
      [validator = services.validator.get()](
          const cursiv::Document& document, cursiv::ValidationAcceptor& accept,
          const cursiv::CancellationToken& token) {
        const auto* root = document.parseResult.valueAs<ast::Document>();
        if (!root) return;
        for (const auto* definition : root->definitions) {
          cursiv::throwIfCancelled(token);
          if (const auto* type = cursiv::ast_cast<ast::StructDef>(definition))
            validator->checkStruct(*type, accept);
          else if (const auto* service =
                       cursiv::ast_cast<ast::ServiceDef>(definition)) {
            for (const auto* fn : service->functions) {
              cursiv::throwIfCancelled(token);
              if (fn) validator->checkFunction(*fn, accept);
            }
          }
        }
      });
}

}  // namespace thrift
