#include "../globals.hpp"
#include <assert.h>
#include <cstdint>
std::vector<uint8_t> compiled_machine_code;
static void push_32b_values(uint32_t constant_v) {
  uint8_t ms_byte, ls_byte, ss_byte, sls_byte;
  ls_byte = static_cast<uint8_t>(constant_v & 255);
  sls_byte = static_cast<uint8_t>((constant_v >> 8) & 255);
  ss_byte = static_cast<uint8_t>((constant_v >> 16) & 255);
  ms_byte = static_cast<uint8_t>((constant_v >> 24) & 255);
  compiled_machine_code.push_back(ls_byte);
  compiled_machine_code.push_back(sls_byte);
  compiled_machine_code.push_back(ss_byte);
  compiled_machine_code.push_back(ms_byte);
}
static bool handle_single_argument(token_md &token) {
  // does not take in instructions
  switch (token.main_type) {
  case token_types::instruction:
  case token_types::processor_directive:
  case token_types::invalid:
  case token_types::identifier:
    print_error_details(token.line, token.column,
                        "invalid arguments for compilation stage");
    return false;
  case token_types::constant: {
    // ms: most significant, ls: least significant
    // ss: secondary significant, sls: secondary least significant
    // must indicate that it is a constant
    compiled_machine_code.push_back(2);
    uint32_t constant_data =
        constant_table.at(token.sub_type.constant_table_index);
    push_32b_values(constant_data);
    break;
  }
  case token_types::address_const: {
    // must indicate that it is a constant_address
    compiled_machine_code.push_back(0);
    uint32_t constant_address =
        constant_table.at(token.sub_type.constant_table_index);
    push_32b_values(constant_address);
    break;
  }
  case token_types::address_reg: {
    // must indicate that it is an address inside a register
    compiled_machine_code.push_back(3);
    uint8_t register_8b = static_cast<uint8_t>(token.sub_type.register_type);
    compiled_machine_code.push_back(register_8b);
    break;
  }
  case token_types::reg: {
    // must indicate that it is a register
    compiled_machine_code.push_back(1);
    uint8_t register_8b = static_cast<uint8_t>(token.sub_type.register_type);
    compiled_machine_code.push_back(register_8b);
    break;
  }
  default: {
    print_error_details(token.line, token.column,
                        "unknown token breakthrough in compilation stage");
    return false;
  }
  }
  return true;
}
void debug_function() {
  std::cout << "debug compiled machine code" << std::endl;
  std::cout << "machine code size: " << compiled_machine_code.size()
            << std::endl;
  for (const auto val : compiled_machine_code) {
    std::cout << (int)val << ' ';
  }
  std::cout << std::endl << "debug complete\n";
}
bool create_machine_code() {
  if (immediate_representation.size() == 0) {
    return true;
  }
  for (const auto &inst_line : immediate_representation) {
    if (inst_line.size() == 0) {
      continue;
    }
    token_md token = inst_line.front();
    if (inst_line.size() != 3) {
      print_error_details(token.line, token.column,
                          "invalid line for set instruction");
      return false;
    }
    if (token.main_type != token_types::instruction) {
      print_error_details(token.line, token.column,
                          "invalid line for set instruction");
      return false;
    }
    compiled_machine_code.push_back(
        static_cast<int>(token.sub_type.instruction));
    size_t i = 1;
    while (i < inst_line.size()) {
      token = inst_line.at(i);
      if (!handle_single_argument(token))
        return false;
      ++i;
    }
  }
  compiled_machine_code.push_back(00);
  // 00 indicating end instruction
  debug_function();
  return true;
}