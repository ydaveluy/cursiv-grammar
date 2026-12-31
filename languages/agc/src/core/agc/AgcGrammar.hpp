// The agc language: its grammar. AGC assembly source is column-oriented --
// whitespace is not trivia here, it is the separator a line's label, opcode
// and operand fields are read against explicitly -- so nothing is declared
// `ignored` or `hidden`.
#pragma once

#include "agc/ast.hpp"
#include "cursiv/grammar/GrammarSpec.hpp"

namespace agc {

struct Agc : cursiv::GrammarSpec {
  // LABEL's own alphabet: letters, digits, and the symbols a label may
  // embed. A keyword must not run into any of these bytes either, so it is
  // also `word_boundary`.
  static constexpr auto word_boundary = cr<R"(a-zA-Z0-9_.+*/=&\\-)">;

  struct WS : terminal<some(cr<R"( \t)">)> {};
  struct EOL : terminal<some(cr<R"(\r\n)">)> {};
  struct COMMENT : terminal<lit<"#"> + many(cr<R"(^\r\n)">)> {};
  struct INCLUDE_PATH : terminal<some(cr<R"(^\r\n)">)> {};

  // No operator character starts a LABEL token: after an operand, `+ - * /`
  // must stay operators. `Label` reads a name that starts with one as the
  // operators then a LABEL.
  struct LABEL : terminal<cr<R"(a-zA-Z0-9_.=&\\)"> + many(word_boundary)> {};
  static constexpr auto Label =
      ref<LABEL> |
      (some(lit<"+"> | lit<"-"> | lit<"*"> | lit<"/">) + ref<LABEL>);

  static constexpr auto Eol = option(ref<WS>) + (ref<EOL> | eof);

  static constexpr auto Register =
      kw<"A", "L", "Q", "EB", "FB", "Z", "BB", "ARUPT", "LRUPT", "QRUPT",
         "BBRUPT", "BRUPT", "CYR", "SR", "CYL", "EDOP", "TIME2", "TIME1",
         "TIME3", "TIME4", "TIME5", "TIME6", "CDUX", "CDUY", "CDUZ", "OPTY",
         "OPTX", "PIPAX", "PIPAY", "PIPAZ", "Q-RHCCTR", "RHCP", "P-RHCCTR",
         "RHCY", "R-RHCCTR", "RHCR", "INLINK", "RNRAD", "GYROCTR", "GYROCMD",
         "CDUXCMD", "CDUYCMD", "CDUZCMD", "OPTYCMD", "OPTXCMD", "THRUST",
         "LEMONM", "OUTLINK", "ALTM">;

  static constexpr auto AxtOpcode = kw<"AXT,1", "AXT,2">;

  // The negative ones are `-` then the keyword: one `-1DNADR` token would beat
  // the `-` operator after an operand.
  static constexpr auto PseudoOpcode =
      kw<"1DNADR", "2DNADR", "3DNADR", "4DNADR", "5DNADR", "6DNADR", "DNCHAN",
         "DNPTR"> |
      (lit<"-"> + kw<"1DNADR">) | (lit<"-"> + kw<"2DNADR">) |
      (lit<"-"> + kw<"3DNADR">) | (lit<"-"> + kw<"4DNADR">) |
      (lit<"-"> + kw<"5DNADR">) | (lit<"-"> + kw<"6DNADR">) |
      (lit<"-"> + kw<"DNCHAN">) | (lit<"-"> + kw<"DNPTR">) |
      kw<"2DEC", "2DEC*", "2FCADR", "2CADR", "2BCADR"> |
      (lit<"-"> + kw<"2CADR">) |
      kw<"ECADR", "FCADR", "EBANK=", "SBANK=", "BBCON", "GENADR", "BANK",
         "BLOCK", "BNKSUM", "COUNT", "COUNT*", "DEC", "OCT", "SETLOC", "SUBRO">;

  static constexpr auto StandardOpcode =
      kw<"TC", "TCR", "CCS", "TCF", "DAS", "LXCH", "INCR", "AD", "ADS", "CA",
         "CS", "INDEX", "DXCH", "TS", "XCH", "MASK", "MSK", "READ", "WRITE",
         "RAND", "WAND", "ROR", "WOR", "RXOR", "EDRUPT", "BZF", "MSU", "QXCH",
         "AUG", "DIM", "DCA", "DCS", "SU", "BZMF", "MP", "XXALQ", "XLQ",
         "RETURN", "RELINT", "INHINT", "EXTEND", "NOOP", "DDOUBL", "DTCF",
         "COM", "ZL", "RESUME", "DTCB", "OVSK", "TCAA", "DOUBLE", "ZQ", "DCOM",
         "SQUARE", "PINC", "PCDU", "MINC", "MCDU", "DINC", "SHINC", "SHANC",
         "INOTRD", "INOTLD", "FETCH", "STORE", "GOJ", "TCSAJ", "CAF", "CAE",
         "CADR", "DMOVE", "VMOVE", "SMOVE", "DSU", "RTB", "ITC", "NOLOD",
         "EXIT", "BPL", "SIN", "COS", "CAD", "TEST", "VXSC", "DAD", "VXV",
         "VAD", "DMP", "BOV", "UNIT", "OCTAL", "ADRES", "ABVAL", "COMP", "DV",
         "NDX", "POUT", "MOUT", "ZOUT", "LODON", "TSLT">;

  // A mnemonic may also name a label. AXT,1 and AXT,2 occur only as opcodes.
  struct Mnemonic : rule<StandardOpcode | PseudoOpcode> {};
  struct Name : rule<Label | Register | ref<Mnemonic>> {};
  static constexpr auto Opcode = ref<Mnemonic> | AxtOpcode;

  static constexpr auto IndexGroup =
      lit<"("> + append<&ast::VariableRef::indices>(Label) + lit<")">;

  // `variable: LABEL | register_ | standard_opcode | pseudo_opcode |
  // LPAREN LABEL RPAREN | variable LPAREN LABEL RPAREN` flattened: a name
  // (or none, for the parenthesised-only form) followed by zero or more
  // index groups.
  struct Variable
      : rule<((assign<&ast::VariableRef::name>(ref<Name>) + many(IndexGroup)) |
              some(IndexGroup))> {};

  // `atom: inte | decimal | variable | label | register_` -- `inte` and
  // `decimal` are unreachable (see ast.hpp) and `label`/`register_` accept
  // nothing `variable` does not already accept, so only it remains.
  static constexpr auto Atom = ref<Variable>;

  struct MulTerm : rule<assign<&ast::MulTerm::operand>(Atom)> {};
  struct MulTail
      : rule<assign<&ast::MulTerm::op>(lit<"*"> | lit<"/">) + option(ref<WS>) +
             assign<&ast::MulTerm::operand>(Atom)> {};

  struct MulExpr : rule<append<&ast::MulExpr::terms>(ref<MulTerm>) +
                        many(option(ref<WS>) +
                             append<&ast::MulExpr::terms>(ref<MulTail>))> {};

  struct AddTerm : rule<assign<&ast::AddTerm::operand>(ref<MulExpr>)> {};
  struct AddTail
      : rule<assign<&ast::AddTerm::op>(lit<"+"> | lit<"-">) + option(ref<WS>) +
             assign<&ast::AddTerm::operand>(ref<MulExpr>)> {};

  // A `(` right after an expression indexes its last variable.
  struct Expression : rule<append<&ast::Expression::terms>(ref<AddTerm>) +
                           many(option(ref<WS>) +
                                append<&ast::Expression::terms>(ref<AddTail>)) +
                           !lit<"(">> {};

  struct CommentLine
      : rule<option(ref<WS>) + assign<&ast::CommentLine::text>(ref<COMMENT>) +
             Eol> {};

  struct SourceInclude
      : rule<lit<"$"> + assign<&ast::SourceInclude::path>(ref<INCLUDE_PATH>) +
             Eol> {};

  struct BlankLineRule : rule<create<ast::BlankLine>(
                             (assign<&ast::BlankLine::label>(ref<Name>) + Eol) |
                             ref<EOL> | (ref<WS> + Eol))> {};

  struct ArgumentLineRule
      : rule<many(ref<WS> +
                  append<&ast::ArgumentLine::expressions>(ref<Expression>)) +
             option(option(ref<WS>) +
                    assign<&ast::ArgumentLine::comment>(ref<COMMENT>))> {};

  // A continuation row holds an expression or a comment: a row that names an
  // opcode or `ERASE` opens a line, and a row of blanks is a `BlankLine`.
  struct ContinuationLine
      : rule<!(ref<WS> + (Opcode | kw<"ERASE">)) + ref<WS> +
             ((some(append<&ast::ArgumentLine::expressions>(ref<Expression>),
                    ref<WS>) +
               option(option(ref<WS>) +
                      assign<&ast::ArgumentLine::comment>(ref<COMMENT>)))  //
              | assign<&ast::ArgumentLine::comment>(ref<COMMENT>))> {};

  // `instruction_line: label? ws opcodes (eol comment_line)? argument (eol
  // argument)* eol` -- an instruction can span several physical lines, one
  // `ArgumentLine` per continuation.
  struct InstructionLine
      : rule<option(assign<&ast::InstructionLine::label>(ref<Name>)) + ref<WS> +
             assign<&ast::InstructionLine::opcode>(Opcode) +
             option(ref<WS> + assign<&ast::InstructionLine::opcode2>(Opcode)) +
             option(Eol + assign<&ast::InstructionLine::midComment>(
                              ref<CommentLine>)) +
             append<&ast::InstructionLine::arguments>(ref<ArgumentLineRule>) +
             many(Eol + append<&ast::InstructionLine::arguments>(
                            ref<ContinuationLine>)) +
             Eol> {};

  struct EraseLine
      : rule<option(assign<&ast::EraseLine::variable>(ref<Variable>)) +
             ref<WS> + kw<"ERASE"> +
             many(option(ref<WS>) +
                  append<&ast::EraseLine::expressions>(ref<Expression>)) +
             option(option(ref<WS>) +
                    assign<&ast::EraseLine::comment>(ref<COMMENT>)) +
             Eol> {};

  struct AssignmentLine
      : rule<assign<&ast::AssignmentLine::variable>(ref<Variable>) +
             option(ref<WS>) +
             (lit<"="> | kw<"EQUALS">)+many(
                 option(ref<WS>) +
                 append<&ast::AssignmentLine::expressions>(ref<Expression>)) +
             option(option(ref<WS>) +
                    assign<&ast::AssignmentLine::comment>(ref<COMMENT>)) +
             Eol> {};

  static constexpr auto Line = ref<CommentLine> | ref<SourceInclude> |
                               ref<BlankLineRule> | ref<InstructionLine> |
                               ref<EraseLine> | ref<AssignmentLine>;

  struct Prog : rule<many(append<&ast::Document::lines>(Line))> {};

  using entry = Prog;
};

}  // namespace agc
