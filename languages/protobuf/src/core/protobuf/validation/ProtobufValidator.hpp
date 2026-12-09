#pragma once

#include <mutex>
#include <unordered_map>
#include <unordered_set>

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/DocumentId.hpp"
#include "protobuf/ast.hpp"

namespace protobuf {

class ProtobufValidator final : public cursiv::DefaultCoreService,
                                private cursiv::DocumentUpdateListener {
public:
  explicit ProtobufValidator(const cursiv::CoreServices&);
  ~ProtobufValidator() noexcept override;
  void checkDocument(const ast::Document&, cursiv::ValidationAcceptor&,
                     const cursiv::CancellationToken&) const;
  void checkMessage(const ast::MessageDef&, cursiv::ValidationAcceptor&) const;
  void checkEnumDef(const ast::EnumDef&, cursiv::ValidationAcceptor&) const;
  void checkOneofDef(const ast::Oneof&, cursiv::ValidationAcceptor&) const;
  void checkGroup(const ast::Group&, cursiv::ValidationAcceptor&) const;
  void checkExtensions(const ast::Extensions&, cursiv::ValidationAcceptor&) const;
  void checkField(const ast::Field &, cursiv::ValidationAcceptor &) const;
  void checkOneof(const ast::OneofField &, cursiv::ValidationAcceptor &) const;
  void checkMap(const ast::MapField &, cursiv::ValidationAcceptor &) const;
  void checkEnum(const ast::EnumField &, cursiv::ValidationAcceptor &) const;
  void checkRange(const ast::ReservedRange &,
                  cursiv::ValidationAcceptor &) const;
  void checkDefault(const ast::FieldOption &,
                    cursiv::ValidationAcceptor &) const;
  void checkNumber(const ast::NumberLiteral &,
                   cursiv::ValidationAcceptor &) const;

private:
  void onUpdate(std::span<const std::string_view> changed,
                std::span<const std::string_view> deleted) override;
  void onReset(const cursiv::Document&, cursiv::DocumentState) override;
  void checkExtensionRanges(const ast::Document&, cursiv::ValidationAcceptor&,
                            const cursiv::CancellationToken&) const;

  mutable std::mutex _importsMutex;
  mutable std::unordered_map<cursiv::DocumentId, std::unordered_set<std::string>> _imports;
};

struct ProtobufCoreServices;
void register_validation_checks(ProtobufCoreServices &services);

} // namespace protobuf
