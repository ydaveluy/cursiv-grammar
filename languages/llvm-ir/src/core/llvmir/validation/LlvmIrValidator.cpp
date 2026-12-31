#include "llvmir/validation/LlvmIrValidator.hpp"

#include <algorithm>
#include <charconv>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>

#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "llvmir/CoreServices.hpp"

namespace llvmir {
namespace {
std::optional<std::uint64_t> unsigned_value(std::string_view text) {
  std::uint64_t n = 0;
  int base = 10;
  if (text.starts_with("u0x")) {
    text.remove_prefix(3);
    base = 16;
  }
  const auto [end, error] =
      std::from_chars(text.data(), text.data() + text.size(), n, base);
  if (error != std::errc{} || end != text.data() + text.size()) return {};
  return n;
}
bool alignment(std::string_view text, std::uint64_t max = 1ULL << 32) {
  const auto n = unsigned_value(text);
  return n && *n && *n <= max && (*n & (*n - 1)) == 0;
}
bool one_of(std::string_view word,
            std::initializer_list<std::string_view> set) {
  return std::find(set.begin(), set.end(), word) != set.end();
}
std::string decoded_name(std::string_view text) {
  const auto escape = text.find('\\');
  if (escape == text.npos) return std::string(text);
  std::string result(text.substr(0, escape));
  for (std::size_t i = escape; i < text.size(); ++i) {
    char c = text[i];
    if (c == '\\' && i + 1 < text.size()) {
      if (text[i + 1] == '\\') {
        ++i;
      } else if (i + 2 < text.size()) {
        const auto* end = text.data() + i + 3;
        unsigned char byte;
        const auto [ptr, ec] = std::from_chars(end - 2, end, byte, 16);
        if (ec == std::errc{} && ptr == end) {
          c = static_cast<char>(byte);
          i += 2;
        }
      }
    }
    result += c;
  }
  return result;
}
template <auto Member, class Owner>
void check_name(const Owner& node, std::string_view name,
                cursiv::ValidationAcceptor& accept) {
  if (name.find('\0') != name.npos ||
      (name.find("\\00") != name.npos &&
       decoded_name(name).find('\0') != std::string::npos))
    accept.error(node, "NUL character is not allowed in names")
        .template property<Member>()
        .code("llvmir.nul-name");
}
template <auto Member, class Owner>
void check_name(const Owner& node, const std::optional<std::string_view>& name,
                cursiv::ValidationAcceptor& accept) {
  if (name) check_name<Member>(node, *name, accept);
}
}  // namespace

void LlvmIrValidator::checkType(const ast::Type& node,
                                cursiv::ValidationAcceptor& accept) const {
  if (const auto* n = cursiv::ast_cast<ast::IntType>(&node)) {
    const auto width = unsigned_value(n->text.substr(1));
    if (!width || *width == 0 || *width > (1 << 23))
      accept.error(node, "integer width must be between 1 and 8388608");
  } else if (const auto* n = cursiv::ast_cast<ast::ByteType>(&node)) {
    const auto width = unsigned_value(n->text.substr(1));
    if (!width || *width == 0 || *width > (1 << 23))
      accept.error(node, "byte width must be between 1 and 8388608");
  } else if (const auto* n = cursiv::ast_cast<ast::ArrayType>(&node)) {
    if (!unsigned_value(n->length))
      accept.error(node, "array length must be a uint64");
  } else if (const auto* n = cursiv::ast_cast<ast::VectorType>(&node)) {
    const auto length = unsigned_value(n->length);
    if (!length || *length == 0 || *length > 0xffffffffULL)
      accept.error(node, "vector length must be a non-zero uint32");
  } else if (const auto* n = cursiv::ast_cast<ast::PointerType>(&node)) {
    const auto* pointer = cursiv::ast_cast<ast::PointerType>(n->pointee);
    if ((pointer && !pointer->pointee) ||
        cursiv::ast_cast<ast::VoidType>(n->pointee) ||
        cursiv::ast_cast<ast::LabelType>(n->pointee) ||
        cursiv::ast_cast<ast::MetadataType>(n->pointee) ||
        cursiv::ast_cast<ast::TokenType>(n->pointee))
      accept.error(node, "invalid pointer element type");
    if (n->addrSpace) {
      const auto space = unsigned_value(*n->addrSpace);
      if (!space || *space > 0xffffff)
        accept.error(node, "address space must fit in 24 bits");
    }
  } else if (const auto* n = cursiv::ast_cast<ast::TargetType>(&node)) {
    bool seen_integer = false;
    for (const auto& p : n->parameters) {
      if (const auto* integer = std::get_if<std::string_view>(&p)) {
        seen_integer = true;
        const auto value = unsigned_value(*integer);
        if (!value || *value > 0xffffffffULL)
          accept.error(node, "target type integer parameters must be uint32");
      } else if (seen_integer) {
        accept.error(node,
                     "target type parameters must precede integer parameters");
      }
    }
  }
}

void LlvmIrValidator::checkParams(const ast::Params& params,
                                  cursiv::ValidationAcceptor& accept) const {
  const bool type = cursiv::ast_cast<ast::FunctionType>(params.parent);
  std::uint64_t nextSlot = 0;
  std::unordered_set<std::string> names;
  for (const auto* param : params.params) {
    if (cursiv::ast_cast<ast::VoidType>(param->type) ||
        cursiv::ast_cast<ast::LabelType>(param->type) ||
        cursiv::ast_cast<ast::FunctionType>(param->type))
      accept.error(*param, "invalid type for function argument")
          .property<&ast::Param::type>();
    if (type && !param->attrs.empty())
      accept.error(*param, "attributes are invalid in a function type")
          .property<&ast::Param::attrs>();
    if (!param->name) {
      ++nextSlot;
      continue;
    }
    check_name<&ast::Param::name>(*param, param->name, accept);
    auto name = param->name->substr(1);
    if (!name.empty() && name.front() >= '0' && name.front() <= '9') {
      const auto slot = unsigned_value(name);
      if (!slot || *slot > 0xffffffffULL)
        accept.warning(*param, "argument number exceeds 32 bits")
            .property<&ast::Param::name>();
      else if (*slot < nextSlot)
        accept.error(*param, "argument number precedes the next free slot")
            .property<&ast::Param::name>();
      else
        nextSlot = *slot + 1;
      continue;
    }
    if (name.starts_with('"')) name = name.substr(1, name.size() - 2);
    if (name.empty()) continue;
    if (type || !names.insert(decoded_name(name)).second)
      accept.error(*param, type ? "argument name invalid in function type"
                                : "duplicate argument name")
          .property<&ast::Param::name>();
  }
}

void LlvmIrValidator::checkAttribute(const ast::Attr& node,
                                     cursiv::ValidationAcceptor& accept) const {
  if (one_of(node.name, {"align", "alignstack"}) && node.intArg &&
      !alignment(*node.intArg))
    accept.error(node,
                 "alignment must be a power of two no greater than 4294967296");
  if (node.name == "allocsize" && node.intArg2 && node.intArg == node.intArg2)
    accept.error(node, "allocsize indices must refer to different parameters");
  if (node.name == "memory") {
    bool seen_location = false, seen_target_location = false;
    if (node.entries.empty())
      accept.error(node, "memory requires an access kind");
    for (const auto* entry : node.entries) {
      if (entry->grouped || entry->values.size() != 1 ||
          !one_of(entry->values.empty() ? "" : entry->values[0],
                  {"none", "read", "write", "readwrite"}))
        accept.error(*entry,
                     "memory access must be none, read, write or readwrite");
      if (entry->name) {
        if (!one_of(*entry->name, {"argmem", "inaccessiblemem", "errnomem",
                                   "target_mem", "target_mem0", "target_mem1"}))
          accept.error(*entry, "unknown memory location");
        if (*entry->name == "target_mem" && seen_target_location)
          accept.error(
              *entry,
              "target memory default must precede its specific locations");
        seen_target_location |=
            one_of(*entry->name, {"target_mem0", "target_mem1"});
        seen_location = true;
      } else if (seen_location) {
        accept.error(*entry, "default memory access must be specified first");
      }
    }
  }
  if (node.name == "nofpclass") {
    bool valid = node.entries.size() == 1;
    if (valid) {
      const auto& entry = *node.entries[0];
      valid = !entry.name && !entry.grouped && !entry.values.empty();
      if (entry.values.size() == 1 && unsigned_value(entry.values[0])) {
        const auto mask = *unsigned_value(entry.values[0]);
        valid &= mask != 0 && mask <= 1023;
      } else {
        for (const auto word : entry.values)
          valid &= one_of(word, {"all", "nan", "snan", "qnan", "inf", "ninf",
                                 "pinf", "norm", "nnorm", "pnorm", "sub",
                                 "nsub", "psub", "zero", "nzero", "pzero"});
      }
    }
    if (!valid)
      accept.error(node,
                   "nofpclass requires a non-zero 10-bit mask or floating "
                   "point classes");
  }
}

void LlvmIrValidator::checkInstruction(
    const ast::Instruction& node, cursiv::ValidationAcceptor& accept) const {
  if (const auto* n = cursiv::ast_cast<ast::GenericInst>(&node)) {
    if (n->result && one_of(n->op, {"store", "fence", "resume", "unreachable",
                                    "catchret", "cleanupret"}))
      accept.error(node, "a void instruction cannot have a result name");
    for (std::size_t i = 0; i < n->align.size(); ++i)
      if (!alignment(n->align[i]))
        accept
            .error(*n,
                   "instruction alignment must be a power of two no greater "
                   "than 4294967296")
            .property<&ast::GenericInst::align>(i)
            .code("llvmir.alignment");
    for (std::size_t i = 0; i < n->addrSpace.size(); ++i) {
      const auto space = unsigned_value(n->addrSpace[i]);
      if (!space || *space > 0xffffff)
        accept.error(*n, "address space must fit in 24 bits")
            .property<&ast::GenericInst::addrSpace>(i)
            .code("llvmir.address-space");
    }
    const bool atomic =
        std::find(n->flags.begin(), n->flags.end(), "atomic") != n->flags.end();
    if (atomic && n->align.empty() && one_of(n->op, {"load", "store"}))
      accept.error(node, "atomic load and store require explicit alignment");
    for (const auto order : n->orderings) {
      if ((n->op == "load" && one_of(order, {"release", "acq_rel"})) ||
          (n->op == "store" && one_of(order, {"acquire", "acq_rel"})) ||
          (n->op == "fence" && one_of(order, {"unordered", "monotonic"})) ||
          (one_of(n->op, {"atomicrmw", "cmpxchg"}) && order == "unordered"))
        accept.error(node, "atomic ordering is invalid for this instruction");
    }
    if (n->op == "cmpxchg" && n->orderings.size() == 2 &&
        one_of(n->orderings[1], {"release", "acq_rel"}))
      accept.error(node, "cmpxchg failure ordering cannot release");
    if (n->op == "atomicrmw" &&
        std::find(n->flags.begin(), n->flags.end(), "elementwise") !=
            n->flags.end() &&
        std::find(n->orderings.begin(), n->orderings.end(), "seq_cst") !=
            n->orderings.end())
      accept.error(node,
                   "elementwise atomicrmw cannot be sequentially consistent");
    std::unordered_set<std::string_view> uniqueFlags;
    for (const auto flag : n->flags) {
      if (one_of(flag, {"nuw", "nsw", "nneg"}) &&
          !uniqueFlags.insert(flag).second)
        accept.error(node, "Duplicate instruction flag.",
                     "llvmir.duplicate-flag");
      if (one_of(flag, {"afn", "arcp", "contract", "fast", "ninf", "nnan",
                        "nsz", "reassoc"}) &&
          !one_of(n->op,
                  {"fneg", "fadd", "fsub", "fmul", "fdiv", "frem", "fcmp",
                   "select", "fptrunc", "fpext", "sitofp", "uitofp"}))
        accept.error(node, "Fast-math flag is invalid for this opcode.",
                     "llvmir.fast-math");
      if ((flag == "disjoint" && n->op != "or") ||
          (flag == "nneg" && !one_of(n->op, {"zext", "uitofp"})) ||
          (one_of(flag, {"nuw", "nsw"}) &&
           !one_of(n->op,
                   {"add", "sub", "mul", "shl", "trunc", "getelementptr"})))
        accept.error(node, "flag is not valid for this instruction");
    }
  } else if (const auto* n = cursiv::ast_cast<ast::CallInst>(&node)) {
    if (n->forwardsVarargs && (!n->tailKind || *n->tailKind != "musttail"))
      accept.error(node, "Only a musttail call may forward variadic arguments.",
                   "llvmir.varargs-forward");
    if (n->result && n->type && cursiv::ast_cast<ast::VoidType>(n->type))
      accept.error(node, "a void call cannot have a result name");
  } else if (node.result && (cursiv::ast_cast<ast::RetInst>(&node) ||
                             cursiv::ast_cast<ast::BrInst>(&node) ||
                             cursiv::ast_cast<ast::CondBrInst>(&node) ||
                             cursiv::ast_cast<ast::SwitchInst>(&node) ||
                             cursiv::ast_cast<ast::IndirectBrInst>(&node))) {
    accept.error(node, "a terminator cannot have a result name");
  }
}

void LlvmIrValidator::checkMetadata(const ast::SpecializedMdNode& node,
                                    cursiv::ValidationAcceptor& accept) const {
  std::unordered_set<std::string_view> names;
  for (const auto* field : node.fields)
    if (!names.insert(field->name).second)
      accept.error(*field, "duplicate metadata field");
  if ((node.kind == "!DIExpression" && !node.fields.empty()) ||
      (node.kind != "!DIExpression" && !node.positional.empty()))
    accept.error(node, "only DIExpression uses positional metadata fields");
}

void LlvmIrValidator::checkModule(const ast::Module& node,
                                  cursiv::ValidationAcceptor& accept) const {
  std::unordered_set<std::uint64_t> definitions;
  for (const auto* entity : node.entities) {
    if (const auto* def = cursiv::ast_cast<ast::MetadataDef>(entity)) {
      const auto id = unsigned_value(def->id.substr(1));
      if (!id || *id > 0xffffffffULL)
        accept.error(*def, "metadata identifier must be a uint32");
      if (id && !definitions.insert(*id).second)
        accept.error(*def, "duplicate metadata definition");
    }
  }
  std::function<void(const cursiv::AstNode&)> visit = [&](const auto& n) {
    if (const auto* name = cursiv::ast_cast<ast::Ident>(&n))
      check_name<&ast::Ident::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::FuncHeader>(&n))
      check_name<&ast::FuncHeader::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::GlobalVar>(&n))
      check_name<&ast::GlobalVar::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::IndirectSymbol>(&n))
      check_name<&ast::IndirectSymbol::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::TypeDef>(&n))
      check_name<&ast::TypeDef::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::NamedType>(&n))
      check_name<&ast::NamedType::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::ComdatDef>(&n))
      check_name<&ast::ComdatDef::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::BasicBlock>(&n))
      check_name<&ast::BasicBlock::label>(*name, name->label, accept);
    if (const auto* name = cursiv::ast_cast<ast::Label>(&n))
      check_name<&ast::Label::name>(*name, name->name, accept);
    if (const auto* name = cursiv::ast_cast<ast::PhiIncoming>(&n))
      check_name<&ast::PhiIncoming::block>(*name, name->block, accept);
    if (const auto* name = cursiv::ast_cast<ast::BlockAddressConst>(&n))
      check_name<&ast::BlockAddressConst::function>(*name, name->function,
                                                    accept);
    if (const auto* name = cursiv::ast_cast<ast::BlockAddressConst>(&n))
      check_name<&ast::BlockAddressConst::block>(*name, name->block, accept);
    if (const auto* name = cursiv::ast_cast<ast::Instruction>(&n))
      check_name<&ast::Instruction::result>(*name, name->result, accept);
    if (const auto* name = cursiv::ast_cast<ast::UseListOrderBB>(&n))
      check_name<&ast::UseListOrderBB::func>(*name, name->func, accept);
    if (const auto* name = cursiv::ast_cast<ast::UseListOrderBB>(&n))
      check_name<&ast::UseListOrderBB::block>(*name, name->block, accept);
    if (const auto* ref = cursiv::ast_cast<ast::MdRef>(&n)) {
      const auto id = unsigned_value(ref->id.substr(1));
      if (!id || !definitions.contains(*id))
        accept.error(*ref, "undefined metadata reference");
    }
    services.astReflection->visitProperties(
        n, [&](auto, auto, auto& child) { visit(child); });
  };
  visit(node);
}

void register_validation_checks(LlvmIrCoreServices& services) {
  using V = LlvmIrValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkType, &V::checkParams, &V::checkAttribute,
                       &V::checkInstruction, &V::checkMetadata, &V::checkModule>(
          *services.validator);
}

}  // namespace llvmir
