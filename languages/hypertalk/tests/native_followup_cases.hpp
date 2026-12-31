#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "hypertalk/CoreServices.hpp"
#include "hypertalk/ast.hpp"

namespace hypertalk_native_followup {
namespace a = hypertalk::ast;
inline void run(const hypertalk::HypertalkCoreServices& services) {
  {
    const auto parts = cursiv::test::expectCleanParse(
        *services.parser,
        "on t\n put button 1\n put bg button id 42 of card 3\n"
        " put field 1\n put card field id 7 of card 1\n"
        " put the first card button\n put the last bg field\nend t\n");
    bool button = false, field = false, first = false, last = false,
         bgButton = false, cardField = false;
    for (const auto* node : parts.nodes()) {
      if (const auto* b = cursiv::ast_cast<a::ButtonPartRef>(node)) {
        button |= !b->background && !b->byId && b->expr && !b->ofCard;
        bgButton |= b->background && b->byId && b->expr && b->ofCard;
        first |= !b->background && b->ordinal == a::Ordinal::First && !b->expr;
      }
      if (const auto* f = cursiv::ast_cast<a::FieldPartRef>(node)) {
        field |= !f->card && !f->byId && f->expr && !f->ofCard;
        cardField |= f->card && f->byId && f->expr && f->ofCard;
        last |= !f->card && f->ordinal == a::Ordinal::Last && !f->expr;
      }
    }
    CHECK(button && bgButton && first);
    CHECK(field && cardField && last);
  }
  const std::string source =
      "on Native\n"
      "  -- a pipe | in a comment is still a comment\n"
      "  wait 7\n"
      "  wait for 8 ticks\n"
      "  send \"ping\"\n"
      "  read from file \"Data\" at 2 until return\n"
      "  push card 3\n"
      "  put true\n"
      "  put false\n"
      "  put date()\n"
      "  put time()\n"
      "  convert it to long date\n"
      "  convert it to English date\n"
      "  ask password clear \"Secret\" with \"default\"\n"
      "  answer file \"Choose\" of type \"TEXT\"\n"
      "  answer program \"Choose\" of type \"APPL\"\n"
      "  unlock screen with dissolve\n"
      "  lock messages\n"
      "  unlock error dialogs\n"
      "  do field 1 as AppleScript\n"
      "  dial \"555\" with modem \"AT\"\n"
      "  doMenu \"Open\", \"File\" without dialog with commandKey\n"
      "  pop card into savedCard\n"
      "  reset printing\n"
      "  show field 1 at 10,20\n"
      "  show all cards\n"
      "  go next\n"
      "end native\n";
  const auto result = cursiv::test::expectCleanParse(*services.parser, source);

  bool defaultTicks = false, explicitTicks = false, send = false, read = false,
       push = false;
  bool trueValue = false, falseValue = false, date = false, time = false,
       longDate = false, englishDate = false;
  bool password = false, fileAnswer = false, programAnswer = false,
       visual = false, messages = false, errors = false;
  bool doLanguage = false, modem = false, menu = false, pop = false,
       printing = false, showAt = false, allCards = false, go = false;
  for (const auto* node : result.nodes()) {
    if (const auto* wait = cursiv::ast_cast<hypertalk::ast::WaitCmd>(node)) {
      const auto* amount =
          cursiv::ast_cast<hypertalk::ast::NumberLit>(wait->amount);
      defaultTicks |= amount && amount->value == 7 && !wait->unit;
      explicitTicks |= amount && amount->value == 8 &&
                       wait->unit == hypertalk::ast::TimeUnitKind::Ticks;
    }
    if (const auto* command = cursiv::ast_cast<hypertalk::ast::SendCmd>(node))
      send |= command->message.size() == 1 && !command->target;
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::ReadFileCmd>(node))
      read |= command->file && command->atExpr && command->untilExpr &&
              !command->forExpr;
    if (const auto* command = cursiv::ast_cast<hypertalk::ast::PushCmd>(node)) {
      const auto* card =
          cursiv::ast_cast<hypertalk::ast::CardPartRef>(command->value);
      push |= card && card->expr;
    }
    if (const auto* value = cursiv::ast_cast<hypertalk::ast::NamedLit>(node)) {
      trueValue |= value->kind == hypertalk::ast::NamedLitKind::True;
      falseValue |= value->kind == hypertalk::ast::NamedLitKind::False;
    }
    if (const auto* call = cursiv::ast_cast<hypertalk::ast::FuncCall>(node)) {
      date |= call->name == "date" && call->args.empty();
      time |= call->name == "time" && call->args.empty();
    }
    if (const auto* format =
            cursiv::ast_cast<hypertalk::ast::ConversionFormat>(node)) {
      longDate |= format->length == hypertalk::ast::Length::Long;
      englishDate |= format->length == hypertalk::ast::Length::English;
    }
    if (const auto* command = cursiv::ast_cast<hypertalk::ast::AskCmd>(node))
      password |= command->password && command->clear && command->defaultAnswer;
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::AnswerCmd>(node)) {
      fileAnswer |= command->file && command->type;
      programAnswer |= command->program && command->type;
    }
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::ScreenLockCmd>(node)) {
      visual |= !command->lock &&
                command->target == hypertalk::ast::LockTarget::Screen &&
                command->visualEffect;
      messages |= command->lock &&
                  command->target == hypertalk::ast::LockTarget::Messages;
      errors |= !command->lock &&
                command->target == hypertalk::ast::LockTarget::ErrorDialogs;
    }
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::SimpleExprCmd>(node)) {
      doLanguage |=
          command->verb == hypertalk::ast::CmdVerb::Do && command->language;
      modem |= command->verb == hypertalk::ast::CmdVerb::Dial &&
               command->withModem && command->modemCommands;
      menu |= command->verb == hypertalk::ast::CmdVerb::Domenu &&
              command->menuName && command->withoutDialog &&
              command->withKeys.size() == 1;
    }
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::PopCardCmd>(node))
      pop |=
          command->prep == hypertalk::ast::Preposition::Into && command->target;
    if (const auto* command = cursiv::ast_cast<hypertalk::ast::ResetCmd>(node))
      printing |= command->printing;
    if (const auto* command =
            cursiv::ast_cast<hypertalk::ast::ShowHideCmd>(node)) {
      showAt |= command->show && command->target && command->at.size() == 2;
      allCards |= command->show && command->allCards;
    }
    if (const auto* command = cursiv::ast_cast<hypertalk::ast::GoCmd>(node)) {
      const auto* destination =
          cursiv::ast_cast<hypertalk::ast::CardPartRef>(command->destination);
      go |= destination &&
            destination->position == hypertalk::ast::Position::Next;
    }
  }
  CHECK(defaultTicks);
  CHECK(explicitTicks);
  CHECK(send);
  CHECK(read);
  CHECK(push);
  CHECK(trueValue);
  CHECK(falseValue);
  CHECK(date);
  CHECK(time);
  CHECK(longDate);
  CHECK(englishDate);
  CHECK(password);
  CHECK(fileAnswer);
  CHECK(programAnswer);
  CHECK(visual);
  CHECK(messages);
  CHECK(errors);
  CHECK(doLanguage);
  CHECK(modem);
  CHECK(menu);
  CHECK(pop);
  CHECK(printing);
  CHECK(showAt);
  CHECK(allCards);
  CHECK(go);

  // An identifier alone is a variable. `the`, a length, an owner or a property
  // word makes a property.
  const auto values = cursiv::test::expectCleanParse(
      *services.parser,
      "put foo\nput foo of me\nput the foo\nput long foo of foo\n"
      "put marked\nput rect of foo\nput sum(1, foo)\nput number()\n"
      "put annuity(1, 2)\n");
  std::string kinds;
  for (const auto* node : values.nodes()) {
    const auto* put = cursiv::ast_cast<hypertalk::ast::PutCmd>(node);
    if (!put || put->values.size() != 1) continue;
    if (const auto* variable =
            cursiv::ast_cast<hypertalk::ast::NameRef>(put->values[0]))
      kinds += "variable " + std::string(variable->name) + "\n";
    if (const auto* property =
            cursiv::ast_cast<hypertalk::ast::PropertyRef>(put->values[0]))
      kinds += (property->length ? "long property " : "property ") +
               std::string(property->name) +
               (property->ofTarget ? " of\n" : "\n");
    if (const auto* call =
            cursiv::ast_cast<hypertalk::ast::FuncCall>(put->values[0]))
      kinds += "call " + std::string(call->name) + " " +
               std::to_string(call->args.size()) + "\n";
  }
  CHECK(kinds ==
        "variable foo\nproperty foo of\nproperty foo\nlong property foo of\n"
        "property marked\nproperty rect of\ncall sum 2\ncall number 0\n"
        "call annuity 2\n");

  for (const char* invalid :
       {"lock screen with dissolve\n", "hide all cards\n"}) {
    CHECK(cursiv::test::validationHelper(services, std::string(invalid))
              .diagnostics.size() == 1);
  }
}
}  // namespace hypertalk_native_followup
