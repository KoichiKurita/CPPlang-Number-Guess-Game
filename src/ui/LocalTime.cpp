#include "ui/LocalTime.h"

#include <array>
#include <cstddef>
#include <ctime>

std::string formatLocalTime(std::int64_t unixSeconds) {
    const auto time = static_cast<std::time_t>(unixSeconds);
    std::tm local{};
    // std::localtime は内部の領域を使い回すので、結果を自分の変数に書き込む版を使う。
    // 関数の名前と引数の順番は、Windows とそれ以外で異なる
#ifdef _WIN32
    const bool converted = localtime_s(&local, &time) == 0;
#else
    const bool converted = localtime_r(&time, &local) != nullptr;
#endif
    if (!converted) {
        return "-";
    }

    std::array<char, 32> buffer{};
    const std::size_t length =
        std::strftime(buffer.data(), buffer.size(), "%Y-%m-%d %H:%M", &local);
    return std::string(buffer.data(), length);
}
