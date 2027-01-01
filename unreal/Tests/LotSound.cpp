// №77. ./LotSound > lot-sound.csv.
// Нагрузочный тест с искусственными сигналами в памяти. В игру они не входят.
// В unity-сборке размещение реквизита и звуков может попасть в один файл.
#include "../Source/Posadka35/PosadkaLotProps.h"
#include "LotTakes.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

namespace
{
using namespace PosadkaLot;
using Audio=std::vector<int16_t>;
using Tape=std::vector<uint8_t>;
constexpr int Slot=Foley::BeatMs;
Tape Probe(int Ms,int Freq)
{
    Tape Data(48*Ms);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Y=uint16_t(std::lround(11900.*std::sin(PosadkaCafe::WindowSound::Tau*Freq*double(I)/48000.)));
        Data[I]=uint8_t(Y);
        Data[I+1]=uint8_t(Y>>8);
    }
    return Data;
}

int Peak(const Audio& A)
{
    int High=0;
    for (int V:A) High=std::max(High,std::abs(V));
    return High;
}

double Rms(const Audio& A,int Ch,int Start,int End)
{
    double Sum=0.;
    for (int I=Start*48;I<End*48;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48.*(End-Start)));
}

void Invalid(const Audio& Bed,const Dialogue::Line& L)
{
    auto Out=Bed;
    const auto Check=[&](const Tape& Data)
    {
        assert(!Dialogue::Overlay(Out,L,Data.data(),Data.size()) && Out==Bed);
    };
    Check({});
    Check(Probe(99,400));
    Check(Probe(Dialogue::Limit+1,400));
    Check(Tape(4800));
    auto Data=Probe(100,400);
    assert(!Dialogue::Overlay(Out,L,nullptr,Data.size()));
    for (int Start:{-1,1,Slot+1,int(Bed.size()/96)})
        assert(!Dialogue::Overlay(Out,{L.Part,Start},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::None,"unknown",""},0},Data.data(),Data.size()));
    assert(!Dialogue::Overlay(Out,{{Voice::Utug,"silent","",true},0},Data.data(),Data.size()));
    Data[1]=128;Data[0]=0;Check(Data);
    for (const auto Tag:{"RIFF","ID3x","OggS","fLaC"})
    {
        std::copy_n(Tag,4,Data.begin());Check(Data);
    }
    Data.pop_back();Check(Data);
}

// Игровые окна и звук совпадают с подсветкой телефона. Мимо окна
// доступного нажатия гул отсутствует, фон коридора сохраняется.
void Signals()
{
    Take V;V.Cut(Phase::Buzz);
    const auto Vibrator=Foley::Sound(V),Room=Foley::Detail::Hall(Slot,0);
    const int First=Foley::BuzzMs,Last=Foley::BuzzEndMs;
    assert(std::equal(Room.begin(),Room.begin()+96*First,Vibrator.begin()));
    assert(std::equal(Room.begin()+96*Last,Room.end(),Vibrator.begin()+96*Last));
    assert(Rms(Vibrator,0,First+30,Last-80)>10.*Rms(Room,0,First+30,Last-80));
    for (int Hz:{30,60,120})
    {
        const int On=First*Hz/1000,Off=Last*Hz/1000;
        for (int Press:{On-1,On,Off-1,Off})
        {
            Take Run=V;
            for (int Frame=0;Run.Now==Phase::Buzz;++Frame)
            {
                assert(Frame<3*Hz);
                assert(Run.Window()==(Frame>=On && Frame<Off && !Run.Muted));
                Run.Advance(1./Hz,0,Frame==Press);
            }
            assert(Run.Muted==(Press==On || Press==Off-1));
            assert(Run.Now==Phase::Reveal && Run.Say().Actor==Voice::Vika);
        }
    }
    V.Cut(Phase::Reveal);
    const auto Steps=Foley::Sound(V);
    V.Muted=true;
    const auto Whisper=Foley::Sound(V);
    for (int At:{438,892,2*Slot+137})
        assert(Rms(Steps,1,At,At+40)>Rms(Whisper,1,At,At+40)*2.);
    V.Cut(Phase::After);
    V.Pick=1;
    const auto Break=Foley::Sound(V);
    V.Pick=2;
    const auto Busy=Foley::Sound(V);
    // Тот же отпечаток можно воспроизвести в другой сцене с другого места.
    auto Saved=Room;
    Foley::Key(Saved,Foley::KeyMs);
    assert(std::equal(Saved.begin(),Saved.begin()+96*1000,Busy.begin()));
    for (int At:{116,289})
        assert(Rms(Saved,1,At,At+36)>Rms(Saved,1,At-44,At)*2.);
    Audio Later(96*11000);
    Foley::Key(Later,10300);
    Audio Original(96*512);
    Foley::Key(Original,0);
    assert(Peak(Original)>2000 && std::equal(Original.begin(),Original.end(),Later.begin()+96*10300));
    assert(std::equal(Room.begin(),Room.begin()+96*106,Busy.begin()));
    const int End=Slot*3;
    assert(Rms(Break,0,End+46,End+80)>5.*Rms(Busy,0,End+46,End+80));
    for (int I=0;I<4;++I)
    {
        const int At=End+154+630*I;
        assert(Rms(Busy,0,At,At+324)>Rms(Busy,0,At+341,At+541)*10.);
    }
    V.Muted=false;
    assert(Foley::Sound(V)!=Busy);
}

// №82. За первые 2,8 с должна прозвучать именно запись из №77. На линии
// Ромы ещё раз звякает ключ, но нет ни кнопки Утюга на 3351 мс, ни его слов.
void RomaTape()
{
    Take V;
    V.Cut(Phase::After);
    V.Pick=2;
    V.Muted=true;
    const auto Hotel=Foley::Sound(V);
    auto Roma=Foley::Detail::Hall(4000,0);
    Foley::Key(Roma,2916);
    for (int Ms:{0,99,100,2800,2801})
    {
        const auto Data=Probe(Ms,983);
        const bool Valid=Ms>=100 && Ms<=2800;
        auto Copy=Hotel;
        if (Valid) assert(Dialogue::Overlay(Copy,{V.Say(0),0},Data.data(),Data.size()));
        int Requests=0;
        const auto Clip=Dialogue::Compare([&](Audio& Bed,const Dialogue::Line& L)
        {
            ++Requests;
            assert(L.StartMs==0 && L.Part.Actor==Voice::Vika && !L.Part.Silent);
            assert(std::string_view(L.Part.Id)=="m77_price" && std::string_view(L.Part.Text)==V.Say(0).Text);
            if (!Ms) return false;
            const bool Loaded=Dialogue::Overlay(Bed,L,Data.data(),Data.size());
            assert(Loaded==Valid);
            return Loaded;
        });
        assert(Requests==1 && Clip.size()==4000*96);
        assert(std::equal(Clip.begin(),Clip.begin()+2800*96,Copy.begin()));
        assert(std::equal(Clip.begin()+2800*96,Clip.end(),Roma.begin()+2800*96));
        for (int At:{2916,3089})
            assert(Rms(Clip,1,At,At+36)>2.*Rms(Clip,1,At-44,At));
    }
}

// Вычитаем голосовой тестовый сигнал из полного микса. Проверяем
// приглушение шумов, точные границы и расположение голоса в стерео.
double CheckMix(const Audio& Bed,const Audio& Out,const Dialogue::Line& L,const Tape& Data)
{
    const int I=L.StartMs*96,J=I+int(Data.size())*2;
    assert(std::equal(Bed.begin(),Bed.begin()+I,Out.begin()));
    assert(std::equal(Bed.begin()+J,Bed.end(),Out.begin()+J));
    Audio Solo(Bed.size());
    assert(Dialogue::Overlay(Solo,L,Data.data(),Data.size()));
    const double A=Rms(Solo,0,L.StartMs,L.StartMs+Slot),B=Rms(Solo,1,L.StartMs,L.StartMs+Slot);
    const auto Role=L.Part.Actor;
    assert(A>600. && B>600. && (A>B)==(Role==Voice::Tsarev || Role==Voice::Anton));
    // Телефонный фильтр Антона, ослабление Вики за дверью и прямые голоса
    // друзей не должны попадать на соседний канал. Исходник не меняется.
    const bool Call=Role==Voice::Anton,Room=Role==Voice::Vika,Near=Role==Voice::Tsarev;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Part.Id,Dialogue::Actor(Role),L.Part.Text,L.StartMs,Slot,
        Call ? 61:Room ? 42:Near ? 64:56,Call ? 55:Room ? 55:Near ? 55:64};
    Audio Direct(Bed.size());
    assert(PosadkaConvoy::Dialogue::Mix(Direct,Mic,Data.data(),Data.size()));
    assert((Direct!=Solo)==(Room || Call));
    if (Call)
    {
        std::fill(Direct.begin(),Direct.end(),0);
        assert(PosadkaOpenAir::Dialogue::Transmit(Direct,Mic,Data.data(),Data.size(),PosadkaOpenAir::Dialogue::Link::Phone));
        assert(Direct==Solo);
    }
    if (Room) assert(A<Rms(Direct,0,L.StartMs,L.StartMs+Slot));
    double Input=0.,Residual=0.;
    for (int N=I;N<J;++N)
    {
        Input+=double(Bed[N])*Bed[N];
        const double Y=double(Out[N])-Solo[N];
        Residual+=Y*Y;
    }
    assert(Input>0. && Residual<Input*.29);
    return 10.*std::log10(Residual/Input);
}

void Windows()
{
    std::set<std::string_view> Seen;
    int Lines=0,Silent=0;
    std::puts("phase,public,family,muted,pick,key,actor,start_ms,end_ms,peak_bed,peak_mix,rms_l,rms_r,duck_db");
    LotTakes([&](const char* Scene,const Take& V,const auto&)
    {
        const int Span=Foley::SpanMs(V);
        const auto Bed=Foley::Sound(V);
        assert(Bed.size()==size_t(Span)*96);
        assert(Bed==Dialogue::Render(V,[](Audio&,const auto&){return false;}));
        if (!Span) {assert(!V.Parts());return;}
        if (V.Waiting())
        {
            auto Later=V;
            Later.T=Take::WashSeconds+.1;
            assert(!Later.Audible() && Later.WashCycle()==1 && Foley::Sound(Later)!=Bed);
        }
        const int High=Peak(Bed);
        assert(High>90 && High<28000);
        for (int Ch:{0,1}) assert(!Rms(Bed,Ch,0,2) && !Rms(Bed,Ch,Span-3,Span));
        double Duck[5]{};
        int N=0;
        const auto Track=Dialogue::Render(V,[&](Audio& Out,const Dialogue::Line& L)
        {
            const int Part=L.StartMs/Slot;
            assert(L.StartMs%Slot==0 && Part<V.Parts() && std::string_view(L.Part.Id)==V.Say(Part).Id);
            const auto Data=Probe(Slot,487+N*457);
            if (Seen.insert(L.Part.Id).second) Invalid(Out,L);
            const auto Copy=Out;
            const auto Original=Data;
            assert(Dialogue::Overlay(Out,L,Data.data(),Data.size()));
            Duck[Part]=CheckMix(Copy,Out,L,Data);
            assert(Original==Data);
            ++N;
            return true;
        });
        const int HighMix=Peak(Track);
        assert(HighMix<30000);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const int First=I*Slot,End=First+Slot;
            const double A=Rms(Track,0,First,End),B=Rms(Track,1,First,End);
            if (W.Silent)
            {
                assert(std::equal(Track.begin()+First*96,Track.begin()+End*96,Bed.begin()+First*96));
                ++Silent;
            }
            else {++Lines;--N;}
            std::printf("%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%.2f,%.2f,%.3f\n",
                Scene,V.Public,V.Family,V.Muted,V.Pick,W.Id,Dialogue::Actor(W.Actor),
                First,End,High,HighMix,A,B,Duck[I]);
        }
        assert(!N);
    });
    assert(Lines==31 && Silent==5 && Seen.size()==std::size(Sheet));
}
}

int main()
{
    Signals();
    RomaTape();
    Windows();
}
