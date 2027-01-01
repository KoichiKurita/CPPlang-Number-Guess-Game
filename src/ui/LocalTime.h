#pragma once

#include <cstdint>
#include <string>

// UNIX 時間を、この PC のタイムゾーンの「YYYY-MM-DD HH:MM」に変換する（画面に表示するため）。
// 変換できない値なら "-" を返す。
std::string formatLocalTime(std::int64_t unixSeconds);
