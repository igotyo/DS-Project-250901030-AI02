#pragma once
#include "record.hpp"
enum class VerifyResult { VALID, INVALID, EXPIRED, NOT_FOUND };
inline const char* resultName(VerifyResult r) {
    switch(r) {
        case VerifyResult::VALID: return "VALID";
        case VerifyResult::INVALID: return "INVALID";
        case VerifyResult::EXPIRED: return "EXPIRED";
        case VerifyResult::NOT_FOUND: return "NOT_FOUND";
    }
    return "UNKNOWN";
}
class OtpStore {
public:
    virtual ~OtpStore() = default;
    // False = invalid record or duplicate existing ID (including used/revoked).
    virtual bool issue(const Record& r) = 0;
    virtual VerifyResult verify(std::uint64_t id, std::uint32_t code, std::int64_t now) = 0;
    virtual bool revoke(std::uint64_t id) = 0;
    virtual std::size_t sweep(std::int64_t now) = 0;
    virtual std::size_t size() const = 0;
    virtual std::size_t memoryBytes() const = 0;
protected:
    static VerifyResult check(Record* r,std::uint32_t code,std::int64_t now) {
        if (!r) return VerifyResult::NOT_FOUND;
        if (r->expiry_ts <= now) return VerifyResult::EXPIRED;
        if (r->status != Status::ACTIVE || r->code != code || now < r->issued_ts)
            return VerifyResult::INVALID;
        r->status=Status::USED; // successful OTP is consumed exactly once
        return VerifyResult::VALID;
    }
    static bool markRevoked(Record* r) {
        if (!r || r->status != Status::ACTIVE) return false;
        r->status=Status::REVOKED; return true;
    }
};
