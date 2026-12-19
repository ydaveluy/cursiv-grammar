#include "evmbytecode/validation/EvmBytecodeValidator.hpp"

#include <algorithm>
#include <charconv>
#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "evmbytecode/CoreServices.hpp"
#include "evmbytecode/validation/OpcodeNames.hpp"

namespace evmbytecode {

void EvmBytecodeValidator::checkPush(const ast::Push& push,
                                     cursiv::ValidationAcceptor& accept) const {
  unsigned width = 0;
  for (const char c : push.mnemonic.substr(4)) {
    if (width > 32) break;
    width = width * 10 + static_cast<unsigned>(c - '0');
  }
  if (width > 32 || (push.mnemonic.size() > 5 && push.mnemonic[4] == '0')) {
    accept
        .error(push, "PUSH width must be between 0 and 32 bytes.",
               "evmbytecode.pushWidth")
        .property<&ast::Push::mnemonic>();
    return;
  }
  const std::size_t digits = push.data.empty() ? 0 : push.data.size() - 2;
  const auto* program = cursiv::ast_cast<ast::Program>(push.parent);
  const bool last =
      program && !program->opcodes.empty() && program->opcodes.back() == &push;
  if (digits % 2 != 0 || digits > width * 2 || (digits < width * 2 && !last))
    accept
        .error(push,
               "The immediate must contain whole bytes and match the PUSH "
               "width. Only the final instruction may be truncated.",
               "evmbytecode.immediate")
        .property<&ast::Push::data>();
}

void EvmBytecodeValidator::checkInstruction(
    const ast::Instr& instruction, cursiv::ValidationAcceptor& accept) const {
  if (!std::binary_search(opcode_names.begin(), opcode_names.end(),
                          instruction.mnemonic)) {
    accept.error(instruction, "Unknown opcode.", "evmbytecode.opcode")
        .property<&ast::Instr::mnemonic>();
    return;
  }
  const auto name = instruction.mnemonic;
  const bool extended = name == "DUPN" || name == "SWAPN" || name == "EXCHANGE";
  const unsigned fixedBytes =
      name == "DATALOADN" || name == "RJUMP" || name == "RJUMPI" ||
              name == "CALLF" || name == "JUMPF"
          ? 2
      : name == "EOFCREATE" || name == "RETURNCONTRACT" || name == "RETURNCODE"
          ? 1
          : 0;
  const bool jumpTable = name == "RJUMPV";
  const auto digits =
      instruction.data.empty() ? 0 : instruction.data.size() - 2;
  const auto* program = cursiv::ast_cast<ast::Program>(instruction.parent);
  const bool last = program && !program->opcodes.empty() &&
                    program->opcodes.back() == &instruction;
  bool valid = digits % 2 == 0;
  if (extended)
    valid &= digits <= 2 && (digits != 0 || last);
  else if (fixedBytes)
    valid &= digits == fixedBytes * 2;
  else if (jumpTable) {
    unsigned maxIndex = 0;
    if (digits < 2)
      valid = false;
    else {
      const auto parsed =
          std::from_chars(instruction.data.data() + 2,
                          instruction.data.data() + 4, maxIndex, 16);
      valid &= parsed.ec == std::errc{} && digits == 2 + 4 * (maxIndex + 1);
    }
  } else
    valid &= instruction.data.empty();
  if (!valid) {
    accept
        .error(instruction, "Unexpected immediate width.",
               "evmbytecode.immediate")
        .property<&ast::Instr::data>();
    return;
  }
  if (extended && digits == 2) {
    unsigned byte = 0;
    const auto parsed = std::from_chars(
        instruction.data.data() + 2,
        instruction.data.data() + instruction.data.size(), byte, 16);
    if (parsed.ec != std::errc{} ||
        parsed.ptr != instruction.data.data() + instruction.data.size()) {
      accept
          .error(instruction, "Invalid hexadecimal byte.",
                 "evmbytecode.immediate")
          .property<&ast::Instr::data>();
      return;
    }
    const unsigned limit = name == "EXCHANGE" ? 81 : 90;
    if (byte > limit && byte < 128)
      accept
          .error(instruction, "Reserved immediate value.",
                 "evmbytecode.operand")
          .property<&ast::Instr::data>();
  }
}

void register_validation_checks(EvmBytecodeCoreServices& services) {
  using V = EvmBytecodeValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkPush, &V::checkInstruction>(
          *services.validator);
}

}  // namespace evmbytecode
