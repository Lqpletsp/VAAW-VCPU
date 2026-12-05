#include "compiler/compiler.hpp"
#include "lexer/tokenizer.hpp"
#include <iostream>
#include <string>
int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cout << "invalid execution format\n";
    std::cout << "expected: <executable name> <file VAAWEMBLY address>\n";
    return 1;
  }
  std::string file_address(argv[1]);
  if (!lexer(file_address))
    return 1;
  std::cout << "lexer complete\n";
  if (!create_machine_code()) {
    return 1;
  }
  std::cout << "compilation complete\n";
  return 0;
}