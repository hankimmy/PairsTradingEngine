#pragma once
#include <string>

namespace pairs { struct Series; }
namespace ohlcv {
pairs::Series read_close_only(const std::string& path);
}

