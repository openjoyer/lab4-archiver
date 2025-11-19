#include "../../include/parser/argparser.hpp"
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cstdio>
#include <string>
#include <iostream>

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
           (token == curr->short_name || 
            (token.find(curr->short_name + "=") == 0))) {
            return curr;
        }
        if(!curr->long_name.empty() && 
           (token == curr->long_name || 
            (token.find(curr->long_name + "=") == 0))) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

static Argument* FindPositionalArgument(ArgumentParser& parser) {
    Argument* curr = parser.head;
    while(curr != nullptr) {
        if(curr->long_name.empty() && curr->short_name.empty() && 
            (curr->values.empty() || 
            curr->nargs == kNargsZeroOrMore || 
            curr->nargs == kNargsOneOrMore)) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

static void DeleteArg(Argument* arg) {
    delete arg;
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
        DeleteArg(curr);
        curr = next;
    }
}

static Argument* CreateArgument() {
    Argument* arg = new Argument;
    arg->next = nullptr;

    arg->short_name = "";
    arg->long_name = "";
    arg->positional_name = "";
    arg->help_message = "";

    arg->value_ptr = nullptr;
    arg->type = kString;
    arg->nargs = kNargsRequired;
    arg->is_flag = false;

    arg->validator = nullptr;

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

void AddFlag(ArgumentParser& parser, std::string short_name, std::string long_name,
             bool* dest, std::string help_message, bool default_value) {
    Argument* a = CreateArgument();
    a->short_name = short_name;
    a->long_name = long_name;
    a->help_message = help_message;
    a->value_ptr = dest;
    a->type = kFlag;
    a->is_flag = true;
    a->nargs = kNargsOptional;

    *dest = default_value;

    AppendArgument(parser, a);
}

void AddHelp(ArgumentParser& parser) {
    static bool dummy;
    AddFlag(parser, "-h", "--help", &dummy, "Show help");
}

static void AppendValue(Argument* arg, std::string v) {
    arg->values.push_back(v);
}

static std::string ExtractArgumentValue(const std::string& token, int& i, int argc, const char** argv) {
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
    if(arg->validator && !arg->validator(value)) return false;
    AppendValue(arg, value);
    if(arg->values.size() == 1) {
        *static_cast<std::string*>(arg->value_ptr) = value;
    }
    return true;
}

static bool ParseNamedArgument(ArgumentParser& parser, const std::string& token, int& i, int argc, const char** argv) {
    Argument* arg = FindArgumentByToken(parser, token);
    if(!arg) {
        return false;
    }
    if(arg->is_flag) {
        *static_cast<bool*>(arg->value_ptr) = true;
        return true;
    }

    if (arg->nargs == kNargsRequired && arg->values.size() > 0) {
        return false;
    }

    std::string value = ExtractArgumentValue(token, i, argc, argv);
    if(value.empty()) {
        if(arg->nargs == kNargsRequired || arg->nargs == kNargsOneOrMore) {
            return false;
        }
        return true;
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

static bool CheckRequiredArguments(ArgumentParser& parser) {
    Argument* a = parser.head;
    while(a != nullptr) {
        if (a->nargs == kNargsRequired && a->values.size() == 0) {
            return false;
        }
        if (a->nargs == kNargsOneOrMore && a->values.size() == 0) {
            return false;
        }
        a = a->next;
    }
    return true;
}

bool Parse(ArgumentParser& parser, int argc, const char** argv) {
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
    return CheckRequiredArguments(parser);
}

bool Parse(ArgumentParser& parser, int argc, char** argv) {
    return Parse(parser, argc, const_cast<const char**>(argv));
}

void PrintHelp(ArgumentParser& parser) {
    printf("Usage: %s [options]\n", parser.program_name.c_str());
    Argument* curr = parser.head;
    while(curr != nullptr) {
        printf("  %s %s\t%s\n", curr->short_name.c_str(),
                                curr->long_name.c_str(),
                                curr->help_message.c_str());
        curr = curr->next;
    }
}

int GetRepeatedCount(ArgumentParser& parser, std::string name) {
    Argument* a = FindArgumentByName(parser, name);
    if (!a) return 0;
    return a->values.size();
}

bool GetRepeated(ArgumentParser& parser, std::string name, int index, std::string* output) {
    Argument* a = FindArgumentByName(parser, name);
    if (!a || index < 0 || index >= static_cast<int>(a->values.size())) return false;

    *output = a->values[index];
    return true;
}

void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name,
                 std::string* dest, std::string positional_name, int nargs,
                 bool (*validator)(const std::string&), std::string help_message, bool flag) {
    Argument* a = CreateArgument();
    a->short_name = short_name;
    a->long_name = long_name;
    a->positional_name = positional_name;
    a->help_message = help_message;
    a->nargs = nargs;
    a->value_ptr = dest;
    a->validator = validator;

    AppendArgument(parser, a);
}

void AddArgument(ArgumentParser& parser, 
        std::string* dest,
        std::string name, 
        int nargs, 
        bool (*validator)(const std::string&),
        std::string help_message) {
    AddArgument(parser, "", "",
                dest, name, nargs,
                validator, help_message, false);
}

void AddArgument(ArgumentParser& parser, 
        std::string short_flag,
        std::string long_flag,
        std::string* dest,
        std::string name,
        int nargs,
        bool (*validator)(const std::string&), 
        std::string help_message) {
    AddArgument(parser, short_flag, long_flag,
                dest, name, nargs,
                validator, help_message, false);
}

} // namespace nargparse