#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "protobuf/CoreServices.hpp"

namespace protobuf {

// A name is read from the innermost message outwards, then by the parts of the
// package, among the types of the file and of its imports. In a service, the
// name of an rpc alone is no type.
class ProtobufScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit ProtobufScopeProvider(const ProtobufCoreServices& services)
      : DefaultScopeProvider(services), _imports(*services.imports) {}

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  // Whether the reference is in a service that has an rpc `name`.
  [[nodiscard]] bool isRpc(const cursiv::ReferenceInfo& reference,
                           std::string_view name) const;

  const ProtobufImports& _imports;
};

}  // namespace protobuf
