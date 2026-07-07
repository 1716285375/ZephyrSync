#pragma once

#include <fstream>
#include <string>
#include <vector>
#include <sstream>

namespace zephyr::metrics {

class CsvWriter {
public:
    explicit CsvWriter(const std::string& path) : file_(path) {
        file_ << std::fixed;
    }

    ~CsvWriter() { if (file_.is_open()) file_.close(); }

    void write_header(const std::vector<std::string>& columns) {
        write_row(columns);
    }

    void write_row(const std::vector<std::string>& values) {
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i > 0) file_ << ',';
            file_ << values[i];
        }
        file_ << '\n';
    }

    void flush() { file_.flush(); }
    [[nodiscard]] bool is_open() const noexcept { return file_.is_open(); }

private:
    std::ofstream file_;
};

}  // namespace zephyr::metrics
