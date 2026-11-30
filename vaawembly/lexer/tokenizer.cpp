#include "../globals.hpp"
#include <fstream>
#include <unordered_map>
#include <vector>
#include <iostream>

static std::vector<std::string> main_code;
std::vector<token_md> immediate_representation;
static bool extract_text_from_file(std::string &code_file) {
  std::ifstream InFile(code_file);
  if (!InFile.is_open()){
    std::cerr << "unable to open the intended file: " << code_file << std::endl;
    return false;
  }
  std::string line;
  while (std::getline(InFile, line)) {
    main_code.push_back(line);
  }
  return true;
}
std::unordered_map<std::string, isa_copy> str_inst_map = {
    {"end", isa_copy::end},
    {"set", isa_copy::set_32b},
    {"jmp", isa_copy::jmp},
    {"jrmp", isa_copy::jrmp},
    {"adds", isa_copy::add_s},
    {"addu", isa_copy::add_u},
    {"mins", isa_copy::min_s},
    {"minu", isa_copy::min_u},
    {"mlts", isa_copy::mlt_s},
    {"mltu", isa_copy::mlt_u},
    {"divs", isa_copy::division_s},
    {"divu", isa_copy::division_u},
    {"and", isa_copy::logic_and},
    {"or", isa_copy::logic_or},
    {"xor", isa_copy::logic_xor},
    {"not", isa_copy::logic_not},
};
std::unordered_map<std::string, directives> str_dir_map = {
  {".data", directives::data_directive},
};
std::unordered_map<std::string, register_types> str_reg_map = {
    {"preg0", register_types::preg0},
    {"preg1", register_types::preg1},
    {"preg2", register_types::preg2},
    {"preg3", register_types::preg3},
    {"preg4", register_types::preg4},
    {"preg5", register_types::preg5},
    {"preg6", register_types::preg6},
    {"preg7", register_types::preg7},
    {"preg8", register_types::preg8},
};
static auto determine_token_type(std::string str){
    if (str.size() == 0)
      return token_types::invalid;
    auto str_inst_map_data = str_inst_map.find(str);
    if (str.front() == '.'){
      return token_types::processor_directive;
    }
    else if (str_inst_map_data == str_inst_map.end()) {
      auto str_reg_map_data = str_reg_map.find(str);
      if (str_reg_map_data == str_reg_map.end()){
        // constant
        try {
          std::stoi(str);
          return token_types::constant;
        } catch (...) {
        }
        return token_types::identifier;
      }
      return token_types::reg;
    }
    return token_types::instruction;
}
static bool handle_code_lines(std::string &line, int line_index) {
// treats every token with first index of character as an identifier
  std::string token;
  int column_index = 0;
  token_md ir_token;
  for (size_t l_i = 0; l_i < line.size(); ++l_i) {
    char ch = line.at(l_i);
    if (ch == ' ') {
      auto current_token_type = determine_token_type(token);
      if (current_token_type == token_types::invalid){
        std::cerr << "ERR[line:" << line_index << "&&column:" << column_index + 1 << "]: Invalid token given\n";
        return false;
      }
      ir_token.main_type = current_token_type;
      ir_token.column = column_index;
      ir_token.line = line_index;
      switch(current_token_type){
        case token_types::constant:
        case token_types::identifier:
          // must store the data inside constant_table
          ir_token.sub_type.value_table_index = constant_table.size() - 1;
          break;
        case token_types::instruction:{
          auto instruction = str_inst_map.find(token);
          if (instruction == str_inst_map.end()){
            std::cerr << "CRASH: validated token happened to be invalid\n";
            return false;
          }
          ir_token.sub_type.instruction = instruction->second;
          break;
        }
        case token_types::reg:{
          auto reg_value = str_reg_map.find(token);
          if (reg_value == str_reg_map.end()){
            std::cerr << "CRASH: validated token happened to be invalid\n";
            return false;
          }
          ir_token.sub_type.register_type = reg_value->second;
          break;
        }
        case token_types::processor_directive:{
          auto dir_value = str_dir_map.find(token);
          if (dir_value == str_dir_map.end()){
            std::cerr << "CRASH: validated token happened to be invalid\n";
            return false;
          }
          ir_token.sub_type.directive = dir_value->second;
          break;
        }
        case token_types::invalid:
          std::cerr << "CRASH: invalid token breakthrough\n";
          return false;
      }
      immediate_representation.push_back(ir_token);
      ++column_index;
    } else {
      token += ch;
    }
  }
  return true;
}
bool lexer(std::string &code_address) {
  extract_text_from_file(code_address);
  for (size_t mc_i = 0; mc_i < main_code.size(); ++mc_i) {
    std::string current_line = main_code.at(mc_i);
    std::vector<std::string> tokenized_line;
    std::string token;
    int latest_ram_access = 0;
    bool ram_access = false;
    for (size_t l_i = 0; l_i < current_line.size(); ++l_i){
      char ch = current_line.at(l_i);
      if (ch == ' '){
        if (latest_ram_access - l_i > 1){
          std::cerr << "invalid series of arguments\n";
          return false;
        }
        if (!token.empty()){
          tokenized_line.push_back(token);
          token.clear();
        }
      } else if (ch == '['){
        if (ram_access){
          std::cerr << "nested ram access violates the simplicity\n";
          return false;
        }
        ram_access = true;
        latest_ram_access = l_i;
        if (!token.empty()) {
          tokenized_line.push_back(token);
          tokenized_line.push_back("[");
          token.clear();
        }
      } else if(ch == ']'){
        if (!ram_access){
          std::cerr << "invalid token given\n";
          return false;
        }
        tokenized_line.push_back("]");
        ram_access = false;
      }
      else {
        token += ch;
      }
    }
    bool status = handle_code_lines(main_code.at(mc_i),mc_i + 1);
    if (!status) return false;
  }
  return true;
}
