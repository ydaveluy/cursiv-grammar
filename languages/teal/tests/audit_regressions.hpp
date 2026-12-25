#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "teal/CoreServices.hpp"
#include "teal/ast.hpp"
#include "teal/generated/Teal/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = teal::generated::Teal::createParser();

  namespace ast = teal::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "local a,b,c: number,string,boolean = 1,'x',true\nlocal function f(): "
      "number,string,boolean return 1,'x',true end");

  auto* b = as<ast::Block>(r.value);
  auto* d = b && !b->statements.empty()
                ? as<ast::LocalAttrAssignStat>(b->statements[0])
                : nullptr;
  CHECK(d && d->types.size() == 3);
  for (const char* newline : {"\n", "\r", "\r\n", "\n\r"}) {
    const std::string source =
        std::string("local x = [==[") + newline + "a" + newline + "b]==]";
    const auto long_result = cursiv::test::expectCleanParse(*parser, source);
    const auto* root = long_result.valueAs<ast::Block>();
    const auto* local =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::LocalAttrAssignStat>(root->statements[0])
            : nullptr;
    const auto* value =
        local && local->values.size() == 1
            ? cursiv::ast_cast<ast::StringExpr>(local->values[0])
            : nullptr;
    CHECK(value && value->value == "a\nb");
  }
  {
    const auto modern = cursiv::test::expectCleanParse(
        *parser,
        "global a,b,c: number,string,boolean\n"
        "local record Point x:number y:number end\n"
        "local enum Color 'red' 'blue' end\n"
        "global record R field:number end\n"
        "local type Str = string\n"
        "local type F = function(number):number");
    const auto* block = modern.valueAs<ast::Block>();
    CHECK(block && block->statements.size() == 6);
    const auto* global =
        block && block->statements.size() == 6
            ? cursiv::ast_cast<ast::GlobalAttrStat>(block->statements[0])
            : nullptr;
    const auto* local =
        block && block->statements.size() == 6
            ? cursiv::ast_cast<ast::LocalNewTypeStat>(block->statements[1])
            : nullptr;
    const auto* record =
        local ? cursiv::ast_cast<ast::RecordNewType>(local->value) : nullptr;
    const auto* alias =
        block && block->statements.size() == 6
            ? cursiv::ast_cast<ast::LocalNewTypeStat>(block->statements[4])
            : nullptr;
    CHECK(global && global->types.size() == 3 && record &&
          record->fields.size() == 2 && !record->legacy &&
          local->name == "Point" && record->parent == local && alias &&
          alias->name == "Str" &&
          cursiv::ast_cast<ast::AliasNewType>(alias->value));
  }
  for (const char* name : {"number", "string", "boolean", "as", "is", "enum",
                           "global", "record", "functiontype", "type"}) {
    const auto source = std::string("local ") + name + "=1";
    const auto r = cursiv::test::expectCleanParse(*parser, source);
    const auto* block = r.valueAs<ast::Block>();
    const auto* decl =
        block && block->statements.size() == 1
            ? cursiv::ast_cast<ast::LocalAttrAssignStat>(block->statements[0])
            : nullptr;
    CHECK(decl && decl->vars.size() == 1 && decl->vars[0]->name == name);
  }
  for (const char* source :
       {"--[=unfinished\nlocal x=1", "local x=\"a\\\r\nb\""}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
  for (const char* source : {R"(local x="a\q")", R"(local x="\256")",
                             R"(local x="\xG0")", R"(local x="\u{}")"}) {
    const auto r = parser->parse(source, cursiv::kNoCancel);
    CHECK(r.accepted);
    CHECK(!r.cst().recovered());
    CHECK(r.diagnostics.size() == 1 &&
          r.diagnostics[0].kind == cursiv::DiagnosticKind::ConversionError);
  }
  // What the grammar reads and the validator refuses.
  struct Refused {
    const char* source;
    const char* code;
  };
  const auto language = cursiv::createLanguage<teal::TealCoreServices,
                                               teal::TealSharedCoreServices,
                                               teal::install_core_module>();
  for (const auto& [source, code] :
       {Refused{"local Point = record x:number end", "teal.legacy-type"},
        Refused{"local function f(a?, b) end", "teal.parameter-order"},
        Refused{"local x: function(a?: any...)", "teal.optional-variadic"},
        Refused{"local x: function(?any...)", "teal.optional-variadic"}}) {
    const auto result =
        cursiv::test::validationHelper(language.language, source);
    CHECK(result.diagnostics.size() == 1 && result.diagnostics[0].code &&
          result.diagnostics[0].code->isString() &&
          result.diagnostics[0].code->string() == code);
  }
}
}  // namespace audit_regressions
