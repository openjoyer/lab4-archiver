#include "../../include/parser/argparser.hpp"
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cstdio>
#include <string>
#include <iostream>
#include <vector>

namespace nargparse {

static Argument* FindArgumentByName(ArgumentParser& parser, const std::string& name) {
    Argument* curr = parser.head;
    while (curr) {
        if (curr->positional_name == name ||
            curr->short_name == name ||
            curr->long_name == name) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

static Argument* FindArgumentByToken(ArgumentParser& parser, const std::string& token) {
    Argument* curr = parser.head;
    while(curr != nullptr) {
        if(!curr->short_name.empty() && 
           (token == curr->short_name || (token.find(curr->short_name + "=") == 0))) {
            return curr;
        }
        if(!curr->long_name.empty() && 
           (token == curr->long_name || (token.find(curr->long_name + "=") == 0))) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

static Argument* FindPositionalArgument(ArgumentParser& parser) {
    Argument* curr = parser.head;
    while(curr != nullptr) {
        if(curr->long_name.empty() && curr->short_name.empty()) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

ArgumentParser CreateParser(std::string program_name) {
    ArgumentParser parser;
    parser.program_name = program_name;
    parser.head = nullptr;
    parser.tail = nullptr;
    return parser;
}

void FreeParser(ArgumentParser& parser) {
    Argument* curr = parser.head;
    while(curr != nullptr) {
        Argument* next = curr->next;
        delete curr;
        curr = next;
    }
}

static Argument* CreateArgument() {
    Argument* arg = new Argument;
    arg->next = nullptr;

    arg->short_name = "";
    arg->long_name = "";
    arg->positional_name = "";

    arg->value_ptr = nullptr;
    arg->is_flag = false;

    return arg;
}

static void AppendArgument(ArgumentParser& parser, Argument* arg) {
    arg->next = nullptr;
    if(!parser.head) {
       parser.head = arg;
        parser.tail = arg; 
    } else {
        parser.tail->next = arg;
        parser.tail = arg;
    }
}

void AddFlag(ArgumentParser& parser, std::string short_name, std::string long_name, bool* dest) {
    Argument* a = CreateArgument();
    a->short_name = short_name;
    a->long_name = long_name;
    a->value_ptr = dest;
    a->is_flag = true;

    *dest = false;

    AppendArgument(parser, a);
}

static std::string ExtractArgumentValue(const std::string& token, int& i, int argc, char** argv) {
    size_t eq_pos = token.find('=');
    if (eq_pos != std::string::npos) {
        return token.substr(eq_pos + 1);
    }
    if (i + 1 < argc) {
        return std::string(argv[++i]);
    }
    return "";
}

static bool ProcessArgumentValue(ArgumentParser& parser, Argument* arg, const std::string& value) {
    arg->values.push_back(value);
    if(arg->values.size() == 1) {
        *static_cast<std::string*>(arg->value_ptr) = value;
    }
    return true;
}

static bool ParseNamedArgument(ArgumentParser& parser, std::string& token, int& i, int argc, char** argv) {
    Argument* arg = FindArgumentByToken(parser, token);
    if(!arg) {
        return false;
    }
    if(arg->is_flag) {
        *static_cast<bool*>(arg->value_ptr) = true;
        return true;
    }
    std::string value = ExtractArgumentValue(token, i, argc, argv);
    if(value.empty()) {
        return false;
    }
    return ProcessArgumentValue(parser, arg, value);
}

static bool ParsePositionalArgument(ArgumentParser& parser, const std::string& token) {
    Argument* arg = FindPositionalArgument(parser);
    if(!arg) {
        return false;
    }
    bool result = ProcessArgumentValue(parser, arg, token);
    return result;
}

bool Parse(ArgumentParser& parser, int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string token = argv[i];
        bool success = false;

        if(!token.empty() && token[0] == '-') {
            success = ParseNamedArgument(parser, token, i, argc, argv);
        } else {
            success = ParsePositionalArgument(parser, token);
        }
        
        if(!success) {
            std::cout << token << std::endl;
            return false;
        }
    }
    return true;
}
std::vector<std::string> GetRepeated(ArgumentParser& parser, std::string name) {
    Argument* a = FindArgumentByName(parser, name);
    return a->values;
}

void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name,
                 std::string* dest, std::string positional_name, bool flag) {
    Argument* a = CreateArgument();
    a->short_name = short_name;
    a->long_name = long_name;
    a->positional_name = positional_name;
    a->value_ptr = dest;

    AppendArgument(parser, a);
}

void AddArgument(ArgumentParser& parser, 
        std::string* dest,
        std::string name) {
    AddArgument(parser, "", "",
                dest, name,false);
}

void AddArgument(ArgumentParser& parser, 
        std::string short_flag,
        std::string long_flag,
        std::string* dest,
        std::string name) {
    AddArgument(parser, short_flag, long_flag,
                dest, name, false);
}

} // namespace nargparse