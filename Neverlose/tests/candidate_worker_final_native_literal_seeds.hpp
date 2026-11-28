#pragma once
template<class Storage>void seed_parent_bank_literals(Storage& fixture){
    fixture.put(0x4205AF48u,0x3F7FFFFEu);
    fixture.put(0x4206CF18u,0x3F800001u);
    fixture.put(0x4209FBE0u,0x00000000u);
    fixture.put(0x4209FBE4u,0x00000000u);
    fixture.put(0x4209FBE8u,0x00000000u);
    fixture.put(0x4209FBECu,0xFFFFFFFFu);
    fixture.put(0x4206CDC8u,0x00000000u);
    fixture.put(0x4206CDCCu,0x40768000u);
    fixture.put(0x4206CDD0u,0xC3B40000u);
    fixture.put(0x4206CDD4u,0x43340000u);
    fixture.put(0x4206CDD8u,0x43B40000u);
    fixture.put(0x4206CDDCu,0xC3340000u);
}
