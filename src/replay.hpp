#pragma once
#include "csv.hpp"
#include "otp_store.hpp"
inline std::uint64_t apply(OtpStore& s,const Operation& o) {
    switch(o.kind) {
        case Op::ISSUE: return s.issue(o.record);
        case Op::VERIFY: return static_cast<std::uint64_t>(s.verify(o.record.otp_id,o.record.code,o.now));
        case Op::REVOKE: return s.revoke(o.record.otp_id);
        case Op::SWEEP: return s.sweep(o.now);
    }
    throw std::runtime_error("Unknown operation");
}
