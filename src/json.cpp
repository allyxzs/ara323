// | Codificação JSON manual (sem biblioteca externa).
#include "json.h"

#include <cmath>
#include <sstream>

namespace ara323 {

std::string jsonEscape(const std::string& s) {
    std::string out = "\"";
    const char* hex = "0123456789abcdef";
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < ' ') {
                    unsigned u = static_cast<unsigned char>(c);
                    out += "\\u00";
                    out += hex[(u >> 4) & 0xF];
                    out += hex[u & 0xF];
                } else {
                    out += c;
                }
        }
    }
    out += "\"";
    return out;
}

std::string fmtNum(double x) {
    if (std::isnan(x) || std::isinf(x)) return "null";
    double r = std::round(x);
    if (x == r && std::fabs(x) < 1e15) {
        std::ostringstream oss;
        oss << static_cast<long long>(r);
        return oss.str();
    }
    std::ostringstream oss;
    oss << x;
    return oss.str();
}

std::string join(const std::string& sep,
                 const std::vector<std::string>& parts) {
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += sep;
        out += parts[i];
    }
    return out;
}

std::string jsonDoubles(const std::vector<double>& xs) {
    std::vector<std::string> parts;
    for (double v : xs) parts.push_back(fmtNum(v));
    return "[" + join(",", parts) + "]";
}

std::string jsonStrings(const std::vector<std::string>& xs) {
    std::vector<std::string> parts;
    for (const std::string& s : xs) parts.push_back(jsonEscape(s));
    return "[" + join(",", parts) + "]";
}

}  // namespace ara323
