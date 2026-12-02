#include <iostream>
#include <stdint.h>
#include <string>
#include <vector>
enum class token_types {
  constant,
  identifier,
  processor_directive,
  instruction,
  address_reg,
  address_const,
  reg, // register
  invalid,
};
enum class register_types {
  preg0,
  preg1,
  preg2,
  preg3,
  preg4,
  preg5,
  preg6,
  preg7,
  preg8,
};
enum class directives {
  data_directive,
};
enum class isa_copy {
  end,
  set_32b,
  jmp,
  jrmp,
  add_s,
  add_u,
  min_s,
  min_u,
  mlt_s,
  mlt_u,
  division_s,
  division_u,
  logic_and,
  logic_or,
  logic_xor,
  logic_not,
};
struct token_md { // token_md -> token metadata
  int line, column;
  token_types main_type;
  union {
    register_types register_type;
    isa_copy instruction;
    size_t constant_table_index;
    directives directive;
  } sub_type;
};
extern std::vector<int> constant_table;
extern std::vector<std::vector<token_md>> immediate_representation;
extern std::vector<std::vector<std::string>> tokenized_code;
extern std::vector<uint8_t> compiled_machine_code;
inline void print_error_details(int line_num, int col_num,
                                std::string err_msg) {
  std::cerr << "ERR[" << "line:" << line_num << "|col:" << col_num
            << "]:" << err_msg << std::endl;
};
