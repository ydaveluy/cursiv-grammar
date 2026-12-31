#include "protobuf/validation/ProtobufValidator.hpp"

#include <algorithm>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "protobuf/CoreServices.hpp"
#include "protobuf/Numbers.hpp"
#include "protobuf/references/Names.hpp"

namespace protobuf {
namespace {
std::string_view syntaxOf(const cursiv::AstNode& node) {
  const cursiv::AstNode* current = &node;
  while (current) {
    if (const auto* document = cursiv::ast_cast<ast::Document>(current))
      return document->syntax;
    current = current->parent;
  }
  return {};
}
bool messageSet(const ast::MessageDef& node) {
  for (const auto* option : node.options)
    if (option->name && !option->name->isExtension &&
        option->name->name == "message_set_wire_format")
      if (const auto* value = std::get_if<bool>(&option->value)) return *value;
  return false;
}
std::int64_t rangeMax(const ast::ReservedRange& node) {
  const auto* owner =
      node.parent ? cursiv::ast_cast<ast::MessageDef>(node.parent->parent)
                  : nullptr;
  // protoc's MessageSet `to max` sentinel is the exclusive INT32_MAX end.
  return owner && messageSet(*owner) ? INT32_MAX - 1 : 536870911;
}
std::string groupFieldName(const ast::Group& node) {
  std::string name(node.name);
  for (auto& c : name)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return name;
}
void field(const cursiv::AstNode& node, std::string_view text,
           cursiv::ValidationAcceptor& accept) {
  const auto value = integer_value(text);
  if (!value || *value < 1 || *value > 536870911 ||
      (*value >= 19000 && *value <= 19999))
    accept
        .error(
            node,
            "A field number must be in 1..536870911, excluding 19000..19999.",
            "protobuf.field-number")
        .range(accept.propertySpan(node, "number", 0)
                   .value_or(accept.spanOf(node)));
}
}  // namespace
void ProtobufValidator::checkField(const ast::Field& node,
                                   cursiv::ValidationAcceptor& accept) const {
  field(node, node.number, accept);
  if (syntaxOf(node) == "proto3" && node.label == ast::FieldLabel::required_)
    accept
        .error(node, "Required fields are not allowed in proto3.",
               "protobuf.field-label")
        .property<&ast::Field::label>();
  if (syntaxOf(node) == "proto2" && !node.label)
    accept.error(node, "A proto2 field needs optional, required or repeated.",
                 "protobuf.field-label");
  if (cursiv::ast_cast<ast::ExtendDef>(node.parent) &&
      node.label == ast::FieldLabel::required_)
    accept
        .error(node, "An extension cannot be required.",
               "protobuf.extension-label")
        .property<&ast::Field::label>();
}
void ProtobufValidator::checkGroup(const ast::Group& node,
                                   cursiv::ValidationAcceptor& accept) const {
  field(node, node.number, accept);
  if (node.name.empty() || node.name.front() < 'A' || node.name.front() > 'Z')
    accept
        .error(node, "A group name must start with an ASCII capital letter.",
               "protobuf.group-name")
        .property<&ast::MessageDef::name>();
  if (syntaxOf(node) == "proto3")
    accept.error(node, "Groups are not allowed in proto3.",
                 "protobuf.proto3-group");
  if (!cursiv::ast_cast<ast::Oneof>(node.parent) && !node.label)
    accept.error(node, "A group needs optional, required or repeated.",
                 "protobuf.field-label");
  if (cursiv::ast_cast<ast::ExtendDef>(node.parent) &&
      node.label == ast::FieldLabel::required_)
    accept
        .error(node, "An extension cannot be required.",
               "protobuf.extension-label")
        .property<&ast::Group::label>();
}
void ProtobufValidator::checkExtensions(
    const ast::Extensions& node, cursiv::ValidationAcceptor& accept) const {
  if (syntaxOf(node) == "proto3")
    accept.error(node, "Extension ranges are not allowed in proto3.",
                 "protobuf.proto3-extensions");
}
void ProtobufValidator::checkOneof(const ast::OneofField& node,
                                   cursiv::ValidationAcceptor& accept) const {
  field(node, node.number, accept);
}
void ProtobufValidator::checkMap(const ast::MapField& node,
                                 cursiv::ValidationAcceptor& accept) const {
  field(node, node.number, accept);
}
void ProtobufValidator::checkEnum(const ast::EnumField& node,
                                  cursiv::ValidationAcceptor& accept) const {
  const auto value = integer_value(node.value);
  if (!value || *value < INT32_MIN || *value > INT32_MAX)
    accept
        .error(node, "An enum value must fit in a signed 32-bit integer.",
               "protobuf.enum-number")
        .property<&ast::EnumField::value>();
}
void ProtobufValidator::checkRange(const ast::ReservedRange& node,
                                   cursiv::ValidationAcceptor& accept) const {
  const bool enumeration =
      node.parent && cursiv::ast_cast<ast::EnumDef>(node.parent->parent);
  const auto from = integer_value(node.from),
             to = node.to ? integer_value(*node.to) : from;
  const std::int64_t lo = enumeration ? INT32_MIN : 1,
                     hi = enumeration ? INT32_MAX : rangeMax(node);
  const auto valid = [&](auto v) { return v && *v >= lo && *v <= hi; };
  if (!valid(from))
    accept
        .error(node,
               "Range bound is outside the range allowed in this declaration.",
               "protobuf.reserved-range")
        .property<&ast::ReservedRange::from>();
  if (node.to && !valid(to))
    accept
        .error(node,
               "Range bound is outside the range allowed in this declaration.",
               "protobuf.reserved-range")
        .property<&ast::ReservedRange::to>();
  else if (from && to && *from > *to)
    accept
        .error(node, "A range ends before its first value.",
               "protobuf.reserved-range")
        .property<&ast::ReservedRange::to>();
}
void ProtobufValidator::checkNumber(const ast::NumberLiteral& node,
                                    cursiv::ValidationAcceptor& accept) const {
  if (!number_value(node.text, node.floating))
    accept
        .error(
            node,
            "Integer literal exceeds the unsigned 64-bit range in this base.",
            "protobuf.number-range")
        .property<&ast::NumberLiteral::text>();
}
void ProtobufValidator::checkDefault(const ast::FieldOption& node,
                                     cursiv::ValidationAcceptor& accept) const {
  if (!node.name || node.name->isExtension || node.name->name != "default")
    return;
  if (syntaxOf(node) == "proto3") {
    accept
        .error(node, "Explicit default values are not allowed in proto3.",
               "protobuf.proto3-default")
        .property<&ast::FieldOption::value>();
    return;
  }
  if (cursiv::ast_cast<ast::Group>(node.parent)) {
    accept.error(node, "A group cannot have an explicit default.",
                 "protobuf.default-type");
    return;
  }
  const auto* field = cursiv::ast_cast<ast::Field>(node.parent);
  const auto* oneof = cursiv::ast_cast<ast::OneofField>(node.parent);
  if (cursiv::ast_cast<ast::MapField>(node.parent) ||
      (field && field->label == ast::FieldLabel::repeated_)) {
    accept.error(node, "Repeated or map fields cannot have defaults.",
                 "protobuf.default-type");
    return;
  }
  const auto* literal = std::get_if<ast::NumberLiteral*>(&node.value);
  if (!literal || !*literal || (!field && !oneof)) return;
  const auto type = field ? field->scalarType : oneof->scalarType;
  const bool signed32 =
                 type == "int32" || type == "sint32" || type == "sfixed32",
             signed64 =
                 type == "int64" || type == "sint64" || type == "sfixed64",
             unsigned32 = type == "uint32" || type == "fixed32",
             unsigned64 = type == "uint64" || type == "fixed64";
  if (!signed32 && !signed64 && !unsigned32 && !unsigned64) return;
  const auto value = number_value((*literal)->text, (*literal)->floating);
  bool valid = false;
  if (value)
    std::visit(
        [&](auto n) {
          using T = decltype(n);
          if constexpr (!std::is_same_v<T, double>) {
            if (signed32) {
              if constexpr (std::is_signed_v<T>)
                valid = n >= INT32_MIN && n <= INT32_MAX;
              else
                valid = n <= INT32_MAX;
            } else if (signed64) {
              if constexpr (std::is_signed_v<T>)
                valid = true;
              else
                valid = n <= INT64_MAX;
            } else if constexpr (std::is_signed_v<T>)
              valid = n >= 0 && (!unsigned32 || n <= UINT32_MAX);
            else
              valid = !unsigned32 || n <= UINT32_MAX;
          }
        },
        *value);
  if ((unsigned32 || unsigned64) && (*literal)->text.starts_with('-'))
    valid = false;
  if (!valid)
    accept
        .error(node, "Numeric default is outside the range of its field type.",
               "protobuf.default-number")
        .property<&ast::FieldOption::value>();
}
namespace {
// Keep short scopes on the stack and hash larger declarations once.
template <class Key>
class Seen {
 public:
  bool insert(Key value) {
    if (_size < std::size(_keys)) {
      for (std::size_t i = 0; i < _size; ++i)
        if (_keys[i] == value) return false;
      _keys[_size++] = value;
      return true;
    }
    if (!_all) _all.emplace(std::begin(_keys), std::end(_keys));
    return _all->insert(value).second;
  }

 private:
  Key _keys[8];
  std::size_t _size = 0;
  std::optional<std::unordered_set<Key>> _all;
};

// Enum values share the scope of the enum's containing declaration.
void declareTypes(const auto& scope, Seen<std::string_view>& names,
                  cursiv::ValidationAcceptor& accept) {
  const auto declare = [&](const auto* node) {
    if (!names.insert(node->name))
      accept.error(*node, "Duplicate declaration in this scope.",
                   "protobuf.duplicate-declaration");
  };
  for (const auto* message : scope.messages) declare(message);
  for (const auto* e : scope.enums) {
    declare(e);
    for (const auto* value : e->fields)
      if (!names.insert(value->name))
        accept.error(*value, "Duplicate enum name.", "protobuf.duplicate-enum");
  }
  if constexpr (requires { scope.services; }) {
    for (const auto* service : scope.services) {
      declare(service);
      Seen<std::string_view> methods;
      for (const auto* rpc : service->rpcs)
        if (!methods.insert(rpc->name))
          accept.error(*rpc, "Duplicate RPC name.", "protobuf.duplicate-rpc");
    }
  } else {
    for (const auto* group : scope.groups) declare(group);
    for (const auto* oneof : scope.oneofs)
      for (const auto* group : oneof->groups) declare(group);
  }
}

std::unordered_set<std::string_view> reservedNames(
    const auto& declarations, cursiv::ValidationAcceptor& accept) {
  std::unordered_set<std::string_view> names;
  for (const auto* declaration : declarations)
    for (const auto& value : declaration->fieldNames)
      if (!names.insert(value).second)
        accept.error(*declaration, "This name was already reserved.",
                     "protobuf.duplicate-reservation");
  return names;
}

class NumberRanges {
 public:
  NumberRanges(const auto& declarations, std::int64_t max) {
    for (const auto* declaration : declarations)
      for (const auto* range : declaration->ranges) {
        const auto from = integer_value(range->from);
        const auto to = range->toMax ? std::optional<std::int64_t>(max)
                        : range->to  ? integer_value(*range->to)
                                     : from;
        if (from && to && *from <= *to)
          _ranges.push_back({*from, *to, *to, range});
      }
    if (_ranges.size() < 2) return;
    std::ranges::sort(_ranges, {}, &Interval::from);
    // Keep the furthest end seen so nested ranges cannot hide an overlap.
    for (std::size_t i = 1; i < _ranges.size(); ++i)
      _ranges[i].through = std::max(_ranges[i].to, _ranges[i - 1].through);
  }

  bool contains(std::int64_t n) const { return overlaps(n, n); }

  void check(cursiv::ValidationAcceptor& accept,
             const NumberRanges* reserved = nullptr) const {
    for (std::size_t i = 0; i < _ranges.size(); ++i) {
      const auto& range = _ranges[i];
      if (i && range.from <= _ranges[i - 1].through) {
        if (reserved)
          accept.error(*range.source, "Extension ranges overlap.",
                       "protobuf.extension-overlap");
        else
          accept.error(*range.source, "Reserved ranges overlap.",
                       "protobuf.reserved-overlap");
      }
      if (reserved && reserved->overlaps(range.from, range.to))
        accept.error(*range.source, "An extension range overlaps a reserved range.",
                     "protobuf.extension-overlap");
    }
  }

 private:
  struct Interval {
    std::int64_t from, to, through;
    const ast::ReservedRange* source;
  };
  std::vector<Interval> _ranges;
  bool overlaps(std::int64_t from, std::int64_t to) const {
    if (_ranges.empty()) return false;
    const auto end = std::ranges::upper_bound(_ranges, to, {}, &Interval::from);
    return end != _ranges.begin() && (end - 1)->through >= from;
  }
};

}  // namespace

void ProtobufValidator::checkExtensionRanges(
    const ast::Document& node, cursiv::ValidationAcceptor& accept,
    const cursiv::CancellationToken& token) const {
  const auto& document = accept.document();
  std::vector<const ast::ExtendDef*> extensions;
  for (const auto* child : document.parseResult.nodes())
    if (const auto* extension = cursiv::ast_cast<ast::ExtendDef>(child))
      extensions.push_back(extension);
  if (extensions.empty()) return;

  std::unordered_map<std::string, const cursiv::AstNode*> symbols;
  const auto qualify = [](std::string_view scope, std::string_view name) {
    if (scope.empty()) return std::string(name);
    std::string path(scope);
    path += '.';
    path += name;
    return path;
  };
  const auto index = [&](const ast::Document& root,
                         const cursiv::Document& source) {
    const auto package = packageOf(root);
    for (auto prefix = package; !prefix.empty();) {
      symbols.try_emplace(std::string(prefix), nullptr);
      const auto dot = prefix.rfind('.');
      prefix = dot == std::string_view::npos ? std::string_view{}
                                             : prefix.substr(0, dot);
    }
    for (const auto* child : source.parseResult.nodes()) {
      if (const auto* message = cursiv::ast_cast<ast::MessageDef>(child))
        symbols.emplace(qualify(scopeOf(child->parent, package), message->name),
                        message);
      else if (const auto* enumeration = cursiv::ast_cast<ast::EnumDef>(child))
        symbols.emplace(
            qualify(scopeOf(child->parent, package), enumeration->name),
            enumeration);
      else if (const auto* service = cursiv::ast_cast<ast::ServiceDef>(child))
        symbols.emplace(qualify(package, service->name), service);
    }
  };
  index(node, document);

  // The declarations in symbols borrow their imported trees.
  const auto imported = _services.imports->load(document, node, token);
  for (const auto& source : imported)
    index(*source->parseResult.valueAs<ast::Document>(), *source);

  const auto resolve =
      [&](const ast::ExtendDef& extension) -> const ast::MessageDef* {
    const std::string_view target = extension.target.refText;
    const bool qualified = target.find('.') != std::string_view::npos;
    const ast::MessageDef* message = nullptr;
    resolveName(
        scopeOf(extension.parent, packageOf(node)), target,
        [&](const std::string& name) {
          const auto found = symbols.find(name);
          if (found != symbols.end())
            message = cursiv::ast_cast<ast::MessageDef>(found->second);
          return message != nullptr;
        },
        [&](const std::string& name) {
          const auto found = symbols.find(name);
          return found != symbols.end() &&
                 (qualified ||
                  cursiv::ast_cast<ast::EnumDef>(found->second) != nullptr);
        });
    return message;
  };
  for (const auto* extension : extensions) {
    cursiv::throwIfCancelled(token);
    const auto* message = resolve(*extension);
    if (!message) continue;
    const auto max = messageSet(*message) ? INT32_MAX - 1 : 536870911;
    const NumberRanges ranges(message->extensions, max);
    const auto check = [&](const auto& fieldNode) {
      const auto number = integer_value(fieldNode.number);
      if (number && !ranges.contains(*number))
        accept
            .error(fieldNode,
                   "The extendee has no extension range for this field number.",
                   "protobuf.extension-range")
            .range(accept.propertySpan(fieldNode, "number", 0)
                       .value_or(accept.spanOf(fieldNode)));
    };
    for (const auto* fieldNode : extension->fields) check(*fieldNode);
    for (const auto* group : extension->groups) check(*group);
  }
}
void ProtobufValidator::checkDocument(
    const ast::Document& node, cursiv::ValidationAcceptor& accept,
    const cursiv::CancellationToken& token) const {
  if (node.syntax != "proto3" && node.syntax != "proto2")
    accept
        .error(node, "Unrecognized Protobuf syntax identifier.",
               "protobuf.syntax")
        .property<&ast::Document::syntax>();
  for (std::size_t i = 1; i < node.packages.size(); ++i)
    accept.error(*node.packages[i],
                 "A file can have only one package declaration.",
                 "protobuf.package");
  Seen<std::string_view> names;
  declareTypes(node, names, accept);
  checkExtensionRanges(node, accept, token);
}
void ProtobufValidator::checkMessage(const ast::MessageDef& node,
                                     cursiv::ValidationAcceptor& accept) const {
  Seen<std::string_view> names;
  Seen<std::int64_t> numbers;
  declareTypes(node, names, accept);
  const auto reserved = reservedNames(node.reserved, accept);
  const auto max = messageSet(node) ? INT32_MAX - 1 : 536870911;
  const NumberRanges reservations(node.reserved, max);
  const NumberRanges extensions(node.extensions, max);
  reservations.check(accept);
  extensions.check(accept, &reservations);
  const auto add = [&](const cursiv::AstNode& field, std::string_view name,
                       std::string_view text) {
    if (!names.insert(name))
      accept.error(field, "Duplicate field name.", "protobuf.duplicate-field");
    if (reserved.contains(name))
      accept.error(field, "Field name is reserved.", "protobuf.reserved-field");
    if (const auto number = integer_value(text)) {
      if (!numbers.insert(*number))
        accept.error(field, "Duplicate field number.",
                     "protobuf.duplicate-field");
      if (reservations.contains(*number))
        accept.error(field, "Field number is reserved.",
                     "protobuf.reserved-field");
      if (extensions.contains(*number))
        accept.error(field, "A regular field cannot use an extension range.",
                     "protobuf.extension-field");
    }
  };
  std::list<std::string> groupNames;
  const auto addGroup = [&](const ast::Group* group) {
    add(*group, groupNames.emplace_back(groupFieldName(*group)), group->number);
  };
  for (const auto* field : node.fields) add(*field, field->name, field->number);
  for (const auto* field : node.mapFields)
    add(*field, field->name, field->number);
  for (const auto* group : node.groups) addGroup(group);
  for (const auto* oneof : node.oneofs) {
    if (!names.insert(oneof->name))
      accept
          .error(*oneof, "Duplicate oneof or field name.",
                 "protobuf.duplicate-field")
          .property<&ast::Oneof::name>();
    for (const auto* field : oneof->fields)
      add(*field, field->name, field->number);
    for (const auto* group : oneof->groups) addGroup(group);
  }
}
void ProtobufValidator::checkEnumDef(const ast::EnumDef& node,
                                     cursiv::ValidationAcceptor& accept) const {
  if (node.fields.empty()) {
    accept.error(node, "An enum must contain a value.", "protobuf.empty-enum");
    return;
  }
  if (syntaxOf(node) == "proto3" && integer_value(node.fields[0]->value) != 0)
    accept.error(*node.fields[0], "The first proto3 enum value must be zero.",
                 "protobuf.enum-first");
  bool alias = false;
  for (const auto* option : node.options)
    if (option->name && !option->name->isExtension
        && option->name->name == "allow_alias")
      if (const auto* value = std::get_if<bool>(&option->value)) alias = *value;
  const auto reserved = reservedNames(node.reserved, accept);
  const NumberRanges reservations(node.reserved, INT32_MAX);
  reservations.check(accept);
  Seen<std::int64_t> numbers;
  for (const auto* field : node.fields) {
    if (reserved.contains(field->name))
      accept.error(*field, "Enum name is reserved.", "protobuf.reserved-enum");
    if (const auto number = integer_value(field->value)) {
      if (!alias && !numbers.insert(*number))
        accept.error(*field, "Duplicate enum number needs allow_alias=true.",
                     "protobuf.duplicate-enum");
      if (reservations.contains(*number))
        accept.error(*field, "Enum number is reserved.",
                     "protobuf.reserved-enum");
    }
  }
}
void ProtobufValidator::checkOneofDef(
    const ast::Oneof& node, cursiv::ValidationAcceptor& accept) const {
  if (node.fields.empty() && node.groups.empty())
    accept.error(node, "A oneof must contain a field.", "protobuf.empty-oneof");
}
void register_validation_checks(ProtobufCoreServices& services) {
  services.validator = std::make_unique<const ProtobufValidator>(services);
  using V = ProtobufValidator;
  services.validationRegistry->registerChecks<
      &V::checkDocument, &V::checkMessage, &V::checkEnumDef, &V::checkOneofDef,
      &V::checkGroup, &V::checkExtensions, &V::checkField, &V::checkOneof,
      &V::checkMap, &V::checkEnum, &V::checkRange, &V::checkDefault,
      &V::checkNumber>(*services.validator);
}
}  // namespace protobuf
