// Independent allocation-balance test for store lifetimes; not a replacement for LSan.
#include "../src/stores.hpp"
#include <cassert>
#include <cstdlib>
#include <new>
#include <iostream>

static std::size_t live=0;
#if defined(__GNUC__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE
#endif
NOINLINE void* operator new(std::size_t n) {
    if(void* p=std::malloc(n?n:1)) {++live; return p;}
    throw std::bad_alloc();
}
NOINLINE void* operator new[](std::size_t n) {return ::operator new(n);}
NOINLINE void operator delete(void* p) noexcept {if(p) {assert(live>0); --live; std::free(p);}}
NOINLINE void operator delete[](void* p) noexcept {::operator delete(p);}
NOINLINE void operator delete(void* p,std::size_t) noexcept {::operator delete(p);}
NOINLINE void operator delete[](void* p,std::size_t) noexcept {::operator delete(p);}

int main() {
    for (const char* name: {"list","hash","heap"}) {
        const auto before=live;
        {
            auto store=makeStore(name);
            for (unsigned i=0;i<2048;++i)
                assert(store->issue({i,i,123456,100,100+(i%2?30:600),Channel::APP,Status::ACTIVE}));
            assert(store->sweep(130)==1024);
            for (unsigned i=2048;i<4096;++i)
                assert(store->issue({i,i,123456,200,230,Channel::APP,Status::ACTIVE}));
            assert(store->sweep(230)==2048);
            // Destroy non-empty stores: residual nodes or arrays must also be released.
        }
        assert(live==before);
    }
    std::cout<<"PASS: allocation balance after resize, purge and destruction\n";
}
