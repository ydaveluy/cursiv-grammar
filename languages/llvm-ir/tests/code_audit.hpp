#pragma once

#include <functional>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"

namespace code_audit {
namespace ast = llvmir::ast;
#include "repeated_alignment.hpp"
inline void run() {
  const auto language = cursiv::createLanguage<llvmir::LlvmIrCoreServices,
                                               llvmir::LlvmIrSharedCoreServices,
                                               llvmir::install_core_module>();

  auto parse = [&](std::string_view source) {
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(result.valueAs<ast::Module>() != nullptr);
    std::unordered_set<const cursiv::AstNode*> reached;
    std::function<void(const cursiv::AstNode*, const cursiv::AstNode*)> visit =
        [&](const auto* n, const auto* parent) {
          if (!n) return;
          CHECK(n->parent == parent);
          if (!reached.insert(n).second) {
            CHECK(!"unique ownership");
            return;
          }
          language.language.astReflection->visitProperties(
              *n, [&](auto, auto, auto& child) { visit(&child, n); });
        };
    visit(result.value, nullptr);
    CHECK(reached.size() == result.nodes().size());
    return result;
  };
  auto validate = [&](std::string_view source) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:llvmir", "llvmir", 0, std::string(source)));
    document.language = &language.language;
    document.parseResult = parse(source);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    auto diagnostics = language.language.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    return diagnostics;
  };
  for (const auto* source :
       {"declare void @f(i8 signext %x, ptr nonnull %y, ...)",
        "%T = type void (ptr, i32, ...)", "%T = type i32 (i8 %1)*",
        "%T = type i32 (i8 %\"\")", "declare void @f(i32 (i8)*)",
        "declare void @f(i32 %1, i32 %4, ptr %x, i32 %5)",
        "declare void @f(i8**, void ()*, ptr addrspace(2))",
        R"(declare void @f(i8 %a, i8 %"\41"))",
        R"(declare void @f(i8 %a, i8 %"\\61"))",
        "declare void @f(metadata, token)"}) {
    CHECK(validate(source).empty());
  }
  for (const auto* source :
       {"%T = type void (i8 %9999999999999999999999999)",
        "declare void @f(i8 %4294967296)"}) {
    const auto diagnostics = validate(source);
    REQUIRE(diagnostics.size() == 1);
    CHECK(diagnostics.front().severity == cursiv::DiagnosticSeverity::Warning);
  }
  for (const auto* source :
       {"%T = type void (i8 %x)", "%T = type void (i8 %\"0\")",
        "%T = type void (ptr nonnull)", "%T = type i32 (i8 signext)*",
        "declare void @f(void)", "declare void @f(label)",
        "declare void @f(i32 (i8))", "%T = type i32 (void)",
        "declare void @f(i32 %x, i32 %x)", "%T = type i32 (ptr %1, ptr %0)",
        "declare void @f(i32 %x, i32 %\"x\")", "%T = type void (i32 %u0x1)",
        R"(declare void @f(i8 %a, i8 %"\61"))",
        R"(declare void @f(i8 %"\61\30", i8 %a0))",
        R"(declare void @f(i8 %"\5C", i8 %"\\"))",
        "declare void @f(void*)", "declare void @f(label*)",
        "declare void @f(metadata*)", "declare void @f(token*)",
        "declare void @f(ptr*)",
        "declare void @f(i8, ptr %0)"}) {
    CHECK(validate(source).size() == 1);
  }
  const std::string source =
      cursiv::test::readFile(CURSIV_TEST_DIR "/native_features.ll");
  const auto result = parse(source);
  const auto* module = result.valueAs<ast::Module>();
  const ast::FuncDef *features = nullptr, *debug = nullptr, *splat = nullptr;
  const ast::IndirectSymbol *alias = nullptr, *ifunc = nullptr;
  const ast::GlobalVar *raw = nullptr, *auth = nullptr;
  const ast::FuncDecl* target = nullptr;
  bool pair = false, named_metadata = false;
  if (module)
    for (const auto* e : module->entities) {
      if (const auto* n = cursiv::ast_cast<ast::TypeDef>(e);
          n && n->name == "%Pair") {
        const auto* structure = cursiv::ast_cast<ast::StructType>(n->type);
        const auto* byte =
            structure && structure->members.size() == 2
                ? cursiv::ast_cast<ast::ByteType>(structure->members[0])
                : nullptr;
        pair = structure && structure->packed && byte && byte->text == "b8";
      }
      if (const auto* n = cursiv::ast_cast<ast::GlobalVar>(e)) {
        if (n->name == "@raw") raw = n;
        if (n->name == "@auth") auth = n;
      }
      if (const auto* n = cursiv::ast_cast<ast::IndirectSymbol>(e)) {
        if (n->name == "@tls") alias = n;
        if (n->name == "@ifunc") ifunc = n;
      }
      if (const auto* n = cursiv::ast_cast<ast::FuncDecl>(e);
          n && n->header && n->header->name == "@target_arg")
        target = n;
      if (const auto* n = cursiv::ast_cast<ast::FuncDef>(e); n && n->header) {
        if (n->header->name == "@features") features = n;
        if (n->header->name == "@debug") debug = n;
        if (n->header->name == "@splat") splat = n;
      }
      if (const auto* n = cursiv::ast_cast<ast::NamedMetadataDef>(e);
          n && n->name == "!llvm.dbg.cu" && n->nodes.size() == 1) {
        const auto* ref = std::get_if<ast::MdRef*>(&n->nodes[0]);
        named_metadata = ref && *ref && (*ref)->id == "!100";
      }
    }
  CHECK(pair);
  const auto* bytes =
      raw ? cursiv::ast_cast<ast::ArrayConst>(raw->initializer) : nullptr;
  CHECK(bytes && bytes->cString == R"("a\00\22\5C")");
  const auto* ptrauth =
      auth ? cursiv::ast_cast<ast::ConstantExpr>(auth->initializer) : nullptr;
  CHECK(ptrauth && ptrauth->op == "ptrauth" && ptrauth->operands.size() == 3);
  CHECK(alias && alias->threadLocal && alias->tlsModel == "localdynamic" &&
        alias->kind == "alias");
  const auto* ifunc_md =
      ifunc && ifunc->metadata.size() == 1
          ? std::get_if<ast::MdRef*>(&ifunc->metadata[0]->node)
          : nullptr;
  CHECK(ifunc && ifunc->kind == "ifunc" && ifunc_md && *ifunc_md &&
        (*ifunc_md)->id == "!0");
  const auto* target_type = target && target->header->params &&
                                    target->header->params->params.size() == 1
                                ? cursiv::ast_cast<ast::TargetType>(
                                      target->header->params->params[0]->type)
                                : nullptr;
  CHECK(target_type && target_type->name == "\"spirv.Event\"");
  if (features && features->body && features->body->blocks.size() == 1) {
    const auto& instructions = features->body->blocks[0]->instructions;
    CHECK(instructions.size() == 7);
    if (instructions.size() == 7) {
      for (std::size_t i = 0; i < 6; ++i)
        CHECK(instructions[i]->result.has_value());
      const auto* zext = cursiv::ast_cast<ast::GenericInst>(instructions[1]);
      const auto* trunc = cursiv::ast_cast<ast::GenericInst>(instructions[2]);
      const auto* cmp = cursiv::ast_cast<ast::GenericInst>(instructions[3]);
      const auto* gep = cursiv::ast_cast<ast::GenericInst>(instructions[4]);
      CHECK(zext && zext->flags.size() == 1 && zext->flags[0] == "nneg" &&
            trunc && trunc->flags.size() == 2 && cmp &&
            cmp->predicate == "eq" && cmp->flags[0] == "samesign" && gep &&
            gep->operands.size() == 2 && gep->flags.size() == 2);
      const auto* md =
          instructions[5]->metadata.size() == 1
              ? std::get_if<ast::MdRef*>(&instructions[5]->metadata[0]->node)
              : nullptr;
      CHECK(md && *md && (*md)->id == "!0");
      const auto* call = cursiv::ast_cast<ast::CallInst>(instructions[6]);
      CHECK(call && call->args.size() == 2 && !call->args[0]->isMetadata &&
            call->args[0]->attrs.size() == 1 &&
            call->args[1]->attrs.size() == 1);
      if (call && call->args.size() == 2 && call->args[0]->attrs.size() == 1 &&
          call->args[1]->attrs.size() == 1) {
        const auto& capture = *call->args[0]->attrs[0];
        const auto& range = *call->args[1]->attrs[0];
        CHECK(capture.name == "captures" && capture.entries.size() == 2 &&
              capture.entries[0]->name == "ret" &&
              capture.entries[0]->values.size() == 1 &&
              capture.entries[0]->values[0] == "address" &&
              capture.entries[1]->values[0] == "provenance");
        CHECK(range.name == "range" && range.typeArg && range.intArg == "0" &&
              range.intArg2 == "4");
      }
    }
  } else
    CHECK(!"feature function body");
  if (debug && debug->body && debug->body->blocks.size() == 1 &&
      debug->body->blocks[0]->terminator) {
    const auto& records = debug->body->blocks[0]->terminator->debugRecords;
    CHECK(records.size() == 1 && records[0]->kind == "#dbg_value" &&
          records[0]->args.size() == 4);
    if (records.size() == 1 && records[0]->args.size() == 4) {
      const auto* value = std::get_if<ast::TypedValue*>(&records[0]->args[0]);
      const auto* variable = std::get_if<ast::MdRef*>(&records[0]->args[1]);
      const auto* expression =
          std::get_if<ast::SpecializedMdNode*>(&records[0]->args[2]);
      const auto* location = std::get_if<ast::MdRef*>(&records[0]->args[3]);
      CHECK(value && *value && variable && *variable &&
            (*variable)->id == "!104" && expression && *expression &&
            (*expression)->kind == "!DIExpression" && location && *location &&
            (*location)->id == "!105");
    }
  } else
    CHECK(!"debug function body");
  const auto* ret =
      splat && splat->body && !splat->body->blocks.empty()
          ? cursiv::ast_cast<ast::RetInst>(splat->body->blocks[0]->terminator)
          : nullptr;
  const auto* value =
      ret && ret->value
          ? cursiv::ast_cast<ast::ConstantExpr>((*ret->value)->value)
          : nullptr;
  CHECK(value && value->op == "splat" && value->operands.size() == 1);
  CHECK(named_metadata);
  CHECK(validate(source).empty());
  {
    const auto summary_source =
        cursiv::test::readFile(CURSIV_TEST_DIR "/native_summary.ll");
    const auto r = parse(summary_source);
    const auto* m = r.valueAs<ast::Module>();
    CHECK(m && m->entities.size() == 4);
    if (m && m->entities.size() == 4) {
      const auto* gv = cursiv::ast_cast<ast::SummaryEntry>(m->entities[1]);
      const auto* flags = cursiv::ast_cast<ast::SummaryEntry>(m->entities[2]);
      CHECK(gv && gv->id == "^1" && gv->definition &&
            gv->definition->name == "gv" &&
            gv->definition->value->elements.size() == 2 && flags &&
            flags->definition->value->atoms.size() == 1 &&
            flags->definition->value->atoms[0] == "8");
    }
    CHECK(validate(summary_source).empty());
  }
  for (std::string_view invalid :
       {"@g = global i0 0", "@g = global b0 0",
        "@g = external global [ -1 x i8 ]", "@g = external global <0 x i32>",
        "declare void @f(ptr addrspace(16777216))",
        "declare void @f(target(\"audit\", 1, i32))",
        "declare void @f(ptr align 3)", "declare void @f(ptr nofpclass(0))",
        "declare void @f() memory(argmem: read, read)",
        "define void @f() { %x = ret void }",
        "define void @f(ptr %p) { %x = load atomic i32, ptr %p acquire ret "
        "void }",
        "define void @f() { fence monotonic ret void }",
        "define void @f(ptr %p) { store atomic i32 0, ptr %p acquire, align 4 "
        "ret void }",
        "define void @f(i32 %x) { %r = and disjoint i32 %x, 1 ret void }",
        "!0 = !DIFile(filename: \"a\", filename: \"b\", directory: \"\")",
        "!0 = !{!99}", "!0 = !{} !0 = !{}"})
    CHECK(!validate(invalid).empty());
  CHECK(validate("!00 = !{} !named = !{!0}").empty());
  {
    constexpr std::string_view quoted = R"(define i32 @f(i32 %"arg\00n") {
      %result = add i32 %"arg\00n", 1
      ret i32 %result
    })";
    const auto diagnostics = validate(quoted);
    CHECK(diagnostics.size() == 2);
    for (const auto& d : diagnostics) {
      CHECK(d.code && *d.code == "llvmir.nul-name" &&
            d.range.end > d.range.begin &&
            quoted.substr(d.range.begin, d.range.end - d.range.begin) ==
                R"(%"arg\00n")");
    }
    CHECK(validate(R"(define i32 @f(i32 %"arg\\00n") { ret i32 %"arg\\00n" })")
              .empty());
    CHECK(validate(R"(!0 = !{!"bytes\00\FF"})").empty());
  }
  {
    const auto result = parse(
        "declare i32 @g(i32,...) define i32 @f(i32 %x,...){%r=musttail call "
        "i32(i32,...) @g(i32 %x,...) ret i32 %r}");
    bool forward = false;
    for (const auto* n : result.nodes()) {
      if (const auto* call = cursiv::ast_cast<ast::CallInst>(n))
        forward |= call->forwardsVarargs && call->tailKind &&
                   *call->tailKind == "musttail" && call->args.size() == 1;
    }
    CHECK(forward);
  }
  CHECK(!validate("declare void @g(...) define void @f(){call void(...) "
                  "@g(...) ret void}")
             .empty());
  CHECK(!validate("define i32 @f(i8 %x){%v=zext nnan i8 %x to i32 ret i32 %v}")
             .empty());
  CHECK(validate("define float @f(i8 %x){%v=uitofp nnan nneg i8 %x to float "
                 "ret float %v}")
            .empty());
  repeated_alignment(parse, validate);
}
}  // namespace code_audit
