// №49–63. Вызывается из ChapterTakes.sh прямо в загрузчике Dialogue::Render.
// В файл идут только окна с поставленным PCM. Полноту проверяет ChapterSync.py.
#pragma once
#include <cassert>
#include <fstream>
#include <string_view>
#include <type_traits>

namespace ChapterSync
{
using Text=std::string_view;
using Audio=std::vector<int16_t>;
inline std::ofstream Log;

struct Cast { Text Role; int Limit; };
inline Cast Identify(PosadkaContract::Voice V)
{
    using namespace PosadkaContract::Dialogue;
    return {Concert::Actors[int(Actor(V))],Limit};
}
inline Cast Identify(PosadkaWindow::Voice V){using namespace PosadkaWindow;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaStudio::Voice V){using namespace PosadkaStudio;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaAdvance::Voice V){using namespace PosadkaAdvance;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaBankYard::Voice V){using namespace PosadkaBankYard;return {Dialogue::Actor(V),DurationMs};}
inline Cast Identify(PosadkaBusStop::Voice V){using namespace PosadkaBusStop;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaCourtesy::Voice V){using namespace PosadkaCourtesy;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaBrace::Voice V){using namespace PosadkaBrace;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaEight::Voice V){using namespace PosadkaEight;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaEscape::Voice V){using namespace PosadkaEscape;return {Dialogue::Actor(V),DurationMs};}
inline Cast Identify(PosadkaFund::Voice V){using namespace PosadkaFund;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaSuite::Voice V){using namespace PosadkaSuite;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaCylinder::Voice V){using namespace PosadkaCylinder;return {Dialogue::Actor(V),DurationMs};}
inline Cast Identify(PosadkaTour::Voice V){using namespace PosadkaTour;return {Dialogue::Actor(V),Dialogue::Limit};}
inline Cast Identify(PosadkaSolo::Voice V){using namespace PosadkaSolo;return {Dialogue::Actor(V),Dialogue::Limit};}

// Удары уже звучат в фонограмме номера. Не принимаем ослабление фона
// за начало реплики, проверяем отдельно исходный PCM и голос без фона.
inline int Knock(const PosadkaSuite::Take& V,const PosadkaSuite::Dialogue::Line& L,
                 const std::vector<uint8_t>& Data,const Audio& Before,const Audio& Mixed)
{
    using namespace PosadkaSuite;
    assert(L.StartMs==0 && V.Now==Phase::Support && V.Helped && V.Pick==1);
    const auto Start=std::find_if(Data.begin(),Data.end(),[](uint8_t X){return X!=0;});
    const int Samples=int(Start-Data.begin())/2;
    assert(Samples>=900*24 && Samples<1000*24);
    Audio Speech(96*Dialogue::Limit);
    assert(Dialogue::Overlay(Speech,L,Data.data(),Data.size()));
    // При интерполяции 24 → 48 кГц возможен один опережающий кадр.
    assert(std::all_of(Speech.begin(),Speech.begin()+900*96-2,[](int X){return !X;}));
    assert(std::any_of(Speech.begin()+900*96,Speech.end(),[](int X){return std::abs(X)>500;}));

    auto Room=Foley::Detail::Ambience(V);
    Foley::Detail::Knock(Room,0,.76);
    Foley::Detail::Knock(Room,800,.58);
    assert(std::equal(Room.begin(),Room.begin()+Dialogue::Limit*96,Before.begin()));
    // Длинная пауза в файле не должна приглушать ни один удар.
    assert(std::equal(Before.begin(),Before.begin()+900*96,Mixed.begin()));
    const auto Peak=[&](int At)
    {
        int High=0;
        for (int I=At*96;I<(At+40)*96;++I) High=std::max(High,std::abs(int(Mixed.at(I))));
        return High;
    };
    assert(Peak(0)>3*Peak(400) && Peak(800)>3*Peak(400));
    return Samples;
}

template<class Take,class Slot>
void Check(int Chapter,Take V,const Slot& L,const std::vector<uint8_t>& Data,
           const Audio& Before,const Audio& Mixed)
{
    const auto& W=L.Part;
    const auto Role=[&]{if constexpr (requires {W.Role;}) return W.Role; else return W.Actor;}();
    const auto [Name,Limit]=Identify(Role);
    const Text Key=[&]{if constexpr (requires {W.Key;}) return W.Key; else return W.Id;}();
    const Text Words=[&]{if constexpr (requires {L.Text;}) return L.Text; else return W.Text;}();
    assert(!Name.empty() && !Key.empty() && !Words.empty() && Words.find_first_of("\n\r\t")==Text::npos);
    assert(L.StartMs>=0 && L.StartMs%Limit==0 && Data.size()%2==0 && Data.size()<=48u*Limit);
    const size_t Begin=96u*L.StartMs,End=Begin+2*Data.size();
    assert(Before.size()==Mixed.size() && Begin+96u*Limit<=Mixed.size());
    assert(std::equal(Mixed.begin(),Mixed.begin()+Begin,Before.begin()));
    assert(std::equal(Mixed.begin()+End,Mixed.end(),Before.begin()+End));

    int Phase;
    Text Title;
    if constexpr (std::is_enum_v<Take>)
    {
        Phase=int(V);
        assert(!L.StartMs && Mixed.size()==96u*Limit);
        Title=Who(V);
        if constexpr (std::is_same_v<Take,PosadkaCylinder::Event>)
            assert(Say(V)==Words && Part(V).Role==Role && Part(V).Key==Key);
        else
            assert(Line(V)==Words && Say(V).Role==Role && Say(V).Key==Key);
    }
    else
    {
        Phase=int(V.Now);
        for (int Hz:{30,60,120})
        for (int F=L.StartMs*Hz/1000;F*1000<(L.StartMs+Limit)*Hz;++F)
        {
            V.T=double(F)/Hz;
            assert(V.Part()==L.StartMs/Limit);
            if constexpr (requires {V.Who();})
            {
                if (Title.empty()) Title=V.Who();
                assert(V.Speaker()==Role && V.Line()==Words && Title==V.Who());
            }
            if constexpr (requires {V.Say();})
            {
                const auto Subtitle=V.Say();
                assert(Subtitle.Actor==Role && Subtitle.Id==Key && Subtitle.Text==Words);
                if constexpr (requires {Subtitle.Silent;}) assert(!Subtitle.Silent);
            }
        }
    }
    int Silence=0;
    if constexpr (std::is_same_v<Take,PosadkaSuite::Take>)
        if (Key=="m60_knock") Silence=Knock(V,L,Data,Before,Mixed);
    Log<<Chapter<<'\t'<<Phase<<'\t'<<L.StartMs<<'\t'<<Limit<<'\t'<<Key<<'\t'<<Name<<'\t'
       <<Title<<'\t'<<Words<<'\t'<<Data.size()<<'\t'<<Silence<<'\n';
}
}
