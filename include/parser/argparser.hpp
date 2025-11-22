#pragma once
#include <cstddef> 
#include <string>
#include <vector>

namespace nargparse {

struct Argument {
    Argument* next;

    std::string short_name;
    std::string long_name;
    std::string positional_name;
    void* value_ptr;
    bool is_flag;

    std::vector<std::string> values;
};

struct ArgumentParser {
    std::string program_name;
    Argument* head;
    Argument* tail;
};

ArgumentParser CreateParser(std::string program_name);
void FreeParser(ArgumentParser& parser);

void AddFlag(ArgumentParser& parser,std::string short_name, std::string long_name, bool* dest);

void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name,
                 std::string* dest, std::string positional_name, bool flag);

void AddArgument(ArgumentParser& parser, std::string* dest, std::string name);

void AddArgument(ArgumentParser& parser, 
        std::string short_flag,
        std::string long_flag,
        std::string* dest,
        std::string name);

bool Parse(ArgumentParser& parser, int argc, char** argv);


std::vector<std::string> GetRepeated(ArgumentParser& parser, std::string name);

} // namespace nargparse