#include <vector>
#include <stdint.h>
enum class token_types {
  constant,
  identifier,
  instruction,
  reg, // register
  invalid,
};
enum class register_types : uint8_t{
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
enum class isa_copy : uint8_t{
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
  union{
    register_types register_type;
    isa_copy instruction;
    uint8_t null_store;
  } sub_type;
};
extern std::vector<int> constant_table;
extern std::vector<token_md> immediate_representation;
extern std::vector<uint8_t> compiled_machine_code;
