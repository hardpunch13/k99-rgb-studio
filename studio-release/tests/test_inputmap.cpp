#include "MCHOSEK99V3InputMap.h"
#include <cassert>
#include <iostream>
using namespace k99v3;
int main(){
    using L=PhysicalLayout;
    assert(KeyForUsage(CanonicalUsage(7,0xe0,L::Mac))==67);
    assert(KeyForUsage(CanonicalUsage(7,0xe2,L::Mac))==68);
    assert(KeyForUsage(CanonicalUsage(7,0xe3,L::Mac))==69);
    assert(KeyForUsage(CanonicalUsage(7,0xe7,L::Mac))==71);
    assert(KeyForUsage(CanonicalUsage(7,0xe4,L::Mac))==73);
    assert(KeyForUsage(CanonicalUsage(7,0xe3,L::Windows))==68);
    assert(KeyForUsage(CanonicalUsage(7,0xe2,L::Windows))==69);
    assert(KeyForUsage(CanonicalUsage(7,0xe6,L::Windows))==71);
    assert(KeyForUsage(CanonicalUsage(7,0x04,L::Mac))==43);
    assert(CanonicalUsage(12,0xffffffff,L::Mac)==0);
    assert(CanonicalUsage(7,0xffffffff,L::Mac)==0);
    assert(KeyForUsage(CanonicalUsage(12,0x70,L::Mac))==1);
    assert(KeyForUsage(CanonicalUsage(12,0x6f,L::Mac))==2);
    assert(KeyForUsage(CanonicalUsage(12,0xb6,L::Mac))==7);
    assert(KeyForUsage(CanonicalUsage(12,0xcd,L::Mac))==8);
    assert(KeyForUsage(CanonicalUsage(12,0xb5,L::Mac))==9);
    assert(KeyForUsage(CanonicalUsage(12,0xe2,L::Mac))==10);
    assert(KeyForUsage(CanonicalUsage(12,0xea,L::Mac))==11);
    assert(KeyForUsage(CanonicalUsage(12,0xe9,L::Mac))==12);
    assert(CanonicalUsage(12,0xea,L::Windows)==0);
    for(unsigned u=0x3a;u<=0x45;++u)assert(KeyForUsage(CanonicalUsage(7,u,L::Mac))==static_cast<int>(u-0x3a+1));
    std::cout<<"Input mapping: physical Mac/Windows modifier LED mapping PASS\n";
}
