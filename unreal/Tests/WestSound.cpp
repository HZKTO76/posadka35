// CLIPS=1 bash Tests/WestSound.sh Saved/WestSound, затем WestSound preview22 > PCM.
#include "../Source/Posadka35/PosadkaWestSound.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaWest;
using Pcm=std::vector<int16_t>;
constexpr int Ms=96;

Pcm Preview()
{
    Pcm Out=Loading();
    Cabin Motor;
    Cabin::Block Slice;
    for (int I=0;I<200;++I)
    {
        const double T=.02*I;
        Motor.Render(Slice,3.7*T,I>=50 && I<150);
        if (I==199)
            for (int J=0;J<int(Slice.size());++J)
                Slice[J]=int16_t(Slice[J]*(1.-double(J/2)/(Cabin::FramesPerBlock-1)));
        Out.insert(Out.end(),Slice.begin(),Slice.end());
    }
    return Out;
}

int Peak(const Pcm& P,int A,int B)
{
    int Max=0;
    for (int I=A*Ms;I<B*Ms;++I) Max=std::max(Max,std::abs(int(P.at(I))));
    return Max;
}

double Rms(const Pcm& P,int A,int B,int C)
{
    double Sum=0.;
    for (int I=A*Ms+C;I<B*Ms;I+=2)
    {
        const double X=P.at(I);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(48*(B-A)));
}

void Check()
{
    const auto P=Preview();
    assert(P.size()==11000*Ms && P==Preview() && !P.back() && !P.front());
    assert(Loading().size()==7000*Ms && Loading().back()==0);
    std::puts("segment,start_ms,end_ms,peak,rms_l,rms_r");
    const auto Log=[](const Pcm& X,const char* Name,int A,int B)
    {
        std::printf("%s,%d,%d,%d,%.2f,%.2f\n",Name,A,B,Peak(X,A,B),Rms(X,A,B,0),Rms(X,A,B,1));
    };
    Log(P,"opening",0,700);
    Log(P,"latch",1000,1090);
    Log(P,"casters",2000,3000);
    Log(P,"lock",3500,3620);
    Log(P,"bag",4200,4300);
    Log(P,"left",4900,5000);
    Log(P,"right",5330,5430);
    Log(P,"starter",5700,6210);
    Log(P,"diesel",6400,6900);
    Log(P,"moving",7100,7900);
    Log(P,"alarm",8100,9900);
    Log(P,"after",10100,10990);
    assert(Peak(P,0,11000)<29000);
    for (int T:{17,1000,2014,3500,4200,4900,5330}) assert(Peak(P,T,T+83)>2500);
    assert(Rms(P,4900,5000,0)>1.4*Rms(P,4900,5000,1));
    assert(Rms(P,5330,5430,1)>1.4*Rms(P,5330,5430,0));
    assert(Rms(P,8100,9900,1)>Rms(P,7100,7900,1));
    for (int Pick:{1,2,3})
    {
        auto S=Answer(Pick);
        assert(S.size()==700*Ms && S==Answer(Pick));
        Log(S,Pick==1 ? "reply1":Pick==2 ? "reply2":"reply3",0,700);
        assert((Peak(S,51,130)>3900)==(Pick!=2));
        assert((Peak(S,331,404)>3900)==(Pick==3));
    }
    assert(Answer(0).empty() && Answer(4).empty());
    Cabin A,B;
    Cabin::Block X,Y;
    for (int N=0;N<500;++N)
    {
        const double V=double(N)*.1;
        A.Render(X,V,N>=77 && N<300);
        B.Render(Y,-V,false);
        assert((X==Y)==(N<77 || N>=303));
        for (int16_t Value:X) assert(std::abs(int(Value))<29000);
        assert(A.Rpm>=790. && A.Rpm<=3350.);
    }
    A={}; B={};
    A.Render(X,std::numeric_limits<double>::quiet_NaN(),false);
    B.Render(Y,0.,false);
    assert(X==Y);
    double Quiet=0.,Fast=0.;
    for (int N=0;N<150;++N)
    {
        A.Render(X,0.,false);
        B.Render(Y,26.,false);
        if (N<100) continue;
        for (int16_t V:X) Quiet+=double(V)*V;
        for (int16_t V:Y) Fast+=double(V)*V;
    }
    assert(B.Rpm>A.Rpm*2. && Fast>Quiet*1.5 && B.Ignitions>A.Ignitions*2);
}
}

int main(int argc,char** argv)
{
    if (argc==1) {Check();return 0;}
    if (argc==2 && std::string_view(argv[1])=="scene22")
    {
        auto P=PosadkaWest::Loading();
        P.resize(9500*Ms);
        const auto A=PosadkaWest::Answer(3);
        P.insert(P.end(),A.begin(),A.end());
        P.resize(13500*Ms);
        return std::fwrite(P.data(),sizeof(int16_t),P.size(),stdout)==P.size() ? 0:1;
    }
    if (argc!=2 || std::string_view(argv[1])!="preview22") return 2;
    const auto P=Preview();
    return std::fwrite(P.data(),sizeof(int16_t),P.size(),stdout)==P.size() ? 0:1;
}
