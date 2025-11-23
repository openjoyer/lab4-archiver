#include "../../include/parser/argparser.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace nargparse {

ArgumentParser CreateParser() {
    return {nullptr, nullptr};
}

void FreeParser(ArgumentParser& parser) {
    while (parser.head) {
        Argument* next = parser.head->next;
        delete parser.head;
        parser.head = next;
    }
}

static void Append(ArgumentParser& parser, Argument* arg) {
    if (parser.tail) {
        parser.tail->next = arg;
    } else {
        parser.head = arg;
    }
    parser.tail = arg;
    arg->next = nullptr;
}

void AddFlag(ArgumentParser& parser, std::string short_name, std::string long_name, bool* dest) {
    *dest = false;
    Argument* arg = new Argument{short_name, long_name, "", dest, true, {}, nullptr};
    Append(parser, arg);
}

void AddArgument(ArgumentParser& parser, std::string short_name, std::string long_name, std::string* dest, std::string positional) {
    Argument* arg = new Argument {};
    arg->short_name = short_name;
    arg->long_name = long_name;
    arg->positional_name = positional;
    arg->is_flag = false;
    arg->value_ptr = dest;
    arg->values = {};
    arg->next = nullptr;
    Append(parser, arg);
}

void AddArgument(ArgumentParser& parser, std::string* dest, std::string name) {
    AddArgument(parser, "", "", dest, name);
}

static Argument* Find(ArgumentParser& parser, const std::string& token) {
    Argument* a = parser.head;
    while (a != nullptr) {
        if (a->short_name == token || a->long_name == token ||
            (!a->short_name.empty() && token.find(a->short_name + "=") == 0) ||
            (!a->long_name.empty() && token.find(a->long_name + "=") == 0)) {
            return a;
        }
        a = a->next;
    }
    return nullptr;
}

static Argument* FindPositional(ArgumentParser& parser) {
    Argument* a = parser.head;
    while (a != nullptr) {
        if (a->short_name.empty() && a->long_name.empty()) {
            return a;
        }
        a = a->next;
    }
    return nullptr;
}

static std::string GetValue(const std::string& token, int& i, int argc, char** argv) {
    size_t eq = token.find('=');
    return (eq != std::string::npos) ? token.substr(eq + 1) : (i + 1 < argc) ? argv[++i] : "";
}

bool Parse(ArgumentParser& parser, int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string token = argv[i];
        Argument* arg = nullptr;
        
        if (!token.empty() && token[0] == '-') {
            arg = Find(parser, token);
            if (!arg) return false;
            
            if (arg->is_flag) {
                *static_cast<bool*>(arg->value_ptr) = true;
                continue;
            }
            
            std::string value = GetValue(token, i, argc, argv);
            if (value.empty()) return false;
            
            arg->values.push_back(value);
            if (arg->values.size() == 1) {
                *static_cast<std::string*>(arg->value_ptr) = value;
            }
        } else {
            arg = FindPositional(parser);
            if (!arg) return false;
            arg->values.push_back(token);
        }
    }
    return true;
}

std::vector<std::string> GetRepeated(ArgumentParser& parser, std::string name) {
    for (Argument* a = parser.head; a; a = a->next) {
        if (a->positional_name == name || a->short_name == name || a->long_name == name) {
            return a->values;
        }
    }
    return {};
}

} // namespace nargparse