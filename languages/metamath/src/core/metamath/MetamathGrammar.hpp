#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "metamath/ast.hpp"

namespace metamath {

struct Metamath : cursiv::GrammarSpec {
  struct WS : terminal<some(s)> {};
  struct BLOCK_COMMENT : terminal<through(lit<"$(">, lit<"$)">)> {};
  struct SYMBOL : terminal<some(cr<"!-#%-~">)> {};
  struct FILENAME : terminal<some(cr<"!-~">)> {};
  struct PROOF_LABEL : terminal<some(cr<R"(!-#%-'*-9;-<>@-~)">)> {};

  struct IncludeStmt
      : rule<lit<"$["> + assign<&ast::IncludeStmt::filename>(ref<FILENAME>) +
             lit<"$]">> {};

  struct Symbol : rule<assign<&ast::Symbol::name>(ref<SYMBOL>)> {};
  struct SymbolRef : rule<assign<&ast::SymbolRef::symbol>(ref<SYMBOL>)> {};
  struct LabelRef : rule<assign<&ast::LabelRef::target>(ref<PROOF_LABEL>)> {};

  static constexpr auto Declared =
      many(append<&ast::MathStatement::math>(ref<IncludeStmt> | ref<Symbol>));
  static constexpr auto Math = many(
      append<&ast::MathStatement::math>(ref<IncludeStmt> | ref<SymbolRef>));
  static constexpr auto Label =
      option(assign<&ast::LabeledStatement::name>(ref<SYMBOL>));

  struct ConstantStmt
      : rule<create<ast::ConstantStmt>(lit<"$c"> + Declared + lit<"$.">)> {};
  struct VariableStmt
      : rule<create<ast::VariableStmt>(lit<"$v"> + Declared + lit<"$.">)> {};
  struct DisjointStmt
      : rule<create<ast::DisjointStmt>(lit<"$d"> + Math + lit<"$.">)> {};
  struct FloatingStmt
      : rule<create<ast::FloatingStmt>(Label + lit<"$f"> + Math + lit<"$.">)> {
  };
  struct EssentialStmt
      : rule<create<ast::EssentialStmt>(Label + lit<"$e"> + Math + lit<"$.">)> {
  };
  struct AxiomStmt
      : rule<create<ast::AxiomStmt>(Label + lit<"$a"> + Math + lit<"$.">)> {};

  struct ProofStep
      : rule<((assign<&ast::ProofStep::target>(ref<PROOF_LABEL>) + lit<"="> +
               option(assign<&ast::ProofStep::name>(ref<PROOF_LABEL>) +
                      lit<":">)) |
              (assign<&ast::ProofStep::name>(ref<PROOF_LABEL>) + lit<":">)) +
             (assign<&ast::ProofStep::label>(ref<LabelRef>) | lit<"?">)> {};
  struct UncompressedProof
      : rule<many(append<&ast::UncompressedProof::steps>(
            ref<IncludeStmt> | ref<ProofStep> | ref<LabelRef> | lit<"?">))> {};
  struct CompressedProof : rule<lit<"("> +
                                many(append<&ast::CompressedProof::labels>(
                                    ref<IncludeStmt> | ref<LabelRef>)) +
                                lit<")"> +
                                many(append<&ast::CompressedProof::blocks>(
                                    ref<IncludeStmt> | ref<SYMBOL>))> {};
  struct ProvableStmt
      : rule<Label + lit<"$p"> + Math + lit<"$="> +
             assign<&ast::ProvableStmt::proof>(ref<CompressedProof> |
                                               ref<UncompressedProof>) +
             lit<"$.">> {};

  struct DeferredStmt
      : rule<option(append<&ast::MathStatement::math>(ref<SymbolRef>)) +
             append<&ast::MathStatement::math>(ref<IncludeStmt>) + Math +
             option(lit<"$="> +
                    assign<&ast::DeferredStmt::proof>(ref<CompressedProof> |
                                                      ref<UncompressedProof>)) +
             lit<"$.">> {};
  struct ScopeOpen : rule<create<ast::ScopeOpen>(lit<"${">)> {};
  struct ScopeClose : rule<create<ast::ScopeClose>(lit<"$}">)> {};
  static constexpr auto Statement =
      ref<DeferredStmt> | ref<IncludeStmt> | ref<ScopeOpen> | ref<ScopeClose> |
      ref<ConstantStmt> | ref<VariableStmt> | ref<DisjointStmt> |
      ref<FloatingStmt> | ref<EssentialStmt> | ref<AxiomStmt> |
      ref<ProvableStmt>;
  struct Database : rule<many(append<&ast::Database::stmts>(Statement))> {};

  using entry = Database;
  using ignored = WS;
  using hidden = list<BLOCK_COMMENT>;
};

}  // namespace metamath
