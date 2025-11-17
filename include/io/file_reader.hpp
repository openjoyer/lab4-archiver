#pragma once
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <memory>
#include <vector>

class Reader {
public:
    virtual ~Reader() = default;
    
    virtual std::vector<uint8_t> Read() = 0;
    virtual std::vector<uint8_t> Read(size_t bytes) = 0;
    virtual void SkipBytes(size_t count) = 0;
    virtual size_t GetFileSize() = 0;
    virtual size_t GetPos() = 0;
    virtual bool IsEof() = 0;
};

class FileReader : public Reader {
public:
    std::vector<uint8_t> Read() override;
    std::vector<uint8_t> Read(size_t bytes) override;
    void SkipBytes(size_t count) override;
    size_t GetFileSize() override;
    size_t GetPos() override;
    bool IsEof() override;
    
    FileReader() = delete;
    FileReader(const std::string& path);
    ~FileReader() override;
private:
    std::ifstream in;
    inline static const size_t kBufferSize = 4096;
    char buffer[kBufferSize];
    bool is_eof;
    size_t file_size;
};

class ArchiveReader : public Reader {
public:
    std::vector<uint8_t> Read() override;
    std::vector<uint8_t> Read(size_t bytes) override;
    void SkipBytes(size_t count) override;
    size_t GetFileSize() override;
    size_t GetPos() override;
    bool IsEof() override;

    ArchiveReader() = delete;
    ArchiveReader(const std::string& path);
    ~ArchiveReader() override;
private:
    std::ifstream in;
    inline static const size_t kBufferSize = 4096;
    char buffer[kBufferSize];
    bool is_eof;
    size_t file_size;
};

template<typename T>
class ReaderFactory {
public:
    static std::unique_ptr<T> Create(std::string path) {
        std::unique_ptr<T> t = std::make_unique<T>(path);
        return t;
    }
};