#include <cstdint>
#include <string>

struct FileHeader {
    uint32_t name_size;
    std::string name;
    uint32_t file_size;
};
