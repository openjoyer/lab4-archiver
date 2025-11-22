#pragma once
#include <string>
#include <vector>

namespace nargparse {

struct Argument {
    std::string short_name;
    std::string long_name;
    std::string positional_name;
    void* value_ptr;
    bool is_flag;
    std::vector<std::string> values;
    Argument* next;
};

struct ArgumentParser {
    Argument* head;
    Argument* tail;
};

ArgumentParser CreateParser();
void FreeParser(ArgumentParser& parser);

void AddFlag(ArgumentParser& parser, std::string short_name, std::string long_name, bool* dest);
void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name, std::string* dest, std::string positional);
void AddArgument(ArgumentParser& parser, std::string* dest, std::string name);

bool Parse(ArgumentParser& parser, int argc, char** argv);
std::vector<std::string> GetRepeated(ArgumentParser& parser, std::string name);

} // namespace nargparse