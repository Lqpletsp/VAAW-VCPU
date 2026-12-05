#include "../globals.hpp"
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <vector>

static std::vector<std::string> main_code;
std::vector<std::vector<std::string>> tokenized_code;
std::vector<int> constant_table;
std::vector<std::vector<token_md>> immediate_representation;

void debug_function_tokenizer() {
  for (auto &line : tokenized_code) {
    for (auto &token : line) {
      std::cout << token << ' ';
    }
  }
}
static bool extract_text_from_file(std::string &code_file) {
  std::ifstream InFile(code_file);
  if (!InFile.is_open()) {
    std::cerr << "unable to open the intended file: " << code_file << std::endl;
    return false;
  }
  std::string line;
  while (std::getline(InFile, line)) {
    if (line.empty())
      continue;
    if (line.front() == ';')
      continue;
    main_code.push_back(line);
  }
  return true;
}

std::unordered_map<std::string, isa_copy> str_inst_map = {
    {"end", isa_copy::end},         {"set", isa_copy::set_32b},
    {"jmp", isa_copy::jmp},         {"jrmp", isa_copy::jrmp},
    {"adds", isa_copy::add_s},      {"addu", isa_copy::add_u},
    {"mins", isa_copy::min_s},      {"minu", isa_copy::min_u},
    {"mlts", isa_copy::mlt_s},      {"mltu", isa_copy::mlt_u},
    {"divs", isa_copy::division_s}, {"divu", isa_copy::division_u},
    {"and", isa_copy::logic_and},   {"or", isa_copy::logic_or},
    {"xor", isa_copy::logic_xor},   {"not", isa_copy::logic_not},
};

std::unordered_map<std::string, directives> str_dir_map = {
    {".data", directives::data_directive},
};

std::unordered_map<std::string, register_types> str_reg_map = {
    {"preg0", register_types::preg0}, {"preg1", register_types::preg1},
    {"preg2", register_types::preg2}, {"preg3", register_types::preg3},
    {"preg4", register_types::preg4}, {"preg5", register_types::preg5},
    {"preg6", register_types::preg6}, {"preg7", register_types::preg7},
    {"preg8", register_types::preg8},
};

static bool tokenizer() {
  std::cout << "tokenizer\n";
  std::cout << main_code.size() << std::endl;
  for (size_t mc_i = 0; mc_i < main_code.size(); ++mc_i) {
    std::string current_line = main_code.at(mc_i);
    std::vector<std::string> tokenized_line;
    std::string token;
    int latest_ram_access = 0;
    bool ram_access = false;
    for (size_t l_i = 0; l_i < current_line.size(); ++l_i) {
      char ch = current_line.at(l_i);
      if (ch == ' ') {
        if (!token.empty()) {
          tokenized_line.push_back(token);
          token.clear();
        }
      } else if (ch == '[') {
        if (ram_access) {
          std::cerr << "nested ram access violates the simplicity\n";
          return false;
        }
        ram_access = true;
        latest_ram_access = l_i;
        if (!token.empty()) {
          tokenized_line.push_back(token);
          token.clear();
        }
        tokenized_line.push_back("[");
      } else if (ch == ']') {
        if (!ram_access) {
          std::cerr << "invalid token given\n";
          return false;
        }
        if (!token.empty()) {
          tokenized_line.push_back(token);
          token.clear();
        }
        tokenized_line.push_back("]");
        ram_access = false;
      } else {
        token += ch;
      }
    }
    if (!token.empty())
      tokenized_line.push_back(token);
    token.clear();
    if (!tokenized_line.empty())
      tokenized_code.push_back(tokenized_line);
    tokenized_line.clear();
  }
  return true;
}
void debug_ir() {
  for (const auto &line : immediate_representation) {
    for (const auto &token : line) {
      std::cout << (int)token.main_type << ' '
                << (int)token.sub_type.instruction << std::endl;
    }
  }
}
static bool create_immediate_representation() {
  auto determine_token_type = [](std::string str) {
    if (str.size() == 0)
      return token_types::invalid;
    auto str_inst_map_data = str_inst_map.find(str);
    if (str.front() == '.') {
      return token_types::processor_directive;
    } else if (str_inst_map_data == str_inst_map.end()) {
      auto str_reg_map_data = str_reg_map.find(str);
      if (str_reg_map_data == str_reg_map.end()) {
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
  };

  auto handle_code_lines = [&](std::vector<std::string> &line,
                               int line_number) {
    size_t l_i = 0, constant_table_i;
    bool ram_access = false;
    std::vector<token_md> ir_line;
    while (l_i < line.size()) {
      token_md current_token;
      std::string token = line.at(l_i);
      if (token == "[") {
        ram_access = true;
        size_t temp_l_i = l_i;
        if (line.size() - 1 > temp_l_i + 2) {
          print_error_details(line_number, l_i,
                              "incomplete ram access attempt");
          return false;
        }
        ++temp_l_i;
        std::string ram_access_token = line.at(temp_l_i);
        auto ram_access_token_type = determine_token_type(ram_access_token);
        if (ram_access_token_type != token_types::reg &&
            ram_access_token_type != token_types::constant) {
          print_error_details(line_number, l_i,
                              "invalid token type used for the ram access");
          return false;
        }
        ++temp_l_i;
        if (line.at(temp_l_i) != "]") {
          print_error_details(line_number, l_i,
                              "incomplete ram access attempt");
          return false;
        }
        current_token.line = line_number;
        current_token.column = temp_l_i;
        if (ram_access_token_type == token_types::reg) {
          current_token.main_type = token_types::address_reg;
          current_token.sub_type.register_type =
              str_reg_map.at(ram_access_token);
        } else if (ram_access_token_type == token_types::address_const) {
          // must store the constant value in constant_table
          ram_access_token.push_back(std::stoi(ram_access_token));
          current_token.main_type = token_types::constant;
          current_token.sub_type.constant_table_index =
              constant_table.size() - 1;
        }
        ir_line.push_back(current_token);
        l_i = temp_l_i;
      }
      auto type = determine_token_type(token);
      if (type == token_types::invalid) {
        print_error_details(line_number, l_i, "invalid token given");
        return false;
      }
      if ((l_i == 0 && type != token_types::instruction)) {
        print_error_details(line_number, l_i,
                            "instruction must be the first token of a line");
        return false;
      }
      if ((l_i > 0 && type == token_types::instruction)) {
        print_error_details(line_number, l_i,
                            "instruction must be the first token of a line");
        return false;
      }
      switch (type) {
      case token_types::constant: {
        constant_table.push_back(std::stoi(token));
        current_token.sub_type.constant_table_index = constant_table.size() - 1;
        break;
      }
      case token_types::instruction: {
        current_token.sub_type.instruction = str_inst_map.at(token);
        break;
      }
      case token_types::reg: {
        current_token.sub_type.register_type = str_reg_map.at(token);
        break;
      }
      default:
        break;
      }
      current_token.line = line_number;
      current_token.column = l_i;
      current_token.main_type = type;
      ir_line.push_back(current_token);
      ++l_i;
    }
    immediate_representation.push_back(ir_line);
    return true;
  };

  size_t line_num = 0;
  for (auto tokenized_line : tokenized_code) {
    if (!handle_code_lines(tokenized_line, line_num + 1))
      return false;
    ++line_num;
  }
  return true;
}

bool lexer(std::string &code_address) {
  if (!extract_text_from_file(code_address))
    return false;
  if (!tokenizer())
    return false;
  if (!create_immediate_representation())
    return false;
  return true;
}
