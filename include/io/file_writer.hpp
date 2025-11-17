#pragma once
#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

class Writer {
public:
    virtual ~Writer() = default;

    // virtual void OpenFile(std::string path) = 0;
    // virtual void WriteHeader(std::string encoded_header) = 0;
    virtual void Write(const std::vector<uint8_t>& buffer) = 0;
    virtual size_t GetPos() = 0;
};

class ArchiveWriter : public Writer {
public:
    // void OpenFile(std::string path) override;
    // void WriteHeader(std::string encoded_header) override;
    void Write(const std::vector<uint8_t>& buffer) override;
    size_t GetPos() override;

    ArchiveWriter() = default;
    ArchiveWriter(std::string path);
    ~ArchiveWriter() override;
private:
    std::ofstream out;
    static const size_t kBufferSize = 4096;
};

class FileWriter : public Writer {
public:
    // void OpenFile(std::string path) override;
    // void WriteHeader(std::string encoded_header) override;
    void Write(const std::vector<uint8_t>& buffer) override;
    size_t GetPos() override;

    FileWriter() = default;
    FileWriter(std::string path);
    ~FileWriter() override;
private:
    std::ofstream out;
    static const size_t kBufferSize = 4096;
};

template<typename T>
class WriterFactory {
public:
    static std::unique_ptr<T> Create(std::string path) {
        std::unique_ptr<T> t = std::make_unique<T>(path);
        return t;
    }
};