#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "html/ast.hpp"

namespace html {

inline std::string normalized_text(std::string_view text) {
  if (text.find('\r') == text.npos) return std::string(text);
  std::string out;
  out.reserve(text.size());
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\r') {
      if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
      out += '\n';
    } else
      out += text[i];
  }
  return out;
}
inline std::string_view without_initial_newline(std::string_view text) {
  if (text.starts_with("\r\n"))
    text.remove_prefix(2);
  else if (text.starts_with('\r') || text.starts_with('\n'))
    text.remove_prefix(1);
  return text;
}
template <cursiv::str Name>
inline constexpr auto raw_text_value = [](std::string_view text) {
  if constexpr (Name.view() == "textarea") text = without_initial_newline(text);
  return normalized_text(text);
};
inline constexpr auto pre_text_value = [](std::string_view text) {
  return normalized_text(without_initial_newline(text));
};
inline constexpr auto text_value = [](std::string_view text) {
  return normalized_text(text);
};

inline constexpr auto unquote_attr = [](std::string_view t) {
  if (t.size() >= 2 && (t.front() == '"' || t.front() == '\'') &&
      t.back() == t.front())
    t = t.substr(1, t.size() - 2);
  return normalized_text(t);
};
inline constexpr auto open_name = [](std::string_view text) {
  return text.substr(1);
};
inline constexpr auto close_name = [](std::string_view text) {
  return text.substr(2);
};
// `<` and `Name`.
template <cursiv::str Name>
inline constexpr auto open_spelling = [] {
  char text[Name.size() + 2] = {'<'};
  for (std::size_t i = 0; i < Name.size(); ++i) text[i + 1] = Name[i];
  return cursiv::str(text);
}();

struct Html : cursiv::GrammarSpec {
  struct SEA_WS : terminal<some(cr<R"( \t\r\n\f)">)> {};
  static constexpr auto spaces = many(ref<SEA_WS>);

  struct HTML_COMMENT : terminal<through(lit<"<!--">, lit<"-->">)> {};
  struct HTML_CONDITIONAL_COMMENT
      : terminal<through(lit<"<![", !lit<"CDATA[">>, lit<"]>">)> {};
  struct XML : terminal<through(lit<"<?xml">, lit<">">)> {};
  struct CDATA : terminal<through(lit<"<![CDATA[">, lit<"]]>">)> {};
  struct DTD : terminal<through(lit<"<!", !(lit<"--"> | lit<"[">)>, lit<">">)> {
  };
  struct SCRIPTLET : terminal<through(lit<"<?", !lit<"xml">>, lit<"?>">) |
                              through(lit<"<%">, lit<"%>">)> {};

  static constexpr auto RawTagBoundary = cr<R"( \t\r\n\f/>)">;
  static constexpr auto RawTagTail =
      many(through(lit<"\"">, lit<"\"">) | through(lit<"'">, lit<"'">) |
           cr<"^>\"'">) +
      lit<">">;
  static constexpr auto ScriptOpen =
      lit<"<"> + ikw<"script"> + &RawTagBoundary + RawTagTail;
  static constexpr auto StyleOpen =
      lit<"<"> + ikw<"style"> + &RawTagBoundary + RawTagTail;
  static constexpr auto ScriptClose =
      lit<"</"> + ikw<"script"> + &RawTagBoundary + RawTagTail;
  static constexpr auto StyleClose =
      lit<"</"> + ikw<"style"> + &RawTagBoundary + RawTagTail;
  static constexpr auto DoubleScriptOpen =
      lit<"<"> + ikw<"script"> + &RawTagBoundary;
  static constexpr auto DoubleScriptClose =
      lit<"</"> + ikw<"script"> + &RawTagBoundary;
  static constexpr auto ScriptText = many(!(ScriptClose | lit<"<!--">)+any);
  static constexpr auto EscapedText =
      many(!(ScriptClose | lit<"-->"> | DoubleScriptOpen) + any);
  static constexpr auto DoubleText =
      many(!(DoubleScriptClose | lit<"-->">)+any);
  static constexpr auto DoubleReturn =
      DoubleScriptOpen + DoubleText + DoubleScriptClose;
  static constexpr auto EscapedPrefix =
      many(EscapedText + DoubleReturn) + EscapedText;
  static constexpr auto DataReturn =
      lit<"-->"> | (DoubleScriptOpen + DoubleText + lit<"-->">);
  static constexpr auto ScriptCycle =
      ScriptText + lit<"<!--"> + EscapedPrefix + DataReturn;
  struct SCRIPT
      : terminal<ScriptOpen + many(ScriptCycle) + ScriptText +
                 (ScriptClose | (lit<"<!--"> + EscapedPrefix + ScriptClose))> {
  };
  struct STYLE : terminal<StyleOpen + many(!StyleClose + any) + StyleClose> {};

  struct TAG_END_OPEN : terminal<lit<"</">> {};
  struct TAG_CLOSE : terminal<lit<">">> {};
  struct TAG_SLASH_CLOSE : terminal<lit<"/>">> {};
  struct TAG_EQUALS : terminal<lit<"=">> {};

  static constexpr auto tag_name_start =
      cr<":a-zA-Z⁰-↏Ⰰ-⿯"
         "、-퟿豈-﷏"
         "ﷰ-�">;
  static constexpr auto tag_name_cont = cr<R"(^ \t\r\n\f/>)">;
  struct TAG_NAME : terminal<tag_name_start + many(tag_name_cont)> {};
  struct ATTRIBUTE_NAME : terminal<some(cr<R"(^ \t\r\n\f/>=)">)> {};

  // `<pre` is a whole word: it does not match the start of `<prefix`.
  static constexpr auto word_boundary = tag_name_cont;
  struct VOID_OPEN
      : terminal<as<open_name>(ikw<"<area"> | ikw<"<base"> | ikw<"<br"> |
                               ikw<"<col"> | ikw<"<embed"> | ikw<"<hr"> |
                               ikw<"<img"> | ikw<"<input"> | ikw<"<link"> |
                               ikw<"<meta"> | ikw<"<param"> | ikw<"<source"> |
                               ikw<"<track"> | ikw<"<wbr">)> {};
  struct BLOCK_OPEN
      : terminal<as<open_name>(
            ikw<"<address"> | ikw<"<article"> | ikw<"<aside"> |
            ikw<"<blockquote"> | ikw<"<center"> | ikw<"<details"> |
            ikw<"<dialog"> | ikw<"<dir"> | ikw<"<div"> | ikw<"<dl"> |
            ikw<"<fieldset"> | ikw<"<figcaption"> | ikw<"<figure"> |
            ikw<"<footer"> | ikw<"<form"> | ikw<"<h1"> | ikw<"<h2"> |
            ikw<"<h3"> | ikw<"<h4"> | ikw<"<h5"> | ikw<"<h6"> | ikw<"<header"> |
            ikw<"<hgroup"> | ikw<"<main"> | ikw<"<menu"> | ikw<"<nav"> |
            ikw<"<ol"> | ikw<"<search"> | ikw<"<section"> | ikw<"<summary"> |
            ikw<"<table"> | ikw<"<ul">)> {};
  // Any other tag. `<script` and `<style` open only the elements read whole.
  struct NORMAL_OPEN
      : terminal<as<open_name>(!(ikw<"<script"> | ikw<"<style">)+lit<"<"> +
                               tag_name_start + many(tag_name_cont))> {};

  static constexpr auto text_char =
      cr<"^<"> | (lit<"<"> + !(cr<"A-Za-z!?/%"> | tag_name_start));
  // Faster than some(text_char), which reads the same text.
  struct HTML_TEXT : terminal<as<text_value>(text_char + many(text_char))> {};

  static constexpr auto dq_string = lit<"\""> + many(cr<R"(^")">) + lit<"\"">;
  static constexpr auto sq_string = lit<"'"> + many(cr<"^'">) + lit<"'">;
  static constexpr auto unquoted_value =
      cr<R"(^ \t\r\n\f>"')"> + many(cr<R"(^ \t\r\n\f>)">);
  struct ATTVALUE_VALUE
      : terminal<as<unquote_attr>(dq_string | sq_string | unquoted_value)> {};

  struct Attribute
      : rule<assign<&ast::Attribute::name>(ref<ATTRIBUTE_NAME>) + spaces +
             option(ref<TAG_EQUALS> + spaces +
                    assign<&ast::Attribute::value>(ref<ATTVALUE_VALUE>) +
                    spaces)> {};
  static constexpr auto attributes =
      spaces + many(append<&ast::Element::attributes>(ref<Attribute>));

  struct Comment : rule<assign<&ast::Comment::text>(
                       ref<HTML_COMMENT> | ref<HTML_CONDITIONAL_COMMENT>)> {};
  struct CData : rule<assign<&ast::CData::text>(ref<CDATA>)> {};
  struct Scriptlet : rule<assign<&ast::Scriptlet::text>(ref<SCRIPTLET>)> {};
  struct Script : rule<assign<&ast::Script::text>(ref<SCRIPT>)> {};
  struct Style : rule<assign<&ast::Style::text>(ref<STYLE>)> {};
  struct Text : rule<assign<&ast::Text::text>(ref<HTML_TEXT>)> {};

  struct Element;
  template <cursiv::str Name>
  struct RawOpen : terminal<as<open_name>(ikw<open_spelling<Name>>)> {};
  template <cursiv::str Name>
  struct RawClose
      : terminal<as<close_name>(lit<"</"> + ikw<Name> + &RawTagBoundary)> {};
  // All the characters before the closing tag, those of tags and comments too.
  template <cursiv::str Name>
  struct RawBody
      : terminal<as<raw_text_value<Name>>(some(!ref<RawClose<Name>> + any))> {};
  template <cursiv::str Name>
  struct RawText : rule<assign<&ast::Text::text>(ref<RawBody<Name>>)> {};
  template <cursiv::str Name>
  struct RawElement;
  template <cursiv::str Name>
  struct OptionalEnd;
  template <cursiv::str Name>
  struct PreElement;
  struct Plaintext;

  static constexpr auto void_open_tag =
      assign<&ast::Element::name>(ref<VOID_OPEN>) + attributes;

  struct VoidElement
      : rule<void_open_tag + (ref<TAG_CLOSE> | flag<&ast::Element::selfClosing>(
                                                   ref<TAG_SLASH_CLOSE>))> {};

  static constexpr auto content_item =
      ref<VoidElement> | ref<RawElement<"textarea">> |
      ref<RawElement<"title">> | ref<RawElement<"xmp">> |
      ref<RawElement<"iframe">> | ref<RawElement<"noembed">> |
      ref<RawElement<"noframes">> | ref<Plaintext> | ref<PreElement<"pre">> |
      ref<PreElement<"listing">> | ref<OptionalEnd<"html">> |
      ref<OptionalEnd<"head">> | ref<OptionalEnd<"body">> |
      ref<OptionalEnd<"li">> | ref<OptionalEnd<"p">> | ref<OptionalEnd<"dt">> |
      ref<OptionalEnd<"dd">> | ref<OptionalEnd<"rt">> | ref<OptionalEnd<"rp">> |
      ref<OptionalEnd<"option">> | ref<OptionalEnd<"optgroup">> |
      ref<OptionalEnd<"thead">> | ref<OptionalEnd<"tbody">> |
      ref<OptionalEnd<"tfoot">> | ref<OptionalEnd<"tr">> |
      ref<OptionalEnd<"td">> | ref<OptionalEnd<"th">> | ref<Element> |
      ref<Script> | ref<Style> | ref<Scriptlet> | ref<CData> | ref<Comment> |
      ref<Text>;

  static constexpr auto open_tag_prefix =
      assign<&ast::Element::name>(ref<NORMAL_OPEN> | ref<BLOCK_OPEN>) +
      attributes;

  static constexpr auto close_start = ref<TAG_END_OPEN>;
  template <auto Name>
  static constexpr auto close_tag =
      close_start + assign<&ast::Element::closeName>(Name) + spaces +
      ref<TAG_CLOSE>;
  template <cursiv::str Name>
  struct CloseName : terminal<ikw<Name> + &RawTagBoundary> {};
  template <cursiv::str Name>
  static constexpr auto optional_close =
      close_tag<ref<CloseName<Name>>> | !(close_start + ref<CloseName<Name>>);
  struct PreFirstTextValue : rule<as<pre_text_value>(ref<HTML_TEXT>)> {};
  struct PreFirstText : rule<assign<&ast::Text::text>(ref<PreFirstTextValue>)> {
  };

  // The text of a raw element ends at its closing tag or with the input.
  template <cursiv::str Name>
  struct RawElement
      : rule<assign<&ast::Element::name>(ref<RawOpen<Name>>) + attributes +
             (flag<&ast::Element::selfClosing>(ref<TAG_SLASH_CLOSE>) |
              (ref<TAG_CLOSE> +
               option(append<&ast::Element::content>(ref<RawText<Name>>)) +
               ((assign<&ast::Element::closeName>(ref<RawClose<Name>>) +
                 spaces + ref<TAG_CLOSE>) |
                eof)))> {};

  template <cursiv::str Name>
  struct PreElement
      : rule<assign<&ast::Element::name>(ref<RawOpen<Name>>) + attributes +
             (flag<&ast::Element::selfClosing>(ref<TAG_SLASH_CLOSE>) |
              (ref<TAG_CLOSE> +
               option(append<&ast::Element::content>(ref<PreFirstText>)) +
               many(append<&ast::Element::content>(content_item)) +
               close_tag<ref<TAG_NAME>>))> {};

  struct PLAIN_TEXT : terminal<as<text_value>(some(any))> {};
  struct PlainText : rule<assign<&ast::Text::text>(ref<PLAIN_TEXT>)> {};
  struct Plaintext
      : rule<assign<&ast::Element::name>(ref<RawOpen<"plaintext">>) +
             attributes +
             (flag<&ast::Element::selfClosing>(ref<TAG_SLASH_CLOSE>) |
              (ref<TAG_CLOSE> +
               (append<&ast::Element::content>(ref<PlainText>) | eof)))> {};

  template <cursiv::str Name>
  static constexpr auto implied_end_text = [] {
    if constexpr (Name.view() == "head")
      return (lit<"<"> +
              !(lit<"!--"> |
                ((ikw<"base"> | ikw<"basefont"> | ikw<"bgsound"> | ikw<"link"> |
                  ikw<"meta"> | ikw<"noframes"> | ikw<"script"> | ikw<"style"> |
                  ikw<"template"> | ikw<"title">)+&RawTagBoundary)) +
              tag_name_start + many(tag_name_cont)) |
             (lit<"<"> + !(cr<"A-Za-z!?/%"> | tag_name_start) +
              many(text_char)) |
             (&cr<R"(^ \t\r\n\f<)"> + some(text_char));
    else if constexpr (Name.view() == "p")
      return lit<"<"> + (ikw<"hr"> | ikw<"p"> | ikw<"pre"> | ikw<"listing"> |
                         ikw<"li"> | ikw<"dt"> | ikw<"dd"> | ikw<"xmp"> |
                         ikw<"plaintext">)+&RawTagBoundary;
    else if constexpr (Name.view() == "dt" || Name.view() == "dd")
      return lit<"<"> + (ikw<"dt"> | ikw<"dd">)+&RawTagBoundary;
    else if constexpr (Name.view() == "rt" || Name.view() == "rp")
      return lit<"<"> + (ikw<"rt"> | ikw<"rp">)+&RawTagBoundary;
    else if constexpr (Name.view() == "option")
      return lit<"<"> + (ikw<"option"> | ikw<"optgroup">)+&RawTagBoundary;
    else if constexpr (Name.view() == "td" || Name.view() == "th")
      return lit<"<"> + (ikw<"td"> | ikw<"th"> | ikw<"tr"> | ikw<"thead"> |
                         ikw<"tbody"> | ikw<"tfoot">)+&RawTagBoundary;
    else if constexpr (Name.view() == "tr")
      return lit<"<"> + (ikw<"tr"> | ikw<"thead"> | ikw<"tbody"> |
                         ikw<"tfoot">)+&RawTagBoundary;
    else if constexpr (Name.view() == "thead" || Name.view() == "tbody" ||
                       Name.view() == "tfoot")
      return lit<"<"> +
             (ikw<"thead"> | ikw<"tbody"> | ikw<"tfoot">)+&RawTagBoundary;
    else
      return lit<"<"> + ikw<Name> + &RawTagBoundary;
  }();
  template <cursiv::str Name>
  struct IMPLIED_END : terminal<implied_end_text<Name>> {};
  template <cursiv::str Name>
  static constexpr auto implied_end = [] {
    if constexpr (Name.view() == "p")
      return ref<BLOCK_OPEN> | ref<IMPLIED_END<Name>>;
    else if constexpr (Name.view() == "head")
      return close_start | ref<IMPLIED_END<Name>>;
    else
      return ref<IMPLIED_END<Name>>;
  }();

  template <cursiv::str Name>
  struct OptionalEnd
      : rule<assign<&ast::Element::name>(ref<RawOpen<Name>>) + attributes +
             (flag<&ast::Element::selfClosing>(ref<TAG_SLASH_CLOSE>) |
              (ref<TAG_CLOSE> +
               many(!implied_end<Name> +
                    append<&ast::Element::content>(content_item)) +
               &(implied_end<Name> | close_start | eof) +
               optional_close<Name>))> {};

  struct Element : rule<(open_tag_prefix + ref<TAG_CLOSE> +
                         many(append<&ast::Element::content>(content_item)) +
                         close_tag<ref<TAG_NAME>>) |
                        (open_tag_prefix + flag<&ast::Element::selfClosing>(
                                               ref<TAG_SLASH_CLOSE>))> {};

  struct Doc : rule<create<ast::Document> +
                    many(append<&ast::Document::xmlDeclarations>(ref<XML>) |
                         append<&ast::Document::doctypes>(ref<DTD>) |
                         append<&ast::Document::content>(content_item))> {};

  using entry = Doc;
  using ignored = list<>;
};

}  // namespace html
