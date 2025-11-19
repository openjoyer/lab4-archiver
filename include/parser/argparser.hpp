#pragma once
#include <cstddef> 
#include <string>
#include <vector>

namespace nargparse {

const int kNargsZeroOrMore = 0;
const int kNargsOneOrMore  = 1;
const int kNargsOptional   = 2;
const int kNargsRequired   = 3;

enum ArgType {
    kInt,
    kFloat,
    kString,
    kFlag
};

struct Argument {
    Argument* next;

    std::string short_name;
    std::string long_name;
    std::string positional_name;
    std::string help_message;

    void* value_ptr;
    ArgType type;
    int nargs;

    bool is_flag;

    bool (*validator)(const std::string&);

    std::vector<std::string> values;
};

struct ArgumentParser {
    std::string program_name;
    Argument* head;
    Argument* tail;
};

ArgumentParser CreateParser(std::string program_name);
void FreeParser(ArgumentParser& parser);

void AddFlag(ArgumentParser& parser,
             std::string short_name,
             std::string long_name,
             bool* dest,
             std::string description,
             bool default_value = false);

void AddHelp(ArgumentParser& parser);

void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name,
                 std::string* dest, std::string positional_name, int nargs,
                 bool (*validator)(const std::string&), std::string desc, bool flag);

void AddArgument(ArgumentParser& parser, 
        std::string* dest,
        std::string name, 
        int nargs = kNargsRequired, 
        bool (*validator)(const std::string&) = nullptr, 
        std::string help_message = "");

void AddArgument(ArgumentParser& parser, 
        std::string short_flag,
        std::string long_flag,
        std::string* dest,
        std::string name,
        int nargs = kNargsRequired,
        bool (*validator)(const std::string&) = nullptr, 
        std::string help_message = "");

bool Parse(ArgumentParser& parser, int argc, const char** argv);
bool Parse(ArgumentParser& parser, int argc, char** argv);

void PrintHelp(ArgumentParser& parser);

int GetRepeatedCount(ArgumentParser& parser, std::string name);

bool GetRepeated(ArgumentParser& parser, std::string name, int index, std::string* output);

} // namespace nargparse2