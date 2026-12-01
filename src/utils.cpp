#include <ctime>

#include <DateTime.h>
#include <fstream>
#include "utils.h"

time_t utils::to_unix_timestamp(const libsgp4::DateTime& dt) {
    std::tm tm{};
    tm.tm_year = dt.Year() - 1900;  // years since 1900
    tm.tm_mon  = dt.Month() - 1;    // months since January [0,11]
    tm.tm_mday = dt.Day();
    tm.tm_hour = dt.Hour();
    tm.tm_min  = dt.Minute();
    tm.tm_sec  = static_cast<int>(dt.Second());
    tm.tm_isdst = 0;                // UTC

    return timegm(&tm);              // converts UTC → Unix epoch
}

std::string utils::read_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file: " + filename);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
