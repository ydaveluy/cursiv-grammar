// The HyperTalk language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "hypertalk/ast.hpp"

namespace hypertalk {

inline constexpr bool ci_eq(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    char ca = a[i];
    char cb = b[i];
    if (ca >= 'A' && ca <= 'Z') ca = static_cast<char>(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = static_cast<char>(cb - 'A' + 'a');
    if (ca != cb) return false;
  }
  return true;
}

// Each of these rules matches exactly one word, so its matched text is that
// word alone -- safe ground for a case-insensitive lookup table.
inline constexpr auto ordinal_of = [](std::string_view t) -> ast::Ordinal {
  using O = ast::Ordinal;
  if (ci_eq(t, "first")) return O::First;
  if (ci_eq(t, "second")) return O::Second;
  if (ci_eq(t, "third")) return O::Third;
  if (ci_eq(t, "fourth")) return O::Fourth;
  if (ci_eq(t, "fifth")) return O::Fifth;
  if (ci_eq(t, "sixth")) return O::Sixth;
  if (ci_eq(t, "seventh")) return O::Seventh;
  if (ci_eq(t, "eighth")) return O::Eighth;
  if (ci_eq(t, "ninth")) return O::Ninth;
  if (ci_eq(t, "tenth")) return O::Tenth;
  if (ci_eq(t, "last")) return O::Last;
  if (ci_eq(t, "any")) return O::Any;
  return O::Mid;  // "mid" or "middle"
};

inline constexpr auto length_of = [](std::string_view t) -> ast::Length {
  using L = ast::Length;
  if (ci_eq(t, "short")) return L::Short;
  if (ci_eq(t, "english")) return L::English;
  if (ci_eq(t, "long")) return L::Long;
  return L::Abbreviated;  // "abbreviated" / "abbrev" / "abbr"
};

inline constexpr auto chunk_kind_of = [](std::string_view t) -> ast::ChunkKind {
  using K = ast::ChunkKind;
  const char c0 = t.empty() ? '\0' : t.front();
  if (c0 == 'w' || c0 == 'W') return K::Word;
  if (c0 == 'i' || c0 == 'I') return K::Item;
  if (c0 == 'l' || c0 == 'L') return K::Line;
  return K::Character;
};

// The words `constant`, `modifierKey`, `mouseState`, `knownType` and
// `findType` denote -- distinguished by full comparison since a few share a
// leading letter (`comma`/`colon`/`commandkey`/`cmdkey`).
inline constexpr auto named_lit_of =
    [](std::string_view t) -> ast::NamedLitKind {
  using K = ast::NamedLitKind;
  if (ci_eq(t, "empty")) return K::Empty;
  if (ci_eq(t, "true")) return K::True;
  if (ci_eq(t, "false")) return K::False;
  if (ci_eq(t, "pi")) return K::Pi;
  if (ci_eq(t, "quote")) return K::Quote;
  if (ci_eq(t, "return")) return K::ReturnChar;
  if (ci_eq(t, "space")) return K::Space;
  if (ci_eq(t, "tab")) return K::Tab;
  if (ci_eq(t, "formfeed")) return K::Formfeed;
  if (ci_eq(t, "linefeed")) return K::Linefeed;
  if (ci_eq(t, "comma")) return K::Comma;
  if (ci_eq(t, "colon")) return K::Colon;
  if (ci_eq(t, "zero")) return K::Zero;
  if (ci_eq(t, "one")) return K::One;
  if (ci_eq(t, "two")) return K::Two;
  if (ci_eq(t, "three")) return K::Three;
  if (ci_eq(t, "four")) return K::Four;
  if (ci_eq(t, "five")) return K::Five;
  if (ci_eq(t, "six")) return K::Six;
  if (ci_eq(t, "seven")) return K::Seven;
  if (ci_eq(t, "eight")) return K::Eight;
  if (ci_eq(t, "nine")) return K::Nine;
  if (ci_eq(t, "ten")) return K::Ten;
  if (ci_eq(t, "commandkey") || ci_eq(t, "cmdkey")) return K::CommandKey;
  if (ci_eq(t, "optionkey")) return K::OptionKey;
  if (ci_eq(t, "shiftkey")) return K::ShiftKey;
  if (ci_eq(t, "up")) return K::MouseUp;
  if (ci_eq(t, "down")) return K::MouseDown;
  if (ci_eq(t, "number")) return K::NumberType;
  if (ci_eq(t, "integer")) return K::IntegerType;
  if (ci_eq(t, "point")) return K::PointType;
  if (ci_eq(t, "rect") || ci_eq(t, "rectangle")) return K::RectType;
  if (ci_eq(t, "date")) return K::DateType;
  if (ci_eq(t, "word")) return K::FindWord;
  if (ci_eq(t, "chars")) return K::FindChars;
  if (ci_eq(t, "whole")) return K::FindWhole;
  if (ci_eq(t, "string")) return K::FindString;
  return K::LogicalType;  // "logical" / "boolean" / "bool"
};

inline constexpr auto unquote_ht = [](std::string_view t) {
  return t.substr(1, t.size() - 2);
};

struct Hypertalk : cursiv::GrammarSpec {
  static constexpr auto WsBody = some(cr<R"( \t)">);
  static constexpr auto CommentBody = lit<"--"> + many(cr<R"(^\r\n)">);
  struct WS : terminal<WsBody> {};
  struct COMMENT : terminal<CommentBody> {};
  // `('|' | '¬') ws? comment? ws? newline`, entirely elided: a
  // HyperTalk line continuation.
  struct BREAK
      : terminal<(lit<"|"> | lit<"¬">)+option(WsBody) + option(CommentBody) +
                 option(WsBody) + (lit<"\r\n"> | lit<"\n"> | lit<"\r">)> {};
  struct NEWLINE : terminal<some(cr<R"(\r\n)">)> {};

  struct ID : terminal<cr<"a-zA-Z"> + many(w)> {};

  struct STRING_LITERAL : terminal<as<unquote_ht>(
                              lit<"\""> + many(cr<R"(^"\r\n)">) + lit<"\"">)> {
  };
  struct NUMBER_LITERAL
      : terminal<as<double>((some(d) + option(lit<"."> + option(some(d)))) |
                            (lit<"."> + some(d)))> {};

  static constexpr auto Of = ikw<"of", "from", "in">;
  static constexpr auto CardKw = ikw<"card", "cd">;
  static constexpr auto CardsKw = ikw<"cards", "cds">;
  static constexpr auto BackgroundKw =
      ikw<"background", "backgrounds", "bkgnd", "bkgnds", "bg", "bgs">;
  static constexpr auto ButtonKw = ikw<"button", "buttons", "btn", "btns">;
  static constexpr auto FieldKw = ikw<"field", "fields", "fld", "flds">;
  static constexpr auto CharacterKw =
      ikw<"character", "characters", "char", "chars">;
  static constexpr auto WordKw = ikw<"word", "words">;
  static constexpr auto LineKw = ikw<"line", "lines">;
  static constexpr auto ItemKw = ikw<"item", "items">;
  static constexpr auto SecondsKw = ikw<"seconds", "secs", "second", "sec">;

  static constexpr auto CommandNameKw =
      ikw<"answer", "ask", "put", "get", "set", "send", "wait", "sort", "go",
          "enable", "disable", "read", "write", "hide", "show", "add",
          "subtract", "multiply", "divide", "choose", "click", "drag", "type",
          "lock", "unlock", "pass", "domenu", "visual", "reset", "create",
          "delete", "play", "dial", "beep", "open", "close", "select", "find",
          "import", "export">;

  // ---- Forward declarations: the expression/part hierarchy is mutually
  // recursive. ---------------------------------------------------------
  struct Expression;
  struct Factor;
  struct Statement;

  struct OrdinalWord
      : rule<as<ordinal_of>(ikw<"first", "second", "third", "fourth", "fifth",
                                "sixth", "seventh", "eighth", "ninth", "tenth",
                                "mid", "middle", "last", "any">)> {};

  struct LengthWord
      : rule<as<length_of>(
            ikw<"english", "long", "abbreviated", "abbrev", "abbr", "short">)> {
  };

  struct ChunkKindWord
      : rule<as<chunk_kind_of>(CharacterKw | WordKw | ItemKw | LineKw)> {};

  struct NamedLitWord
      : rule<as<named_lit_of>(
            ikw<"empty", "true", "false", "pi", "quote", "return", "space",
                "tab", "formfeed", "linefeed", "comma", "colon", "zero", "one",
                "two", "three", "four", "five", "six", "seven", "eight", "nine",
                "ten", "commandkey", "cmdkey", "optionkey", "shiftkey", "up",
                "down", "number", "integer", "point", "rect", "rectangle",
                "date", "logical", "boolean", "bool", "word", "chars", "whole",
                "string">)> {};

  struct HandlerName : rule<ref<ID> | CommandNameKw> {};

  // ---- Literals ---------------------------------------------------------

  struct NamedLit : rule<assign<&ast::NamedLit::kind>(ref<NamedLitWord>)> {};
  struct FindFormWord
      : rule<as<named_lit_of>(ikw<"word", "chars", "whole", "string">)> {};
  struct FindForm : rule<assign<&ast::NamedLit::kind>(ref<FindFormWord>)> {};
  struct StringLit : rule<assign<&ast::StringLit::value>(ref<STRING_LITERAL>)> {
  };
  struct NumberLit : rule<assign<&ast::NumberLit::value>(ref<NUMBER_LITERAL>)> {
  };
  static constexpr auto LiteralExpr =
      ref<StringLit> | ref<NumberLit> | ref<NamedLit>;

  // ---- Chunk expressions --------------------------------------------

  struct ChunkItem
      : rule<(option(ikw<"the">) +
              assign<&ast::ChunkItem::ordinal>(ref<OrdinalWord>) +
              assign<&ast::ChunkItem::kind>(ref<ChunkKindWord>) + Of)  //
             | (assign<&ast::ChunkItem::kind>(ref<ChunkKindWord>) +
                assign<&ast::ChunkItem::start>(ref<Expression>) +
                option(ikw<"to"> +
                       assign<&ast::ChunkItem::end>(ref<Expression>)) +
                Of)> {};

  // ---- Properties, menus -------------------------------------------

  static constexpr auto PropertyKw =
      ikw<"marked", "selectedtext", "selectedchunk", "selectedfield",
          "selectedline", "number", "id", "rect", "rectangle", "bottom", "left",
          "right", "top", "center", "scroll", "script", "pattern">;
  struct PropertyName : rule<ref<ID> | PropertyKw> {};
  static constexpr auto PropertyLength =
      assign<&ast::PropertyRef::length>(ref<LengthWord>);
  static constexpr auto PropertyOwner =
      Of + assign<&ast::PropertyRef::ofTarget>(ref<Factor>);

  struct Property : rule<option(ikw<"the">) + option(PropertyLength) +
                         assign<&ast::PropertyRef::name>(ref<PropertyName>) +
                         option(PropertyOwner)> {};
  // In an expression, an identifier alone is a variable, not a property.
  struct PropertyFactor
      : rule<(((ikw<"the"> + option(PropertyLength)) | PropertyLength) +
              assign<&ast::PropertyRef::name>(ref<PropertyName>) +
              option(PropertyOwner))  //
             | (assign<&ast::PropertyRef::name>(PropertyKw) +
                option(PropertyOwner))  //
             | (assign<&ast::PropertyRef::name>(ref<ID>) + PropertyOwner)> {};

  struct Menu
      : rule<(ikw<"menu"> + assign<&ast::MenuRef::nameExpr>(ref<Factor>))  //
             |
             (option(ikw<"the">) +
              assign<&ast::MenuRef::ordinal>(ref<OrdinalWord>) + ikw<"menu">)> {
  };

  struct MenuItem
      : rule<(ikw<"menuitem"> +
              assign<&ast::MenuItemRef::nameExpr>(ref<Factor>) + Of +
              assign<&ast::MenuItemRef::menu>(ref<Menu>))  //
             | (option(ikw<"the">) +
                assign<&ast::MenuItemRef::ordinal>(ref<OrdinalWord>) +
                ikw<"menuitem"> + Of +
                assign<&ast::MenuItemRef::menu>(ref<Menu>))> {};

  // ---- Parts ----------------------------------------------------------

  static constexpr auto PositionRef =
      as<ast::Position::Next>(option(ikw<"the">) + ikw<"next">) |
      as<ast::Position::Prev>(option(ikw<"the">) + ikw<"prev", "previous">) |
      as<ast::Position::This>(ikw<"this">);

  struct StackPart : rule<create<ast::StackPartRef>(
                         (option(ikw<"this">) + ikw<"stack">)  //
                         | (ikw<"stack"> + assign<&ast::StackPartRef::nameExpr>(
                                               ref<Factor>)))> {};

  struct BkgndPart
      : rule<((BackgroundKw + flag<&ast::BkgndPartRef::byId>(ikw<"id">) +
               assign<&ast::BkgndPartRef::expr>(ref<Factor>))  //
              | (BackgroundKw +
                 option(assign<&ast::BkgndPartRef::expr>(ref<Factor>)))  //
              | (option(ikw<"the">) +
                 assign<&ast::BkgndPartRef::ordinal>(ref<OrdinalWord>) +
                 BackgroundKw)  //
              | (option(assign<&ast::BkgndPartRef::position>(PositionRef)) +
                 BackgroundKw)) +
             option(Of + assign<&ast::BkgndPartRef::ofStack>(ref<StackPart>))> {
  };

  struct CardPart
      : rule<((CardKw + flag<&ast::CardPartRef::byId>(ikw<"id">) +
               assign<&ast::CardPartRef::expr>(ref<Factor>))  //
              | (option(assign<&ast::CardPartRef::position>(PositionRef)) +
                 CardKw +
                 option(assign<&ast::CardPartRef::expr>(ref<Factor>)))  //
              |
              (option(ikw<"the">) +
               assign<&ast::CardPartRef::ordinal>(ref<OrdinalWord>) + CardKw)) +
             option(Of + (assign<&ast::CardPartRef::ofBkgnd>(ref<BkgndPart>) |
                          assign<&ast::CardPartRef::ofStackDirect>(
                              ref<StackPart>)))> {};

  template <class Part, auto Kind>
  static constexpr auto ControlPart =
      ((Kind + option(flag<&Part::byId>(ikw<"id">)) +
        assign<&Part::expr>(ref<Factor>)) |
       (option(ikw<"the">) + assign<&Part::ordinal>(ref<OrdinalWord>) + Kind)) +
      option(Of + assign<&Part::ofCard>(ref<CardPart>));

  struct ButtonPart
      : rule<ControlPart<ast::ButtonPartRef,
                         option(CardKw | flag<&ast::ButtonPartRef::background>(
                                             BackgroundKw)) +
                             ButtonKw>> {};
  struct FieldPart
      : rule<ControlPart<ast::FieldPartRef,
                         option(flag<&ast::FieldPartRef::card>(CardKw) |
                                BackgroundKw) +
                             FieldKw>> {};

  struct WindowKindWord
      : rule<((CardKw | ikw<"tool", "pattern">)+ikw<"window">) |
             (ikw<"message", "variable"> + ikw<"watcher">)> {};

  struct WindowPart
      : rule<(option(ikw<"the">) +
              assign<&ast::WindowPartRef::kind>(ref<WindowKindWord>)) |
             (ikw<"window"> +
              option(flag<&ast::WindowPartRef::byId>(ikw<"id">)) +
              assign<&ast::WindowPartRef::expr>(ref<Expression>))> {};

  struct MessagePart : rule<create<ast::MessageBoxRef>(
                           option(ikw<"the">) + ikw<"message", "msg"> +
                           option(ikw<"box", "window">))> {};

  struct Part : rule<ref<MessagePart>  //
                     | (CardKw + ikw<"part"> +
                        assign<&ast::GenericPartRef::index>(ref<Factor>))  //
                     | (flag<&ast::GenericPartRef::background>(BackgroundKw) +
                        ikw<"part"> +
                        assign<&ast::GenericPartRef::index>(ref<Factor>))  //
                     | create<ast::MeRef>(ikw<"me">)                       //
                     | ref<ButtonPart>                                     //
                     | ref<FieldPart>                                      //
                     | ref<BkgndPart>                                      //
                     | ref<CardPart>                                       //
                     | ref<StackPart>                                      //
                     | ref<WindowPart>> {};

  struct ContainerBase : rule<assign<&ast::NameRef::name>(ref<ID>)  //
                              | create<ast::SelectionRef>(option(ikw<"the">) +
                                                          ikw<"selection">)  //
                              | create<ast::TargetRef>(ikw<"target">)        //
                              | ref<PropertyFactor>                          //
                              | ref<Menu>                                    //
                              | ref<MenuItem>                                //
                              | ref<Part>> {};

  // ---- Factor, unary, and the operator ladder ------------------------

  struct ToolExpr
      : rule<assign<&ast::ToolExpr::kind>(
                 as<ast::ToolKind::Polygon>(option(ikw<"reg", "regular">) +
                                            ikw<"poly", "polygon">) |
                 as<ast::ToolKind::Rect>(option(ikw<"round">) +
                                         ikw<"rect", "rectangle">) |
                 as<ast::ToolKind::Spray>(ikw<"spray"> + option(ikw<"can">)) |
                 as<ast::ToolKind::Text>(ikw<"text">) |
                 as<ast::ToolKind::Select>(ikw<"select">) |
                 as<ast::ToolKind::Field>(FieldKw) |
                 as<ast::ToolKind::Button>(ButtonKw) |
                 as<ast::ToolKind::Line>(ikw<"line">))  //
             | assign<&ast::ToolExpr::expr>(ref<Expression>)> {};

  static constexpr auto EffectWord =
      as<ast::EffectKind::BarnDoorOpen>(ikw<"barn"> + ikw<"door"> +
                                        ikw<"open">) |
      as<ast::EffectKind::BarnDoorClose>(ikw<"barn"> + ikw<"door"> +
                                         ikw<"close">) |
      as<ast::EffectKind::Dissolve>(ikw<"dissolve">) |
      as<ast::EffectKind::Checkerboard>(ikw<"checkerboard">) |
      as<ast::EffectKind::IrisOpen>(ikw<"iris"> + ikw<"open">) |
      as<ast::EffectKind::IrisClose>(ikw<"iris"> + ikw<"close">) |
      as<ast::EffectKind::Plain>(ikw<"plain">) |
      as<ast::EffectKind::PushUp>(ikw<"push"> + ikw<"up">) |
      as<ast::EffectKind::PushDown>(ikw<"push"> + ikw<"down">) |
      as<ast::EffectKind::PushLeft>(ikw<"push"> + ikw<"left">) |
      as<ast::EffectKind::PushRight>(ikw<"push"> + ikw<"right">) |
      as<ast::EffectKind::ScrollDown>(ikw<"scroll"> + ikw<"down">) |
      as<ast::EffectKind::ScrollUp>(ikw<"scroll"> + ikw<"up">) |
      as<ast::EffectKind::ScrollLeft>(ikw<"scroll"> + ikw<"left">) |
      as<ast::EffectKind::ScrollRight>(ikw<"scroll"> + ikw<"right">) |
      as<ast::EffectKind::ShrinkToTop>(ikw<"shrink"> + ikw<"to"> + ikw<"top">) |
      as<ast::EffectKind::ShrinkToCenter>(ikw<"shrink"> + ikw<"to"> +
                                          ikw<"center">) |
      as<ast::EffectKind::ShrinkToBottom>(ikw<"shrink"> + ikw<"to"> +
                                          ikw<"bottom">) |
      as<ast::EffectKind::StretchFromTop>(ikw<"stretch"> + ikw<"from"> +
                                          ikw<"top">) |
      as<ast::EffectKind::StretchFromCenter>(ikw<"stretch"> + ikw<"from"> +
                                             ikw<"center">) |
      as<ast::EffectKind::StretchFromBottom>(ikw<"stretch"> + ikw<"from"> +
                                             ikw<"bottom">) |
      as<ast::EffectKind::VenetianBlinds>(ikw<"venetian"> + ikw<"blinds">) |
      as<ast::EffectKind::WipeUp>(ikw<"wipe"> + ikw<"up">) |
      as<ast::EffectKind::WipeDown>(ikw<"wipe"> + ikw<"down">) |
      as<ast::EffectKind::WipeLeft>(ikw<"wipe"> + ikw<"left">) |
      as<ast::EffectKind::WipeRight>(ikw<"wipe"> + ikw<"right">) |
      as<ast::EffectKind::ZoomIn>(ikw<"zoom"> + ikw<"in">) |
      as<ast::EffectKind::ZoomOut>(ikw<"zoom"> + ikw<"out">) |
      as<ast::EffectKind::ZoomOpen>(ikw<"zoom"> + ikw<"open">) |
      as<ast::EffectKind::ZoomClose>(ikw<"zoom"> + ikw<"close">);

  static constexpr auto SpeedWord =
      as<ast::SpeedKind::VeryFast>(ikw<"very"> + ikw<"fast">) |
      as<ast::SpeedKind::VerySlow>(ikw<"very"> + ikw<"slow", "slowly">) |
      as<ast::SpeedKind::Fast>(ikw<"fast">) |
      as<ast::SpeedKind::Slow>(ikw<"slow", "slowly">);

  static constexpr auto ImageWord =
      as<ast::ImageKind::Black>(ikw<"black">) |
      as<ast::ImageKind::Card>(CardKw) |
      as<ast::ImageKind::Gray>(ikw<"gray", "grey">) |
      as<ast::ImageKind::Inverse>(ikw<"inverse">) |
      as<ast::ImageKind::White>(ikw<"white">);

  struct EffectExpr
      : rule<option(ikw<"effect">) +
             assign<&ast::EffectExpr::effect>(EffectWord) +
             option(assign<&ast::EffectExpr::speed>(SpeedWord)) +
             option(ikw<"to"> + assign<&ast::EffectExpr::image>(ImageWord))> {};

  static constexpr auto ZeroArgFuncName =
      ikw<"mouseloc", "mouse", "result", "commandkey", "cmdkey", "shiftkey",
          "optionkey", "ticks"> |
      SecondsKw | (ref<LengthWord> + ikw<"time">) |
      (ref<LengthWord> + ikw<"date">) |
      ikw<"mouseclick", "tool", "date", "time"> |
      (ikw<"number"> + ikw<"of"> + option(CardKw) + ikw<"parts">) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw + ikw<"parts">) |
      (ikw<"number"> + ikw<"of"> + option(CardKw) + ButtonKw) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw + ButtonKw) |
      (ikw<"number"> + ikw<"of"> + CardKw + FieldKw) |
      (ikw<"number"> + ikw<"of"> + option(BackgroundKw) + FieldKw) |
      (ikw<"number"> + ikw<"of"> + CardsKw) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw) |
      (ikw<"number"> + ikw<"of"> + ikw<"marked"> + CardsKw) |
      (ikw<"number"> + ikw<"of"> + ikw<"menus">) |
      (ikw<"number"> + ikw<"of"> + ikw<"windows">) |
      ikw<"menus", "diskspace", "params", "paramcount", "target", "speech",
          "voices", "windows", "stacks">;
  struct ZeroArgFunc : rule<ZeroArgFuncName> {};

  static constexpr auto SingleArgFuncWords =
      ikw<"average", "min", "max", "sum"> |
      (ikw<"number"> + ikw<"of"> + option(CardKw) + ikw<"parts">) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw + ikw<"parts">) |
      (ikw<"number"> + ikw<"of"> + option(CardKw) + ButtonKw) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw + ButtonKw) |
      (ikw<"number"> + ikw<"of"> + CardKw + FieldKw) |
      (ikw<"number"> + ikw<"of"> + option(BackgroundKw) + FieldKw) |
      (ikw<"number"> + ikw<"of"> + CardsKw) |
      (ikw<"number"> + ikw<"of"> + BackgroundKw) |
      (ikw<"number"> + ikw<"of"> + ikw<"marked"> + CardsKw) |
      (ikw<"number"> + ikw<"of"> + CharacterKw) |
      (ikw<"number"> + ikw<"of"> + WordKw) |
      (ikw<"number"> + ikw<"of"> + ItemKw) |
      (ikw<"number"> + ikw<"of"> + LineKw) |
      (ikw<"number"> + ikw<"of"> + ikw<"menuitems">) |
      ikw<"random", "sqrt", "trunc", "sin", "cos", "tan", "atan", "exp1",
          "exp2", "exp", "ln1", "ln", "log2", "abs", "chartonum", "numtochar",
          "value", "length", "diskspace", "param">;
  // `the number of <singular object>` is the property; only the counting
  // forms spelled out above are the function.
  static constexpr auto SingleArgFuncName = SingleArgFuncWords | ikw<"number">;
  struct SingleArgOfFunc : rule<SingleArgFuncWords> {};

  struct MultiArgFunc
      : rule<SingleArgFuncName | ikw<"annuity", "compound", "offset">> {};

  struct BuiltinFunc
      : rule<(ikw<"the"> + assign<&ast::FuncCall::name>(ref<ZeroArgFunc>))  //
             | (assign<&ast::FuncCall::name>(ikw<"date", "time">) + lit<"("> +
                lit<")">)  //
             | (option(ikw<"the">) +
                assign<&ast::FuncCall::name>(ref<SingleArgOfFunc>) + Of +
                assign<&ast::FuncCall::ofTarget>(ref<Factor>))  //
             | (assign<&ast::FuncCall::name>(ref<MultiArgFunc>) + lit<"("> +
                many(append<&ast::FuncCall::args>(ref<Expression>), lit<",">) +
                lit<")">)> {};

  struct FunctionCall
      : rule<ref<BuiltinFunc>  //
             | (assign<&ast::FuncCall::name>(ref<ID>) + lit<"("> +
                many(append<&ast::FuncCall::args>(ref<Expression>), lit<",">) +
                lit<")">)> {};

  struct ChunkFreeFactor : rule<LiteralExpr                                //
                                | (lit<"("> + ref<Expression> + lit<")">)  //
                                | ref<EffectExpr>                          //
                                | ref<FunctionCall>                        //
                                | ref<ContainerBase>> {};

  struct Factor
      : rule<(some(append<&ast::ChunkExpr::items>(ref<ChunkItem>)) +
              assign<&ast::ChunkExpr::target>(ref<ChunkFreeFactor>))  //
             | ref<ChunkFreeFactor>> {};

  struct UnaryExpr
      : rule<(assign<&ast::UnaryExpr::op>(
                  as<ast::UnOp::ThereIsNot>(
                      ikw<"there"> + ikw<"is"> +
                      (ikw<"no"> | (ikw<"not"> + ikw<"a", "an">))) |
                  as<ast::UnOp::ThereIsA>(ikw<"there"> + ikw<"is"> +
                                          ikw<"a", "an">) |
                  as<ast::UnOp::LogicalNot>(ikw<"not">) |
                  as<ast::UnOp::Negate>(lit<"-">)) +
              assign<&ast::UnaryExpr::operand>(ref<UnaryExpr>))  //
             | ref<Factor>> {};

  struct OpGe : terminal<as<ast::BinOp::GreaterEq>(lit<">="> | lit<"≥">)> {};
  struct OpLe : terminal<as<ast::BinOp::LessEq>(lit<"<="> | lit<"≤">)> {};

  // `is`/`is not` open both the relational family below (is a/an, is
  // within, is in) and the equality family below that (is, is not); an
  // infix<> level rides the token its operators open on, so the two
  // families need their own copy of each word to sit at two levels.
  struct IsRelWord : terminal<ikw<"is">> {};
  struct IsEqWord : terminal<ikw<"is">> {};

  struct OpNotEqual : terminal<as<ast::BinOp::NotEqual>(lit<"<>"> | lit<"≠">)> {
  };

  static constexpr auto RelOps =
      as<ast::BinOp::IsNotWithin>(ref<IsRelWord> + ikw<"not"> + ikw<"within">) |
      as<ast::BinOp::IsWithin>(ref<IsRelWord> + ikw<"within">) |
      as<ast::BinOp::IsNotIn>(ref<IsRelWord> + ikw<"not"> + ikw<"in">) |
      as<ast::BinOp::IsIn>(ref<IsRelWord> + ikw<"in">) |
      as<ast::BinOp::IsNotA>(ref<IsRelWord> + ikw<"not"> + ikw<"a", "an">) |
      as<ast::BinOp::IsA>(ref<IsRelWord> + ikw<"a", "an">) | ref<OpGe> |
      ref<OpLe> | as<ast::BinOp::Less>(lit<"<">) |
      as<ast::BinOp::Greater>(lit<">">) |
      as<ast::BinOp::Contains>(ikw<"contains">);
  static constexpr auto EqOps =
      as<ast::BinOp::Equal>(lit<"=">) | ref<OpNotEqual> |
      as<ast::BinOp::IsNotEqual>(ref<IsEqWord> + ikw<"not">) |
      as<ast::BinOp::IsEqual>(ref<IsEqWord>);

  struct Expression
      : infix<UnaryExpr, ast::BinaryExpr,
              levels(left(as<ast::BinOp::Exponent>(lit<"^">)),  //
                     left(as<ast::BinOp::Multiply>(lit<"*">) |
                          as<ast::BinOp::Divide>(lit<"/">) |
                          as<ast::BinOp::Modulo>(ikw<"mod">) |
                          as<ast::BinOp::IntegerDivide>(ikw<"div">)),  //
                     left(as<ast::BinOp::Add>(lit<"+">) |
                          as<ast::BinOp::Subtract>(lit<"-">)),  //
                     left(as<ast::BinOp::ConcatSpace>(lit<"&&">) |
                          as<ast::BinOp::Concat>(lit<"&">)),        //
                     left(RelOps),                                  //
                     left(EqOps),                                   //
                     left(as<ast::BinOp::LogicalAnd>(ikw<"and">)),  //
                     left(as<ast::BinOp::LogicalOr>(ikw<"or">)))> {};

  // ---- Statement-level helpers ---------------------------------------

  template <auto Ptr>
  static constexpr auto StatementListBody =
      some(append<Ptr>(ref<Statement>) + some(ref<NEWLINE>));

  template <auto Ptr>
  static constexpr auto ParamList = some(append<Ptr>(ref<ID>), lit<",">);

  struct MessageStatement
      : rule<assign<&ast::MessageStmt::name>(ref<ID>) +
             many(append<&ast::MessageStmt::args>(ref<Expression>), lit<",">)> {
  };

  struct GlobalStmt : rule<create<ast::GlobalStmt>(
                          ikw<"global"> + ParamList<&ast::GlobalStmt::names>)> {
  };

  struct ReturnStmt
      : rule<ikw<"return"> +
             option(assign<&ast::ReturnStmt::value>(ref<Expression>))> {};

  struct IfStatement
      : rule<ikw<"if"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
             ((option(ref<NEWLINE>) + ikw<"then"> +
               append<&ast::IfStmt::thenBody>(ref<Statement>) +
               option(ref<NEWLINE>) +
               option(flag<&ast::IfStmt::hasElse>(
                   (ikw<"else"> +
                    append<&ast::IfStmt::elseBody>(ref<Statement>) +
                    option(some(ref<NEWLINE>) + ikw<"end"> + ikw<"if">))  //
                   | (ikw<"else"> + some(ref<NEWLINE>) +
                      option(StatementListBody<&ast::IfStmt::elseBody>) +
                      ikw<"end"> + ikw<"if">))))  //
              | (option(ref<NEWLINE>) + ikw<"then"> + some(ref<NEWLINE>) +
                 option(StatementListBody<&ast::IfStmt::thenBody>) +
                 (flag<&ast::IfStmt::hasElse>(
                      (ikw<"else"> +
                       append<&ast::IfStmt::elseBody>(ref<Statement>) +
                       option(some(ref<NEWLINE>) + ikw<"end"> + ikw<"if">))  //
                      | (ikw<"else"> + some(ref<NEWLINE>) +
                         option(StatementListBody<&ast::IfStmt::elseBody>) +
                         ikw<"end"> + ikw<"if">))  //
                  | (ikw<"end"> + ikw<"if">))))> {};

  struct RepeatStatement
      : rule<ikw<"repeat"> +
             option((ikw<"until"> +
                     assign<&ast::RepeatStmt::cond>(ref<Expression>))  //
                    | (flag<&ast::RepeatStmt::isWhile>(ikw<"while">) +
                       assign<&ast::RepeatStmt::cond>(ref<Expression>))  //
                    |
                    (option(ikw<"for">) +
                     assign<&ast::RepeatStmt::count>(ref<Expression>) +
                     option(flag<&ast::RepeatStmt::hasTimes>(ikw<"times">)))  //
                    | (ikw<"with"> +
                       assign<&ast::RepeatStmt::loopVar>(ref<ID>) + lit<"="> +
                       assign<&ast::RepeatStmt::rangeStart>(ref<Expression>) +
                       option(flag<&ast::RepeatStmt::downTo>(ikw<"down">)) +
                       ikw<"to"> +
                       assign<&ast::RepeatStmt::rangeEnd>(ref<Expression>))  //
                    | ikw<"forever">) +
             some(ref<NEWLINE>) +
             option(StatementListBody<&ast::RepeatStmt::body>) + ikw<"end"> +
             ikw<"repeat">> {};

  // ---- Commands -------------------------------------------------------

  struct SimpleExprCmd
      : rule<(assign<&ast::SimpleExprCmd::verb>(
                  as<ast::CmdVerb::Delete>(ikw<"delete">) |
                  as<ast::CmdVerb::Get>(ikw<"get">) |
                  as<ast::CmdVerb::Visual>(ikw<"visual">)) +
              assign<&ast::SimpleExprCmd::operand>(ref<Expression>)) |
             (assign<&ast::SimpleExprCmd::verb>(
                  as<ast::CmdVerb::Do>(ikw<"do">)) +
              assign<&ast::SimpleExprCmd::operand>(ref<Expression>) +
              option(ikw<"as"> +
                     assign<&ast::SimpleExprCmd::language>(ref<Expression>))) |
             (assign<&ast::SimpleExprCmd::verb>(
                  as<ast::CmdVerb::Dial>(ikw<"dial">)) +
              assign<&ast::SimpleExprCmd::operand>(ref<Expression>) +
              option(ikw<"with"> +
                     flag<&ast::SimpleExprCmd::withModem>(ikw<"modem">) +
                     option(assign<&ast::SimpleExprCmd::modemCommands>(
                         ref<Expression>)))) |
             (assign<&ast::SimpleExprCmd::verb>(
                  as<ast::CmdVerb::Domenu>(ikw<"domenu">)) +
              assign<&ast::SimpleExprCmd::operand>(ref<Expression>) +
              option(lit<","> +
                     assign<&ast::SimpleExprCmd::menuName>(ref<Expression>)) +
              option(flag<&ast::SimpleExprCmd::withoutDialog>(ikw<"without"> +
                                                              ikw<"dialog">)) +
              option(ikw<"with"> + some(append<&ast::SimpleExprCmd::withKeys>(
                                            ref<Expression>),
                                        lit<",">)))> {};

  struct AddSubCmd
      : rule<(flag<&ast::AddSubCmd::isAdd>(ikw<"add">) +
              assign<&ast::AddSubCmd::amount>(ref<Expression>) + ikw<"to"> +
              assign<&ast::AddSubCmd::target>(ref<Expression>))  //
             | (ikw<"subtract"> +
                assign<&ast::AddSubCmd::amount>(ref<Expression>) + ikw<"from"> +
                assign<&ast::AddSubCmd::target>(ref<Expression>))> {};

  struct MulDivCmd
      : rule<(flag<&ast::MulDivCmd::isMultiply>(ikw<"multiply">) +
              assign<&ast::MulDivCmd::target>(ref<Expression>) + ikw<"by"> +
              assign<&ast::MulDivCmd::amount>(ref<Expression>))  //
             |
             (ikw<"divide"> + assign<&ast::MulDivCmd::target>(ref<Expression>) +
              ikw<"by"> + assign<&ast::MulDivCmd::amount>(ref<Expression>))> {};

  struct EnableCmd : rule<(flag<&ast::EnableCmd::enable>(ikw<"enable">) +
                           assign<&ast::EnableCmd::target>(ref<Expression>))  //
                          | (ikw<"disable"> + assign<&ast::EnableCmd::target>(
                                                  ref<Expression>))> {};

  static constexpr auto LockTarget =
      as<ast::LockTarget::Screen>(ikw<"screen">) |
      as<ast::LockTarget::Messages>(ikw<"messages">) |
      as<ast::LockTarget::Recent>(ikw<"recent">) |
      as<ast::LockTarget::ErrorDialogs>(ikw<"error"> + ikw<"dialogs">);
  struct ScreenLockCmd
      : rule<(flag<&ast::ScreenLockCmd::lock>(ikw<"lock">) |
              ikw<"unlock">)+assign<&ast::ScreenLockCmd::target>(LockTarget) +
             option(
                 ikw<"with"> + option(ikw<"visual">) +
                 assign<&ast::ScreenLockCmd::visualEffect>(ref<Expression>))> {
  };

  struct AnswerCmd
      : rule<ikw<"answer"> +
             (((flag<&ast::AnswerCmd::file>(ikw<"file">) |
                flag<&ast::AnswerCmd::program>(ikw<"program">)) +
               assign<&ast::AnswerCmd::prompt>(ref<Expression>) +
               option(ikw<"of"> + ikw<"type"> +
                      assign<&ast::AnswerCmd::type>(ref<Expression>))) |
              (assign<&ast::AnswerCmd::prompt>(ref<Expression>) +
               option(
                   ikw<"with"> + append<&ast::AnswerCmd::buttons>(ref<Factor>) +
                   option(ikw<"or"> +
                          append<&ast::AnswerCmd::buttons>(ref<Factor>) +
                          option(ikw<"or"> + append<&ast::AnswerCmd::buttons>(
                                                 ref<Factor>))))))> {};

  struct AskCmd
      : rule<ikw<"ask"> +
             option(flag<&ast::AskCmd::file>(ikw<"file">) |
                    (flag<&ast::AskCmd::password>(ikw<"password">) +
                     option(flag<&ast::AskCmd::clear>(ikw<"clear">)))) +
             assign<&ast::AskCmd::prompt>(ref<Expression>) +
             option(ikw<"with"> +
                    assign<&ast::AskCmd::defaultAnswer>(ref<Expression>))> {};

  struct BeepCmd : rule<ikw<"beep"> +
                        option(assign<&ast::BeepCmd::count>(ref<Expression>))> {
  };

  struct ChooseCmd
      : rule<ikw<"choose"> +
             ((assign<&ast::ChooseCmd::tool>(ref<ToolExpr>) +
               option(ikw<"tool">))  //
              | (ikw<"tool"> + assign<&ast::ChooseCmd::tool>(ref<ToolExpr>)))> {
  };

  struct ClickCmd
      : rule<ikw<"click"> + ikw<"at"> +
             some(append<&ast::ClickCmd::at>(ref<Expression>), lit<",">) +
             option(ikw<"with"> +
                    some(append<&ast::ClickCmd::withKeys>(ref<Expression>),
                         lit<",">))> {};

  struct CloseFileCmd
      : rule<ikw<"close"> + ikw<"file"> +
             assign<&ast::CloseFileCmd::file>(ref<Expression>)> {};

  struct ConversionFormat
      : rule<assign<&ast::ConversionFormat::kind>(
                 as<ast::ConversionKind::Seconds>(SecondsKw) |
                 as<ast::ConversionKind::DateItems>(ikw<"dateitems">))  //
             |
             (option(assign<&ast::ConversionFormat::length>(ref<LengthWord>)) +
              assign<&ast::ConversionFormat::kind>(
                  as<ast::ConversionKind::Date>(ikw<"date">) |
                  as<ast::ConversionKind::Time>(ikw<"time">)))> {};
  struct Convertible
      : rule<append<&ast::Convertible::formats>(ref<ConversionFormat>) +
             option(ikw<"and"> + append<&ast::Convertible::formats>(
                                     ref<ConversionFormat>))> {};

  struct ConvertCmd
      : rule<ikw<"convert"> +
             assign<&ast::ConvertCmd::target>(ref<Expression>) +
             option(ikw<"from"> +
                    assign<&ast::ConvertCmd::fromFormat>(ref<Convertible>)) +
             ikw<"to"> + assign<&ast::ConvertCmd::toFormat>(ref<Convertible>)> {
  };

  struct CreateMenuCmd
      : rule<ikw<"create"> + ikw<"menu"> +
             assign<&ast::CreateMenuCmd::name>(ref<Expression>)> {};

  struct DragCmd
      : rule<ikw<"drag"> + ikw<"from"> +
             some(append<&ast::DragCmd::from>(ref<Expression>), lit<",">) +
             ikw<"to"> +
             some(append<&ast::DragCmd::to>(ref<Expression>), lit<",">) +
             option(ikw<"with"> +
                    some(append<&ast::DragCmd::withKeys>(ref<Expression>),
                         lit<",">))> {};

  struct EditScriptCmd
      : rule<ikw<"edit"> + option(ikw<"the">) + ikw<"script"> + Of +
             assign<&ast::EditScriptCmd::target>(ref<Expression>)> {};

  struct ExitCmd
      : rule<ikw<"exit"> + (ikw<"repeat">  //
                            | flag<&ast::ExitCmd::toHyperCard>(
                                  ikw<"to"> + ikw<"hypercard">)  //
                            | assign<&ast::ExitCmd::name>(ref<HandlerName>))> {
  };

  struct ExportPaintCmd
      : rule<ikw<"export"> + ikw<"paint"> + ikw<"to"> + ikw<"file"> +
             assign<&ast::ExportPaintCmd::file>(ref<Expression>)> {};

  static constexpr auto FindWhat = assign<&ast::FindCmd::what>(ref<Expression>);
  static constexpr auto MarkedCards =
      flag<&ast::FindCmd::markedCardsOnly>(ikw<"marked">) + CardsKw;
  struct FindCmd
      : rule<ikw<"find"> + option(assign<&ast::FindCmd::style>(ref<FindForm>)) +
             option(flag<&ast::FindCmd::international>(ikw<"international">)) +
             ((FindWhat + Of +
               ((assign<&ast::FindCmd::field>(ref<Expression>) +
                 option(Of + MarkedCards)) |
                MarkedCards)) |
              FindWhat)> {};

  struct GoDestination
      : rule<ref<Expression> |
             assign<&ast::CardPartRef::ordinal>(ref<OrdinalWord>) |
             assign<&ast::CardPartRef::position>(PositionRef)> {};

  struct GoCmd
      : rule<ikw<"go"> +
             ((flag<&ast::GoCmd::back>(ikw<"back">) +
               option(ikw<"with"> + ikw<"visual"> +
                      assign<&ast::GoCmd::visualEffect>(ref<Expression>)))  //
              | (option(ikw<"to">) +
                 assign<&ast::GoCmd::destination>(ref<GoDestination>) +
                 ((ikw<"with"> + ikw<"visual"> +
                   assign<&ast::GoCmd::visualEffect>(ref<Expression>))  //
                  | option(assign<&ast::GoCmd::remoteOpt>(
                        as<ast::RemoteNav::NewWindowNoDialog>(
                            ikw<"in"> + ikw<"a"> + ikw<"new"> + ikw<"window"> +
                            ikw<"without"> + ikw<"dialog">) |
                        as<ast::RemoteNav::NewWindow>(
                            ikw<"in"> + ikw<"a"> + ikw<"new"> + ikw<"window">) |
                        as<ast::RemoteNav::NoDialog>(ikw<"without"> +
                                                     ikw<"dialog">))))))> {};

  struct ImportPaintCmd
      : rule<ikw<"import"> + ikw<"paint"> + ikw<"from"> + ikw<"file"> +
             assign<&ast::ImportPaintCmd::file>(ref<Expression>)> {};

  struct NextRepeatCmd
      : rule<create<ast::NextRepeatCmd>(ikw<"next"> + ikw<"repeat">)> {};

  struct OpenFileCmd : rule<ikw<"open"> + ikw<"file"> +
                            assign<&ast::OpenFileCmd::file>(ref<Expression>)> {
  };

  struct PassCmd
      : rule<ikw<"pass"> + assign<&ast::PassCmd::name>(ref<HandlerName>)> {};

  struct MusicExpr
      : rule<assign<&ast::MusicExpr::voice>(ref<Expression>) +
             option(ikw<"tempo"> +
                    assign<&ast::MusicExpr::tempo>(ref<Expression>)) +
             option(assign<&ast::MusicExpr::notes>(ref<Expression>))> {};

  struct PlayCmd
      : rule<ikw<"play"> + assign<&ast::PlayCmd::music>(ref<MusicExpr>)> {};

  struct PopCardCmd
      : rule<ikw<"pop"> + CardKw +
             option(assign<&ast::PopCardCmd::prep>(
                        as<ast::Preposition::Into>(ikw<"into">) |
                        as<ast::Preposition::Before>(ikw<"before">) |
                        as<ast::Preposition::After>(ikw<"after">)) +
                    assign<&ast::PopCardCmd::target>(ref<Expression>))> {};

  struct PushCmd
      : rule<ikw<"push"> +
             ((flag<&ast::PushCmd::card>(CardKw) + &(ref<NEWLINE> | eof))  //
              | assign<&ast::PushCmd::value>(ref<Expression>))> {};

  struct PutCmd
      : rule<ikw<"put"> +
             some(append<&ast::PutCmd::values>(ref<Expression>), lit<",">) +
             option(assign<&ast::PutCmd::prep>(
                        as<ast::Preposition::Before>(ikw<"before">) |
                        as<ast::Preposition::After>(ikw<"after">) |
                        as<ast::Preposition::Into>(ikw<"into">)) +
                    assign<&ast::PutCmd::target>(ref<Expression>))> {};

  struct ReadFileCmd
      : rule<ikw<"read"> + ikw<"from"> + ikw<"file"> +
             assign<&ast::ReadFileCmd::file>(ref<Expression>) +
             option(ikw<"at"> +
                    assign<&ast::ReadFileCmd::atExpr>(ref<Expression>)) +
             option((ikw<"until"> +
                     assign<&ast::ReadFileCmd::untilExpr>(ref<Expression>)) |
                    (ikw<"for"> +
                     assign<&ast::ReadFileCmd::forExpr>(ref<Expression>)))> {};

  struct ResetCmd
      : rule<ikw<"reset"> + ((option(ikw<"the">) + ikw<"menubar">)  //
                             | flag<&ast::ResetCmd::paint>(ikw<"paint">) |
                             flag<&ast::ResetCmd::printing>(ikw<"printing">))> {
  };

  struct SelectCmd
      : rule<ikw<"select"> +
             (flag<&ast::SelectCmd::empty>(ikw<"empty">)  //
              | (option(assign<&ast::SelectCmd::pos>(
                     as<ast::BeforeAfterKind::Before>(ikw<"before">) |
                     as<ast::BeforeAfterKind::After>(ikw<"after">))) +
                 ((flag<&ast::SelectCmd::text>(ikw<"text">) + Of +
                   assign<&ast::SelectCmd::target>(ref<Expression>))  //
                  | assign<&ast::SelectCmd::target>(ref<Expression>))))> {};

  struct PropertyValue
      : rule<assign<&ast::PropertyValue::kw>(
                 as<ast::PropValueKw::Plain>(ikw<"plain">) |
                 as<ast::PropValueKw::Menu>(ikw<"menu">) |
                 as<ast::PropValueKw::Bottom>(ikw<"bottom">) |
                 as<ast::PropValueKw::Left>(ikw<"left">) |
                 as<ast::PropValueKw::Right>(ikw<"right">) |
                 as<ast::PropValueKw::Top>(ikw<"top">) |
                 as<ast::PropValueKw::Center>(ikw<"center">))  //
             | some(append<&ast::PropertyValue::exprs>(ref<Expression>),
                    lit<",">)> {};

  struct SetCmd
      : rule<ikw<"set"> + assign<&ast::SetCmd::property>(ref<Property>) +
             ikw<"to"> + assign<&ast::SetCmd::value>(ref<PropertyValue>)> {};

  struct SendCmd
      : rule<ikw<"send"> +
             some(append<&ast::SendCmd::message>(ref<Expression>), lit<",">) +
             option(ikw<"to"> +
                    assign<&ast::SendCmd::target>(ref<Expression>))> {};

  static constexpr auto PictureKw = ikw<"picture", "pict">;

  struct ShowHideCmd
      : rule<(flag<&ast::ShowHideCmd::show>(ikw<"show">) | ikw<"hide">)+(
                 (flag<&ast::ShowHideCmd::allCards>(ikw<"all">) + CardsKw) |
                 (flag<&ast::ShowHideCmd::markedCards>(ikw<"marked">) +
                  CardsKw) |
                 (assign<&ast::ShowHideCmd::cardCount>(ref<Expression>) +
                  CardsKw) |
                 flag<&ast::ShowHideCmd::titlebar>(ikw<"titlebar">)  //
                 | (flag<&ast::ShowHideCmd::card>(CardKw) +
                    flag<&ast::ShowHideCmd::picture>(PictureKw))  //
                 | (flag<&ast::ShowHideCmd::background>(BackgroundKw) +
                    flag<&ast::ShowHideCmd::picture>(PictureKw))  //
                 | (flag<&ast::ShowHideCmd::picture>(PictureKw) + Of +
                    assign<&ast::ShowHideCmd::target>(ref<Expression>))  //
                 | assign<&ast::ShowHideCmd::target>(ref<Expression>)) +
             option(ikw<"at"> +
                    some(append<&ast::ShowHideCmd::at>(ref<Expression>),
                         lit<",">))> {};

  static constexpr auto SortDirOpt = option(assign<&ast::SortCmd::direction>(
      as<ast::Ordering::Ascending>(ikw<"ascending">) |
      as<ast::Ordering::Descending>(ikw<"descending">)));
  static constexpr auto SortStyleOpt = option(assign<&ast::SortCmd::style>(
      as<ast::SortStyleKind::Text>(ikw<"text">) |
      as<ast::SortStyleKind::Numeric>(ikw<"numeric">) |
      as<ast::SortStyleKind::International>(ikw<"international">) |
      as<ast::SortStyleKind::Datetime>(ikw<"datetime">)));

  struct SortCmd
      : rule<ikw<"sort"> +
             ((option(ikw<"the">) +
               assign<&ast::SortCmd::chunkType>(ref<ChunkKindWord>) + Of +
               assign<&ast::SortCmd::target>(ref<Expression>) + SortDirOpt +
               SortStyleOpt +
               option(ikw<"by"> +
                      assign<&ast::SortCmd::byExpr>(ref<Expression>)))  //
              |
              (option(ikw<"this">) + flag<&ast::SortCmd::cards>(ikw<"stack">) +
               SortDirOpt + SortStyleOpt + ikw<"by"> +
               assign<&ast::SortCmd::byExpr>(ref<Expression>))  //
              |
              (option(ikw<"the">) +
               option(flag<&ast::SortCmd::marked>(ikw<"marked">)) +
               flag<&ast::SortCmd::cards>(CardsKw) +
               option(Of + ((ikw<"this"> + ikw<"stack">)  //
                            | assign<&ast::SortCmd::target>(ref<Expression>))) +
               SortDirOpt + SortStyleOpt + ikw<"by"> +
               assign<&ast::SortCmd::byExpr>(ref<Expression>))  //
              | (SortDirOpt + SortStyleOpt + ikw<"by"> +
                 assign<&ast::SortCmd::byExpr>(ref<Expression>))  //
              | (assign<&ast::SortCmd::target>(ref<Expression>) + SortDirOpt +
                 SortStyleOpt + ikw<"by"> +
                 assign<&ast::SortCmd::byExpr>(ref<Expression>)))> {};

  struct SpeakCmd
      : rule<ikw<"speak"> + assign<&ast::SpeakCmd::text>(ref<Expression>) +
             option(ikw<"with"> +
                    ((assign<&ast::SpeakCmd::gender>(
                          as<ast::Gender::Male>(ikw<"male">) |
                          as<ast::Gender::Female>(ikw<"female">) |
                          as<ast::Gender::Neuter>(ikw<"neuter">) |
                          as<ast::Gender::Robotic>(ikw<"robotic">)) +
                      ikw<"voice">)  //
                     | (ikw<"voice"> +
                        assign<&ast::SpeakCmd::voiceExpr>(ref<Expression>))))> {
  };

  struct TypeCmd
      : rule<ikw<"type"> + assign<&ast::TypeCmd::text>(ref<Expression>) +
             option(ikw<"with"> + flag<&ast::TypeCmd::withCommandKey>(
                                      ikw<"commandkey", "cmdkey">))> {};

  struct WaitCmd
      : rule<ikw<"wait"> +
             ((ikw<"until"> + assign<&ast::WaitCmd::cond>(ref<Expression>))  //
              | (flag<&ast::WaitCmd::isWhile>(ikw<"while">) +
                 assign<&ast::WaitCmd::cond>(ref<Expression>))  //
              | (option(ikw<"for">) +
                 assign<&ast::WaitCmd::amount>(ref<Expression>) +
                 option(assign<&ast::WaitCmd::unit>(
                     as<ast::TimeUnitKind::Ticks>(ikw<"ticks", "tick">) |
                     as<ast::TimeUnitKind::Seconds>(SecondsKw)))))> {};

  struct WriteFileCmd
      : rule<ikw<"write"> + assign<&ast::WriteFileCmd::text>(ref<Expression>) +
             ikw<"to"> + ikw<"file"> +
             assign<&ast::WriteFileCmd::file>(ref<Expression>) +
             option(ikw<"at"> +
                    (flag<&ast::WriteFileCmd::atEof>(ikw<"eof", "end">)  //
                     | assign<&ast::WriteFileCmd::atExpr>(ref<Expression>)))> {
  };

  // ---- Statement, handler, function, document ------------------------

  struct Statement : rule<ref<IfStatement>         //
                          | ref<RepeatStatement>   //
                          | ref<GlobalStmt>        //
                          | ref<ReturnStmt>        //
                          | ref<AddSubCmd>         //
                          | ref<AnswerCmd>         //
                          | ref<AskCmd>            //
                          | ref<BeepCmd>           //
                          | ref<ChooseCmd>         //
                          | ref<ClickCmd>          //
                          | ref<CloseFileCmd>      //
                          | ref<ConvertCmd>        //
                          | ref<CreateMenuCmd>     //
                          | ref<DragCmd>           //
                          | ref<EditScriptCmd>     //
                          | ref<EnableCmd>         //
                          | ref<ExitCmd>           //
                          | ref<ExportPaintCmd>    //
                          | ref<FindCmd>           //
                          | ref<GoCmd>             //
                          | ref<ImportPaintCmd>    //
                          | ref<MulDivCmd>         //
                          | ref<NextRepeatCmd>     //
                          | ref<OpenFileCmd>       //
                          | ref<PassCmd>           //
                          | ref<PlayCmd>           //
                          | ref<PopCardCmd>        //
                          | ref<PushCmd>           //
                          | ref<PutCmd>            //
                          | ref<ReadFileCmd>       //
                          | ref<ResetCmd>          //
                          | ref<ScreenLockCmd>     //
                          | ref<SelectCmd>         //
                          | ref<SendCmd>           //
                          | ref<SetCmd>            //
                          | ref<ShowHideCmd>       //
                          | ref<SortCmd>           //
                          | ref<SpeakCmd>          //
                          | ref<TypeCmd>           //
                          | ref<WaitCmd>           //
                          | ref<WriteFileCmd>      //
                          | ref<SimpleExprCmd>     //
                          | ref<MessageStatement>  //
                          | assign<&ast::ExprStmt::value>(ref<Expression>)> {};

  struct Handler
      : rule<ikw<"on"> + assign<&ast::Handler::name>(ref<HandlerName>) +
             option(ParamList<&ast::Handler::params>) + some(ref<NEWLINE>) +
             option(StatementListBody<&ast::Handler::body>) + ikw<"end"> +
             assign<&ast::Handler::endName>(ref<HandlerName>)> {};

  struct Function
      : rule<ikw<"function"> + assign<&ast::Function::name>(ref<ID>) +
             option(ParamList<&ast::Function::params>) + some(ref<NEWLINE>) +
             option(StatementListBody<&ast::Function::body>) + ikw<"end"> +
             assign<&ast::Function::endName>(ref<ID>)> {};

  struct TopItem : rule<assign<&ast::TopItem::handler>(ref<Handler>)      //
                        | assign<&ast::TopItem::function>(ref<Function>)  //
                        | assign<&ast::TopItem::statement>(ref<Statement>)> {};

  // HyperTalk's reference grammar has two start rules -- a script of
  // handlers/functions, a scriptlet of bare statements -- and cursiv has
  // one entry; Document unions both, freely interleaved.
  struct Document : rule<many(ref<NEWLINE>) +
                         many(append<&ast::Document::items>(ref<TopItem>) +
                              many(ref<NEWLINE>))> {};

  using entry = Document;
  using ignored = list<WS, BREAK>;
  using hidden = list<COMMENT>;
};

}  // namespace hypertalk
