#pragma once
// Fixture-only literal bytes from the sealed October22 core/historical client.
// Production native code reads these addresses through checked live storage.
template<class Storage>void seed_native_constants(Storage& fixture){
    fixture.map(0x42050000u,0xB0000u);
    fixture.map(0x10D2D000u,0x3000u);
    fixture.put(0x10D2DC9Cu,0x34000000u);
    fixture.put(0x10D2DFD0u,0x3F000000u);
    fixture.put(0x10D2E170u,0x3F800000u);
    fixture.put(0x10D2E338u,0x33333333u);
    fixture.put(0x10D2E33Cu,0x3FC33333u);
    fixture.put(0x10D2E4E8u,0x91D14E3Cu);
    fixture.put(0x10D2E4ECu,0x3FEFFE5Cu);
    fixture.put(0x10D2E518u,0x66666666u);
    fixture.put(0x10D2E51Cu,0x3FF26666u);
    fixture.put(0x10D2E9C4u,0x42C80000u);
    fixture.put(0x10D2F780u,0x7FFFFFFFu);
    fixture.put(0x10D2F784u,0x7FFFFFFFu);
    fixture.put(0x10D2F788u,0x7FFFFFFFu);
    fixture.put(0x10D2F78Cu,0x7FFFFFFFu);
    fixture.put(0x4205A540u,0x7FFFFFFFu);
    fixture.put(0x4205A544u,0x7FFFFFFFu);
    fixture.put(0x4205A548u,0x7FFFFFFFu);
    fixture.put(0x4205A54Cu,0x7FFFFFFFu);
    fixture.put(0x4205A554u,0x3F800000u);
    fixture.put(0x4205A560u,0x80000000u);
    fixture.put(0x4205A564u,0x80000000u);
    fixture.put(0x4205A568u,0x80000000u);
    fixture.put(0x4205A56Cu,0x80000000u);
    fixture.put(0x4205A5C4u,0x00000000u);
    fixture.put(0x4205A5CCu,0x34000000u);
    fixture.put(0x4205A9FCu,0x3E4CCCCDu);
    fixture.put(0x4205AA00u,0x3A83126Fu);
    fixture.put(0x4205AC84u,0x40A00000u);
    fixture.put(0x4205AEB0u,0x40400000u);
    fixture.put(0x4206D040u,0x3C8EFA35u);
    fixture.put(0x4206DA70u,0xC0800000u);
    fixture.put(0x4206F178u,0x41300000u);
    fixture.put(0x420EF240u,0x3A83126Fu);
    fixture.put(0x420EF244u,0x3A83126Fu);
    fixture.put(0x420EF248u,0x00000000u);
    fixture.put(0x420EF24Cu,0x00000000u);
    fixture.put(0x420EF250u,0x44610000u);
}
