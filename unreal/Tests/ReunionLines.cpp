// From unreal/: c++ -std=c++20 -O2 Tests/ReunionLines.cpp -o lines
#include "../Source/Posadka35/PosadkaReunion.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

using namespace PosadkaReunion;
namespace
{
struct Pairing
{
    Place Near;
    const char* Name;
    int Previous,Next;
    bool Car=false,Night=false;
};
constexpr Pairing Items[]={{Place::Station,"station",0,1},{Place::Club,"club",4,2},
    {Place::Shop,"shop",1,3},{Place::Garage,"garage",2,3},{Place::Street,"rain",5,3},
    {Place::Station,"train",0,4},{Place::Club,"song",4,0},{Place::Shop,"queue",3,0},
    {Place::Garage,"oil",3,1},{Place::Street,"tool",2,0,true},{Place::Street,"lights",1,0,false,true}};
void Check(bool Value)
{
    if (!Value) throw std::runtime_error("unexpected handover line");
}
}

int main()
{
    std::cout<<"hz,hero,place,previous,next,draw,opening,answer\n";
    std::set<std::string> Lines;
    for (int Hz:{30,60,120}) for (bool U:{false,true})
    {
        Life Ready;
        Situation S{true,false,false,false,U,false,false,false,250.};
        for (int I=0;I<90*Hz;++I) Ready.Tick(1./Hz,S,0);
        S.Switched=true;
        for (const auto& Row:Items)
        {
            S.Near=Row.Near;
            S.ByCar=Row.Car;
            S.Night=Row.Night;
            S.Rain=Row.Previous==5;
            const double End=Row.Previous>=4 ? 5.:3.;
            const auto Play=[&](double Time,bool Visible,bool Changed,unsigned Draw)
            {
                auto L=Ready;
                Activity Done{S,Row.Previous,Time};
                auto Now=S;
                Now.Clear=Visible;
                if (Changed) Now.Rain=!S.Rain;
                L.Tick(0.,Now,Draw,&Done);
                const auto M=L.Now();
                Check(M.Active() && M.Pair==Visible && M.Utug==U && M.Opening && bool(M.Answer)==Visible);
                if (Visible)
                {
                    Now.Switched=false;
                    for (int I=0;I<3*Hz;++I) L.Tick(1./Hz,Now,0);
                    Check(L.Now().Reply() && L.Now().SpeakerUtug()!=U && L.Now().Words()==M.Answer);
                }
                return M;
            };
            unsigned Draw=0;
            while (Draw<840 && Play(End,false,false,Draw).Beat!=Row.Next) ++Draw;
            Check(Draw<840);
            const auto Fresh=Play(End+1.,true,false,Draw);
            const auto Solo=Play(End+6.-1./Hz,false,false,Draw);
            const auto Ordinary=Play(End+6.,true,false,Draw);
            const auto Changed=Play(End+1.,true,true,Draw);
            auto Other=S;
            Other.Rain=!S.Rain;
            Check(Fresh.Beat==Row.Next && Fresh.Entry==0. && Solo.Beat==Row.Next);
            Check(std::string(Fresh.Opening)==Solo.Opening && std::string(Fresh.Opening)!=Ordinary.Opening);
            Check(std::string(Ordinary.Opening)==Choose(S,Row.Next).Opening);
            Check(std::string(Changed.Opening)==Choose(Other,Changed.Beat).Opening);
            if (Row.Car || Row.Night)
            {
                auto Different=S;
                Different.ByCar=Different.Night=false;
                for (bool Initially:{true,false})
                {
                    const Activity Done{Initially ? S:Different,Row.Previous,End+1.};
                    const auto Now=Initially ? Different:S;
                    const auto Plain=FollowUp(Now,Row.Next,Done);
                    Check(std::string(Plain.Opening)==Choose(Now,Row.Next).Opening);
                }
            }
            Lines.insert(Fresh.Opening);
            Lines.insert(Fresh.Answer);
            std::cout<<Hz<<','<<(U ? "utug":"tsarev")<<','<<Row.Name<<','<<Row.Previous<<','
                <<Row.Next<<','<<Draw<<','<<std::quoted(Fresh.Opening)<<','<<std::quoted(Fresh.Answer)<<'\n';
        }
    }
    Check(Lines.size()==4*std::size(Items));
}
