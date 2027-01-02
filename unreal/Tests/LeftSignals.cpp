// №68. Две записи в памяти Царёва, предварительное прослушивание и ответ из машины.
// c++ -std=c++20 -O2 -pipe -UNDEBUG -ISource/Posadka35 Tests/LeftSignals.cpp Source/Posadka35/PosadkaMaster.cpp
#include "PosadkaLeftLines.h"
#include "PosadkaAirliftRun.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using namespace PosadkaLeft;
using Audio=std::vector<int16_t>;
using std::string_view;
struct Prior
{
    bool Load(string_view File,Reading& B){return B.Decode(File);}
};

Reading Story(bool Bell,bool Gate)
{
    Reading B;
    while (B.Page<68)
    {
        const int N=B.Page;
        const bool Unlock=(Bell && N==12) || (Gate && (N==45 || N==67));
        assert(B.Record(Unlock ? 3:1,true));
        if (N==41 && Gate) B.JointCall=true;
    }
    Reading Saved;
    assert(Saved.Decode(B.Encode()) && Saved.Extra(12)==Bell && Saved.Extra(67)==Gate);
    return Saved;
}

void Wait(Take& V,int Hz,Phase Until)
{
    for (int I=0;I<12*Hz && V.Now!=Until;++I) V.Advance(1./Hz,0,false);
    assert(V.Now==Until);
}

Take Listen(const Reading& B,int Hz)
{
    Take V;
    V.Begin(B,{});
    Wait(V,Hz,Phase::Desk);
    V.Advance(1./Hz,Input(B),false);
    Wait(V,Hz,Phase::Desk);
    assert(V.Found());
    V.Advance(1./Hz,0,true);
    assert(V.Now==Phase::Choose && V.Both==(B.Extra(12) && B.Extra(67)));
    assert(V.Bell==B.Extra(12) && V.Gate==(!V.Bell && B.Extra(67)));
    return V;
}

// Сравниваем два удара с фоном, чтобы не засчитать один комнатный шум.
double Level(const Audio& A,int Start,int Channel=0)
{
    double Power=0.;
    for (int I=Start*48;I<(Start+60)*48;++I)
    {
        const double Value=A.at(2*I+Channel);
        Power+=Value*Value;
    }
    return std::sqrt(Power/(60.*48));
}

Audio Preview(Take& V,int Hz,bool Gate)
{
    assert(V.Both && V.Now==Phase::Choose);
    const auto Before=V.Progress();
    V.Advance(1./Hz,0,true);
    assert(V.Preview && V.Gate==Gate && V.Bell!=Gate && V.Now==Phase::Choose && !V.Audible());
    auto Track=Dialogue::Render(V,nullptr,[](auto&,const Dialogue::Line&){assert(false);});
    assert(Track.size()==1800*96);
    for (int I=0;I<9*Hz/5;++I) V.Advance(1./Hz,0,false);
    assert(V.Progress()==Before && !V.DoorMix && V.Now==Phase::Choose && V.Gate==Gate);
    return Track;
}

Take Reload(const Reading& B,const Take& V,Phase Expected)
{
    const Order Current=V.Progress();
    const auto Text=Current.Save(B,"");
    assert(Text.starts_with("L68/") && Text.size()==B.Encode().size()+11 && Text.size()<=128);
    assert(Text[6]==(Current.DoorMix ? 'Z':char('0'+Current.Pick)));
    Reading Back;
    Order Saved;
    Prior Old;
    assert(Saved.Load(Text,Back,Old) && Saved==Current && Back.Encode()==B.Encode());
    Take Copy;
    Copy.Begin(Back,Saved);
    assert(Copy.Now==Expected && Copy.Progress()==Current && Copy.Both==V.Both);
    if (Saved.Pick==3) assert(Copy.Gate==V.Gate && Copy.Bell==V.Bell);
    else assert(Copy.Bell==B.Extra(12));
    return Copy;
}

void Carry(Reading B,int Hz,Take V,bool Gate)
{
    const auto Original=B.Encode();
    const double Dt=1./Hz;
    V.Advance(Dt,3,false);
    assert(V.Now==Phase::Verse && V.Pick==3 && V.DoorMix==(V.Both && Gate));
    V=Reload(B,V,Phase::Verse);
    assert(string_view(V.Say(1).Id)==(Gate ? "m68_gate":"m68_bell"));
    const auto Cue=V.Say(2);
    assert(Cue.Silent && string_view(Cue.Text)==(Gate ? Doors.Text:Chime.Text));
    // После загрузки третий такт куплета должен звучать как выбранный сигнал.
    // Голоса не подмешиваем и проверяем, что для сигнала их не запрашивали.
    int Lines=0;
    const auto Verse=Dialogue::Render(V,nullptr,[&](auto&,const Dialogue::Line& L)
    {
        assert(L.StartMs==Lines*Dialogue::Limit);
        ++Lines;
    });
    assert(!V.Preview && Lines==2 && Verse.size()==3*Dialogue::Limit*96);
    const int At=2*Dialogue::Limit;
    assert(Level(Verse,At+400)>2.*Level(Verse,At+300));
    assert((Level(Verse,At+1200)>2.*Level(Verse,At+1100))==Gate);
    Wait(V,Hz,Phase::Beat);
    V.Advance(Dt,0,true);
    assert(V.Missed && !V.Sent);
    V=Reload(B,V,Phase::Verse);
    Wait(V,Hz,Phase::Beat);
    for (int I=0;I<8*Hz/5;++I) V.Advance(Dt,0,false);
    assert(V.Window());
    V.Advance(Dt,0,true);
    assert(V.Sent && !V.Assist && V.Now==Phase::Reply);
    V=Reload(B,V,Phase::Reply);
    Wait(V,Hz,Phase::Review);
    auto Retry=V;
    Retry.Advance(Dt,0,false,true);
    assert(Retry.Now==Phase::Choose && !Retry.Pick && !Retry.DoorMix && !Retry.Sent);
    Retry.Advance(Dt,1,false);
    assert(Retry.Pick==1 && !Retry.DoorMix && Retry.Progress().Valid(B));

    assert(B.Record(3,true));
    B.DoorMix=V.DoorMix;
    const auto File=B.Encode();
    assert(File.size()==Original.size()+1 && File[File.size()-2]==(V.DoorMix ? 'Z':'3'));
    Reading Restored;
    assert(Restored.Decode(File) && Restored.Encode()==File && Restored.Extra(68));
    assert(Restored.UsedGate()==Gate && Restored.DoorMix==V.DoorMix);
    PosadkaAirlift::Take Ride;
    Ride.Begin(Restored,{});
    assert(Ride.Memory==(Gate ? 3:2));
    assert(string_view(Ride.Say(0).Id)==(Gate ? "m69_gate":"m69_bell"));
    assert(Restored.Undo() && !Restored.DoorMix && !Restored.UsedGate() && Restored.Encode()==Original);
}

void RejectDoor(const Reading& B,int Hz)
{
    const auto V=Listen(B,Hz);
    const auto Saved=V.Progress();
    auto Invalid=Saved;
    Invalid.Pick=3;Invalid.DoorMix=true;
    assert(!Invalid.Valid(B));
    auto Bad=Saved.Save(B,"");
    Bad[6]='Z';
    auto Loaded=Saved;
    auto Before=B;
    Prior Old;
    assert(!Loaded.Load(Bad,Before,Old) && Loaded==Saved && Before.Encode()==B.Encode());
    auto End=B.Encode();
    End.insert(End.size()-1,1,'Z');
    assert(!Before.Decode(End) && Before.Encode()==B.Encode());
}

void FullLength()
{
    // Полный старый слот. Меняется ровно один символ выбора в №68.
    const std::string Prefix="R/K/E30/B29/L20/D28/S26/P35A3/0E/";
    auto File=Prefix+"111133133113211111211112133233332"+std::string(61,'1')+".";
    for (int I:{12,45,67,68}) File[Prefix.size()+I]='3';
    File[Prefix.size()+41]='D';
    Reading B;
    assert(File.size()==128 && B.Decode(File) && B.Encode()==File && !B.UsedGate());
    File[Prefix.size()+68]='Z';
    assert(B.Decode(File) && B.Encode()==File && B.DoorMix && B.UsedGate());
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    FullLength();
    std::puts("hz,samples_per_channel,bell_rms_400,bell_rms_1200,gate_rms_400,gate_rms_1200");
    for (int Hz:{30,60,120})
    {
        const auto B=Story(true,true);
        auto V=Listen(B,Hz);
        const auto Saved=V.Progress();
        auto Quick=V;
        const double Dt=1./Hz;
        Quick.Advance(Dt,3,true);
        assert(!Quick.Preview && Quick.Bell && Quick.Progress()==Saved);
        Quick.Advance(Dt,0,true);
        assert(Quick.Preview && Quick.Gate && Quick.T==0.);
        Quick.Advance(Dt,0,false);
        Quick.Advance(Dt,0,true);
        assert(Quick.Preview && Quick.Bell && Quick.T==0. && Quick.Progress()==Saved);
        Quick.Advance(Dt,0,false,true);
        assert(Quick.Now==Phase::Desk && !Quick.Preview && Quick.Progress()==Saved);
        const auto DoorsAudio=Preview(V,Hz,true);
        Reload(B,V,Phase::Desk);
        Carry(B,Hz,V,true);
        const auto BellAudio=Preview(V,Hz,false);
        assert(V.Progress()==Saved && BellAudio!=DoorsAudio);
        // Для сравнения с планом 5 из LeftReview. E в 14.2 и 16.2 с.
        if (argc==2 && Hz==120)
        {
            std::ofstream Out(argv[1],std::ios::binary);
            for (const auto* Clip:{&DoorsAudio,&BellAudio})
            {
                auto Buffer=*Clip;
                Buffer.resize(2000*96); // после конца пробы до следующего E
                Out.write(reinterpret_cast<const char*>(Buffer.data()),
                          std::streamsize(Buffer.size()*sizeof(int16_t)));
            }
            Out.close();
            if (!Out) return 1;
        }
        Carry(B,Hz,V,false);
        for (const auto* A:{&DoorsAudio,&BellAudio})
        {
            assert(Level(*A,400)>2.*Level(*A,300));
            assert(Level(*A,400)>Level(*A,400,1));
        }
        assert(Level(DoorsAudio,1200)>4.*Level(BellAudio,1200));
        assert(Level(DoorsAudio,1200)>2.*Level(DoorsAudio,1100));
        std::printf("%d,%zu,%.2f,%.2f,%.2f,%.2f\n",Hz,DoorsAudio.size()/2,
            Level(BellAudio,400),Level(BellAudio,1200),Level(DoorsAudio,400),Level(DoorsAudio,1200));
        for (bool Bell:{false,true}) for (bool Gate:{false,true}) if (!Bell || !Gate)
        {
            const auto Single=Story(Bell,Gate);
            RejectDoor(Single,Hz);
            auto Fixed=Listen(Single,Hz);
            Fixed.Advance(1./Hz,0,true);
            assert(Fixed.Now==Phase::Choose && !Fixed.Preview && Fixed.Bell==Bell && Fixed.Gate==Gate);
            if (Bell || Gate) Carry(Single,Hz,Fixed,Gate);
            else
            {
                Fixed.Advance(1./Hz,3,false);
                assert(Fixed.Now==Phase::Choose && !Fixed.Pick);
            }
        }
    }
}
