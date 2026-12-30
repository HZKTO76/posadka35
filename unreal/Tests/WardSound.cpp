// Из unreal/ — CLIPS=1 bash Tests/WardSound.sh Saved/WardSound
#include "../Source/Posadka35/PosadkaWardSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaWard::Sound;
using Pcm=std::vector<int16_t>;
constexpr int Ms=96;

int Peak(const Pcm& S,int A,int B)
{
    int Max=0;
    for (int I=A*Ms;I<B*Ms;++I) Max=std::max(Max,std::abs(int(S.at(I))));
    return Max;
}

double Rms(const Pcm& S,int A,int B,int C)
{
    double Sum=0.;
    for (int I=A*Ms+C;I<B*Ms;I+=2)
    {
        double V=S.at(I);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48*(B-A)));
}

void Check()
{
    const auto Catch=Sound(true),Help=Sound(false);
    assert(Catch.size()==7000*Ms && Help.size()==Catch.size());
    assert(Catch==Sound(true) && Help==Sound(false));
    // Независимо от общей очереди проверяем и два полных синтеза.
    const auto Base=PosadkaWard::Corridor::Common();
    assert(PosadkaWard::Corridor::Finish(Base,true)==Catch);
    assert(PosadkaWard::Corridor::Finish(Base,false)==Help);
    assert(std::equal(Catch.begin(),Catch.begin()+5000*Ms,Help.begin()));
    assert(!std::equal(Catch.begin()+5000*Ms,Catch.end(),Help.begin()+5000*Ms));
    std::puts("caught,segment,start_ms,end_ms,peak,rms_l,rms_r");
    for (bool Caught:{false,true})
    {
        const auto& S=Caught ? Catch:Help;
        const auto Log=[&](const char* Name,int A,int B)
        {
            std::printf("%d,%s,%d,%d,%d,%.2f,%.2f\n",Caught,Name,A,B,Peak(S,A,B),Rms(S,A,B,0),Rms(S,A,B,1));
        };
        Log("full",0,7000);
        Log("first",1150,1220);
        Log("second",1430,1500);
        Log("line",1900,3200);
        Log("outside",3254,3290);
        Log("ramp",3450,3570);
        Log("grip",5080,5200);
        Log("nurse",5654,5710);
        Log("roll",6200,6800);
        assert(!Peak(S,0,1) && !Peak(S,6999,7000) && Peak(S,0,7000)<28000);
        for (int T:{1150,1430})
        {
            assert(Peak(S,T,T+14)>5200 && Peak(S,T-20,T)<1800);
            assert(Rms(S,T,T+49,1)>1.34*Rms(S,T,T+49,0));
        }
        assert(Peak(S,1900,3200)<1500 && Peak(S,3254,3290)>3300);
        assert(Peak(S,3450,3468)>9600 && Rms(S,4250,4850,1)>245.);
        assert(Rms(S,5080,5200,0)>Rms(S,5080,5200,1));
        assert(Rms(S,6200,6800,0)>430. && Rms(S,6200,6800,1)>430.);
    }
    assert(Peak(Help,5080,5110)>3*Peak(Catch,5080,5110));
    assert(Peak(Help,5654,5672)>2*Peak(Catch,5654,5672));
}
}

int main(int argc,char** argv)
{
    if (argc==1) {Check();return 0;}
    if (argc!=2) return 2;
    const std::string_view Name=argv[1];
    if (Name!="caught21" && Name!="helped21") return 2;
    const auto Out=Sound(Name=="caught21");
    return std::fwrite(Out.data(),2,Out.size(),stdout)==Out.size() ? 0:1;
}
