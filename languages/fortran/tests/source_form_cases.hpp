#pragma once
#include <string_view>
namespace fortran_source {
struct Case {
  std::string_view id, source, diagnostic;
};
inline constexpr Case cases[] = {
    {"amp_at_file_start", "&\nprogram p\nend program p\n", "parse"},
    {"amp_after_blank_line", "\n&\nprogram p\nend program p\n", "parse"},
    {"comment_amp_inert",
     "! literal & in comment\nprogram p\n! &\nend program p\n", ""},
    {"unlabelled_continue_end",
     "program p\ninteger i\ndo i=1,2\ncontinue\nend program p\n",
     "fortran.do-end"},
    {"wrong_terminal_label",
     "program p\ninteger i\ndo 10 i=1,2\n20 continue\nend program p\n",
     "fortran.do-end"},
    {"lines", "program p\ninteger x\nx=1\nprint *,x\nend program p\n", ""},
    {"semicolons", "program p;integer x;x=1;print *,x;end program p\n", ""},
    {"expression_continuation",
     "program p\ninteger x\nx=1+ & ! tail comment\n! between lines\n\n  2\nend "
     "program p\n",
     ""},
    {"token_continuation",
     "pro&\n&gram P\ninte&\n&ger :: x\nx=2*&\n&*3\nend pro&\n&gram p\n", ""},
    {"character_continuation",
     "program p\ncharacter(4) x\nx='Ab&\n! commentary outside the continued "
     "character context\n&Cd'\nend program p\n",
     ""},
    {"literal_punctuation",
     "program p\ncharacter(20) x\nx='literal ! & ;'\nend program p\n", ""},
    {"blank_comment_lines",
     "! before\n\nprogram p\n! body\n\nend program p ! final comment", ""},
    {"same_line_internal",
     "program p;call s();contains;subroutine s();end subroutine s;end program "
     "p\n",
     ""},
    {"unit_names",
     "module MiXeD\ncontains\nreal function F(x) result(y)\nreal x\ny=x\nend "
     "function f\nsubroutine S\nend subroutine s\nend module mixed\nblock data "
     "B\ninteger i\ncommon /c/i\ndata i/1/\nend block data b\n",
     ""},
    {"construct_names",
     "program p\ninteger i,x\nouter: do i=1,2\ntest: if(i>0) then\nx=1\nelse "
     "if(i==0) then test\nx=2\nelse test\nx=3\nend if TEST\npick: select "
     "case(i)\ncase(1) pick\nx=4\ncase default PICK\nx=5\nend select pick\nend "
     "do OUTER\nend program p\n",
     ""},
    {"type_interface_names",
     "module M\ntype :: T\ninteger x\nend type t\ninterface Gen\nsubroutine "
     "s(x)\ninteger x\nend subroutine S\nend interface gen\nend module m\n",
     ""},
    {"bare_end", "subroutine s\nend\n", ""},
    {"EOF_without_newline", "program p\nend program p", ""},
    {"merged_statements", "program p integer x\nx=1\nend program p\n", "parse"},
    {"missing_continuation", "program p\ninteger x\nx=1+\n2\nend program p\n",
     "parse"},
    {"uncontinued_header", "program\np\nend program p\n", "parse"},
    {"missing_token_amp", "program p\ninte&\nger :: x\nend program p\n",
     "parse"},
    {"missing_character_amp",
     "program p\ncharacter(4) x\nx='Ab&\nCd'\nend program p\n", "parse"},
    {"character_trailing_comment",
     "program p\ncharacter(4) x\nx='Ab& ! not permitted here\n&Cd'\nend "
     "program p\n",
     "parse"},
    {"amp_only_line", "program p\ninteger x\nx=1+ &\n&\n2\nend program p\n",
     "parse"},
    {"dangling_continuation", "program p\nend program p &\n", "parse"},
    {"unexpected_leading_amp",
     "program p\ninteger x\nx=1\n& +2\nend program p\n", "parse"},
    {"leading_semicolon_2003", "program p\n;integer x\nend program p\n",
     "parse"},
    {"unit_name_mismatch", "program p\nend program q\n", "fortran.end-name"},
    {"bare_end_name", "program p\nend p\n", "parse"},
    {"unnamed_program_end_name", "integer x\nend program p\n",
     "fortran.end-name"},
    {"named_if_end_missing",
     "program p\na: if(.true.) then\nend if\nend program p\n",
     "fortran.construct-name"},
    {"named_if_end_wrong",
     "program p\na: if(.true.) then\nend if b\nend program p\n",
     "fortran.construct-name"},
    {"if_branch_name_wrong",
     "program p\na: if(.true.) then\nelse b\nend if a\nend program p\n",
     "fortran.construct-name"},
    {"named_do_end_missing",
     "program p\ninteger i\na: do i=1,2\nend do\nend program p\n",
     "fortran.construct-name"},
    {"named_select_case_wrong",
     "program p\ninteger i\na: select case(i)\ncase default b\nend select "
     "a\nend program p\n",
     "fortran.construct-name"},
    {"type_end_name_wrong",
     "module m\ntype :: t\ninteger x\nend type u\nend module m\n",
     "fortran.end-name"},
    {"interface_end_name_wrong",
     "module m\ninterface g\nsubroutine s\nend subroutine s\nend interface "
     "h\nend module m\n",
     "fortran.end-name"},
    {"internal_bare_end",
     "program p\ncontains\nsubroutine s\nend\nend program p\n",
     "fortran.end-kind"},
};
}  // namespace fortran_source
