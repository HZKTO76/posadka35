// Профиль эмали шести машин. --factory печатает заводские RGB для сверки с P35M.
#include "../Source/Posadka35/PosadkaFleetPaint.h"
#include <cassert>
#include <iostream>
#include <limits>

using PosadkaLacquer::FleetPaint;
using PosadkaLacquer::Mix;

// Пересчитываем сумму для проверки ошибок формата и диапазонов
// независимо от обычного обнаружения испорченных байтов.
static std::string Signed(std::string Text)
{
    std::uint32_t Sum=2166136261u;
    for (unsigned char B:Text) Sum=(Sum^B)*16777619u;
    return Text+"end "+std::to_string(Sum)+"\n";
}

int main(int Count,char** Args)
{
    static_assert(FleetPaint::Factory(-1)==-1 && FleetPaint::Factory(7)==-1);
    static_assert(FleetPaint::Factory(0)==PosadkaLacquer::Colors[0].RGB);
    FleetPaint F;
    const auto Empty=F.Encode();
    assert(!Empty.empty() && Empty.size()<=FleetPaint::MaxBytes);
    F.Saved[0]={1234567,{1,2,3}};
    assert(F.Encode()==Empty);
    F.Saved[1]={0};
    F.Saved[2]={-1,{100,0,45}};
    F.Saved[3]={0xffffff,{0,100,0}};
    F.Saved[4]={0x090306,{75,68,100}};
    F.Saved[5]={-1,{0,0,0}};
    F.Saved[6]={0x102030};
    const auto Good=F.Encode();
    assert(Good==Signed("P35FLEET 1\nklassik 0 -1 -1 -1\nklin -1 100 0 45\ntorp 16777215 0 100 0\n"
                        "partner 590598 75 68 100\ngranit -1 0 0 0\ndps 1056816 -1 -1 -1\n"));

    FleetPaint Loaded;
    Loaded.Saved[0]={0xabcdef,{33,33,33}};
    const Mix Hero=Loaded.Saved[0];
    assert(Loaded.Restore(Good) && Loaded.Saved[0]==Hero);
    assert(Loaded.Encode()==Good);
    assert(Loaded.Restore(Empty));
    for (int I=1;I<7;++I) assert(Loaded.Saved[I].Empty());
    assert(Loaded.Saved[0]==Hero);
    for (int I=1;I<7;++I)
    {
        Loaded.Saved[I]={0xffffff,{100,100,100}};
        for (Mix Invalid:{Mix{-2},Mix{0x1000000},Mix{0,{100,-1,1}},Mix{-1,{-1,-1,0}},
                          Mix{1,{101,1,1}},Mix{2,{0,0,-2}},Mix{std::numeric_limits<int>::max()}})
        {
            auto Bad=F;
            Bad.Saved[I]=Invalid;
            assert(Bad.Encode().empty());
        }
    }
    const auto Largest=Loaded.Encode();
    assert(!Largest.empty() && Largest.size()<=FleetPaint::MaxBytes && Loaded.Restore(Largest));
    const auto Unchanged=Loaded.Saved;
    const auto Reject=[&](const std::string& Bad)
    {
        assert(!Loaded.Restore(Bad) && Loaded.Saved==Unchanged);
    };
    for (std::size_t I=0;I<Good.size();++I)
    {
        Reject(Good.substr(0,I));
        for (int Bit=0;Bit<8;++Bit)
        {
            auto Broken=Good;
            Broken[I]^=char(1<<Bit);
            Reject(Broken);
        }
    }
    Reject(Good+"\n");
    Reject(Good+char(0));
    Reject(Good+Good);
    Reject(std::string(FleetPaint::MaxBytes+1,'0'));
    const auto Payload=Good.substr(0,Good.find("end "));
    const auto Line=Payload.find("klassik ");
    const auto Next=Payload.find("klin ");
    for (auto Row:{"","sarai 0 -1 -1 -1","klin 0 -1 -1 -1","klassik 16777216 -1 -1 -1",
                   "klassik -2 -1 -1 -1","klassik 0 -1 -1 0","klassik 0 0 101 0","klassik 0 0 100 -1",
                   "klassik -0 -1 -1 -1","klassik 0 000 0 0","klassik +1 -1 -1 -1","klassik 1 1 1",
                   "klassik  0 -1 -1 -1","klassik 4294967296 -1 -1 -1","klassik 1 0 0 0 0"})
        Reject(Signed(Payload.substr(0,Line)+Row+"\n"+Payload.substr(Next)));
    Reject(Signed("P35FLEET 2\n"+Payload.substr(Line)));
    Reject(Signed(Payload+"dps -1 -1 -1 -1\n"));
    Reject(Signed(Payload.substr(0,Payload.find("dps "))));
    assert(Loaded.Restore(Good) && Loaded.Saved[0]==Hero);
    for (int I=1;I<7;++I) assert(Loaded.Saved[I]==F.Saved[I]);

    if (Count==2 && std::string_view(Args[1])=="--factory")
    {
        for (int I=0;I<7;++I)
            std::cout<<PosadkaFleet::Cabin(I).Id<<' '<<FleetPaint::Factory(I)<<'\n';
    }
    else std::cout<<"FleetPaint OK: 6 models, partial mixes, atomic restore, "<<Largest.size()<<" bytes max\n";
}
