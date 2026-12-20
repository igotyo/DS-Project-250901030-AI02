#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <stdexcept>
#include <limits>

enum class Channel : std::uint8_t { SMS, EMAIL, APP };
enum class Status : std::uint8_t { ACTIVE, USED, REVOKED };
struct Record {
    std::uint64_t otp_id{}, user_id{};
    std::uint32_t code{}; // numeric 0..999999; CSV and CLI format as exactly six digits
    std::int64_t issued_ts{}, expiry_ts{};
    Channel channel{Channel::SMS};
    Status status{Status::ACTIVE};
};
inline std::uint64_t parseUnsigned(const std::string& s) {
    if (s.empty() || s.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("Expected unsigned integer: " + s);
    return std::stoull(s);
}
inline std::int64_t parseTime(const std::string& s) {
    auto u = parseUnsigned(s);
    if (u > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
        throw std::runtime_error("Timestamp out of range");
    return static_cast<std::int64_t>(u);
}
inline std::uint32_t parseCode(const std::string& s) {
    if (s.size() != 6) throw std::runtime_error("OTP code must contain six digits");
    return static_cast<std::uint32_t>(parseUnsigned(s));
}
inline Channel parseChannel(const std::string& s) {
    if (s=="SMS") return Channel::SMS;
    if (s=="EMAIL") return Channel::EMAIL;
    if (s=="APP") return Channel::APP;
    throw std::runtime_error("Invalid channel: " + s);
}
inline Status parseStatus(const std::string& s) {
    if (s=="ACTIVE") return Status::ACTIVE;
    if (s=="USED") return Status::USED;
    if (s=="REVOKED") return Status::REVOKED;
    throw std::runtime_error("Invalid status: " + s);
}
inline bool validRecord(const Record& r) {
    return r.code <= 999999 && r.issued_ts >= 0 && r.expiry_ts >= r.issued_ts &&
        r.expiry_ts-r.issued_ts >= 30 && r.expiry_ts-r.issued_ts <= 600 &&
        static_cast<unsigned>(r.channel) <= 2 && static_cast<unsigned>(r.status) <= 2;
}
