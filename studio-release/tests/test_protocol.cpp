#include "MCHOSEK99V3Protocol.h"
#include <cassert>
#include <set>
#include <iostream>
using namespace k99v3;
int main() {
    std::set<int> physical;
    for (auto k : Layout) {
        assert(k.slots[0] >= 0);
        for (auto i : k.slots) if (i>=0) {
            assert(i<128);
            assert(physical.insert(i).second);
        }
    }
    assert(physical.size()==101);
    assert(Layout[0].slots[0]==0);
    assert((Layout[70].slots==std::array<int,3>{37,53,61}));
    Frame frame{};
    for (std::size_t k=0;k<KeyCount;++k) {
        SetKey(frame,k,40*(k/25+1),40*((k/5)%5+1),40*(k%5+1));
    }
    // Witness: the eight checksums from the user's actual two-frame
    // diagnostic GIF (first frame), captured via official M HUB.
    constexpr std::array<unsigned,8> checks={30,124,194,208,70,165,67,241};
    Frame assembled{};
    for (std::size_t n=0;n<Offsets.size();++n) {
        unsigned offset=Offsets[n];
        auto p=Packet(frame,offset);
        assert(p.size()==65 && p[0]==0 && p[1]==85 && p[2]==221);
        assert(p[4]==checks[n] && p[5]==54);
        assert((p[6]+256u*p[7])==offset);
        for(unsigned j=0;j<54;++j) assembled[offset+j]=p[9+j];
        assert(p[63]==0&&p[64]==0);
    }
    assert(assembled==frame);
    Frame proof{};
    for(std::size_t k=0;k<KeyCount;++k) SetKey(proof,k,100,30,190);
    SetKey(proof,0,255,190,40);
    assert(proof[0]==255 && proof[1]==190 && proof[2]==40);
    for(int i:Layout[70].slots) assert(proof[3*i]==100);
    std::cout << "PASS: 99 keys/101 LED slots, 8 exact captured checksums, frame assembly, Esc direct frame\n";
}
