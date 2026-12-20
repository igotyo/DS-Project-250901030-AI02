#pragma once
#include "list_store.hpp"
#include "hash_store.hpp"
#include "heap_store.hpp"
#include <memory>
inline std::unique_ptr<OtpStore> makeStore(const std::string& name) {
    if(name=="list") return std::make_unique<ListStore>();
    if(name=="hash") return std::make_unique<HashStore>();
    if(name=="heap") return std::make_unique<HeapStore>();
    throw std::runtime_error("Structure must be list, hash or heap");
}
