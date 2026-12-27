// c++ -std=c++20 -O2 unreal/Tests/FleetRide.cpp -o FleetRide && ./FleetRide
#include "../Source/Posadka35/PosadkaFleetRide.h"
#include <cassert>
#include <iostream>

using PosadkaStance::FleetRide;
using PosadkaStance::Setup;

static std::string Sealed(const std::string& Payload)
{
    return Payload+"end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Payload))+"\n";
}

int main()
{
    FleetRide Source,Restored;
    const auto Empty=Sealed("P35RIDE 1\n");
    assert(Source.Encode()==Empty);
    Source.Saved[0].Value[0]=91;
    assert(Source.Encode()==Empty);
    Source.Saved[17].Value={130,-8,3,5,10,9};
    Source.Saved[18].Value={165,1,0,0,1,2};
    Source.Saved[20].Value={85,0,8,3,12,7};
    const auto Sparse=Source.Encode();
    assert(Sparse==Sealed("P35RIDE 1\nniva 130 -8 3 5 10 9\ndps_niva 165 1 0 0 1 2\nmatiz 85 0 8 3 12 7\n"));
    Restored.Saved[0].Value[0]=81;
    Restored.Saved[1].Value[0]=78;
    assert(Restored.Restore(Sparse) && Restored.Encode()==Sparse);
    assert(Restored.Saved[0].Value[0]==81 && Restored.Saved[1]==Setup{});
    // Старая запись содержала до 20 машин без «Сарая». Проверяем старые
    // ключи и их порядок независимо от содержимого текущего автопарка.
    constexpr const char* OldKeys[]={"klassik","klin","torp","partner","granit","dps",
        "vaz2111","natasha","vaz2131","vaz2105","vaz2107","vaz2108","vaz21099","vaz2110",
        "vaz2115","vaz2112","niva","dps_niva","dps_sport","matiz"};
    constexpr int OldCount=int(std::size(OldKeys));
    std::string OldFile="P35RIDE 1\n";
    for (int I=1;I<PosadkaLineup::Count;++I)
    {
        assert(Restored.Saved[I]==Source.Saved[I]);
        const int J=(I-1)%20+1;
        Source.Saved[I].Value={50+I,J-10,J,20-J,J-1,21-J};
        assert(Source.Saved[I].Valid());
        if (I<=OldCount)
        {
            OldFile+=OldKeys[I-1];
            for (const auto V:Source.Saved[I].Value) OldFile+=" "+std::to_string(V);
            OldFile+='\n';
        }
    }
    OldFile=Sealed(OldFile);
    for (int I=OldCount+1;I<PosadkaLineup::Count;++I) Restored.Saved[I]=Source.Saved[I];
    assert(Restored.Restore(OldFile) && Restored.Encode()==OldFile);
    for (int I=1;I<=OldCount;++I) assert(Restored.Saved[I]==Source.Saved[I]);
    for (int I=OldCount+1;I<PosadkaLineup::Count;++I) assert(Restored.Saved[I]==Setup{});
    assert(Restored.Saved[0].Value[0]==81);
    const auto Full=Source.Encode();
    assert(!Full.empty() && Full.size()<=FleetRide::MaxBytes && Restored.Restore(Full));
    for (int I=1;I<PosadkaLineup::Count;++I) assert(Restored.Saved[I]==Source.Saved[I]);
    const auto Before=Restored.Saved;
    const auto Reject=[&](const auto& Bad){ assert(!Restored.Restore(Bad) && Restored.Saved==Before); };
    for (std::size_t I=0;I<Full.size();++I)
    {
        Reject(Full.substr(0,I));
        auto Bad=Full;
        Bad[I]^=1;
        Reject(Bad);
    }
    Reject(Full+Full);
    Reject(Full+char(0));
    Reject(std::string(FleetRide::MaxBytes+1,'0'));
    Reject(Sealed("P35RIDE 2\n"));
    Reject(Sealed("P35RIDE 1\nniva 150 0 1 2 3 4\nniva 140 0 1 2 3 4\n"));
    for (const auto Row:{"sarai 135 0 0 0 0 0","vaz 105 0 1 2 3 4","torp 49 0 0 0 0 0",
                         "torp 171 0 0 0 0 0","torp 120 11 0 0 0 0","torp 120 -11 0 0 0 0",
                         "torp 90 0 -1 0 0 0","torp 90 0 0 21 0 0","torp 90 0 0 0 21 0",
                         "torp 90 0 0 0 0 21","torp 90 0 0 0 0","torp 90  0 0 0 0 0",
                         "torp 090 0 0 0 0 0","torp 4294967296 0 0 0 0 0"})
        Reject(Sealed(std::string("P35RIDE 1\n")+Row+"\n"));
    for (int I=1;I<PosadkaLineup::Count;++I) Restored.Saved[I].Value={100,-10,20,20,20,20};
    const auto Largest=Restored.Encode();
    assert(!Largest.empty() && Restored.Restore(Largest));
    Restored.Saved[20].Value[5]=21;
    assert(Restored.Encode().empty());
    assert(Restored.Restore(Empty) && Restored.Saved[0].Value[0]==81);
    for (int I=1;I<PosadkaLineup::Count;++I) assert(Restored.Saved[I]==Setup{});
    std::cout<<"FleetRide OK: "<<PosadkaLineup::Count-1<<" profiles, "<<Largest.size()<<" bytes max\n";
}
