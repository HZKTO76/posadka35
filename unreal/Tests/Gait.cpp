// Из unreal: c++ -std=c++20 -O2 Tests/Gait.cpp -o gait && ./gait Content/PosadkaData/runtime/hero.gait
#include "../Source/Posadka35/PosadkaGait.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using PosadkaGait::Library;
using Frame=std::array<float,25*12>;
struct Point { float X,Y,Z; };

Point Apply(const Frame& F,int I,Point P)
{
    const auto Row=[&](int R)
    {
        const float* M=F.data()+12*I+4*R;
        return M[0]*P.X+M[1]*P.Y+M[2]*P.Z+M[3];
    };
    return {Row(0),Row(1),Row(2)};
}

float Length(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}

Frame Check(const Library& L,float Time,float Phase,float Move,float Run,float Air,float Vertical,float Steering=2)
{
    Frame F;
    L.Sample(Time,Phase,Move,Run,Air,Vertical,Steering,F.data());
    for (float V : F) assert(std::isfinite(V));
    for (int I=0; I<25; ++I)
    {
        const float* M=F.data()+12*I;
        for (int R=0; R<3; ++R) for (int S=0; S<=R; ++S)
        {
            float Dot=0;
            for (int J=0; J<3; ++J) Dot+=M[R*4+J]*M[S*4+J];
            assert(std::abs(Dot-float(R==S))<2.e-5f);
        }
    }
    for (int J : {13,17})
    {
        const float X=J==13 ? .095f : -.095f;
        const Point Hip=Apply(F,J,{X,.94f,0}), Knee=Apply(F,J+1,{X,.50f,0});
        const Point Ankle=Apply(F,J+2,{X,.08f,0});
        assert(std::abs(Length(Hip,Knee)-.44f)<2.e-5f);
        assert(std::abs(Length(Knee,Ankle)-.42f)<2.e-5f);
        // Кость вдоль полюса ИК не должна разворачивать ткань на 180°.
        assert(F[J*12]>.8f && F[(J+1)*12]>.8f);
    }
    return F;
}

float Difference(const Frame& A,const Frame& B)
{
    float D=0;
    for (std::size_t I=0; I<A.size(); ++I) D=std::max(D,std::abs(A[I]-B[I]));
    return D;
}

void Cycle(const Library& L,float Run)
{
    const float Stride=Library::StrideCm(Run)*.01f;
    const auto At=[&](float P){return Check(L,0,P,1,Run,0,0);};
    const auto First=At(0);
    assert(First==At(1) && First==At(-1));
    assert(Difference(At(.99999f),At(.00001f))<.002f);
    float Error=0;
    for (int J : {15,19})
    {
        const Point Bind{J==15 ? .095f : -.095f,.08f,0};
        const float Contact=(J==15 ? 0.f : .5f)+(Run ? .08f : .22f);
        const Point Start=Apply(At(Contact),J,Bind);
        for (int I=0; I<=80; ++I)
        {
            const float Advance=.001f*I;
            Point End=Apply(At(Contact+Advance),J,Bind);
            End.Z+=Advance*Stride;
            Error=std::max(Error,Length(Start,End));
        }
    }
    assert(Error<.0005f);
    std::printf("Cycle %.3f cm, foot slip during midstance %.3f mm\n",Stride*100,Error*1000);
}
}

int main(int Argc,char** Argv)
{
    if (Argc>2) return 2;
    std::ifstream Input(Argc==2 ? Argv[1] : "Content/PosadkaData/runtime/hero.gait",std::ios::binary);
    if (!Input && Argc==1) Input.open("unreal/Content/PosadkaData/runtime/hero.gait",std::ios::binary);
    assert(Input);
    std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(Input),{});
    Library L;
    const Frame Identity=Check(L,0,0,0,0,0,0);
    assert(!L.SupportsFootIK());
    assert(!L.Load(nullptr,Data.size()));
    assert(L.Load(Data.data(),Data.size()));
    assert(L.SupportsFootIK());
    // Иерархия и кватернионы допустимы, но IK с фиксированной длиной костей
    // применять нельзя. Проверяем обе стороны и все три оси.
    for (int J=13;J<=20;++J) for (int Axis=0;Axis<3;++Axis)
    {
        auto Other=Data;
        const float Offset=.23f;
        std::memcpy(Other.data()+32+16*J+4+4*Axis,&Offset,sizeof(Offset));
        Library Foreign;
        assert(Foreign.Load(Other.data(),Other.size()) && !Foreign.SupportsFootIK());
    }
    const auto Idle=Check(L,0,0,0,0,0,0);
    assert(Identity!=Idle && Idle==Check(L,16,0,0,0,0,0));
    assert(Difference(Idle,Check(L,15.999f,0,0,0,0,0))<.001f);
    assert(Difference(Idle,Check(L,4,0,0,0,0,0))>.01f);
    for (const auto Size : {std::size_t(0),Data.size()/2,Data.size()-1})
        assert(!L.Load(Data.data(),Size));
    for (int Pos : {0,4,12,24,32,36,432,444})
    {
        auto Copy=Data;
        std::fill_n(Copy.data()+Pos,4,0x7f);
        assert(!L.Load(Copy.data(),Copy.size()));
    }
    Data.push_back(0);
    assert(!L.Load(Data.data(),Data.size()) && Idle==Check(L,0,0,0,0,0,0));
    assert(L.SupportsFootIK());
    assert(Library::StrideCm(0)==159.f && std::abs(Library::StrideCm(1)-300.91125f)<.0001f);
    Cycle(L,0);
    Cycle(L,1);
    const Point Bind{.095f,.08f,0};
    const auto Leg=[&](float V){return Apply(Check(L,0,0,1,1,1,V),15,Bind);};
    assert(Leg(-335).Y<Leg(0).Y && Leg(335).Y>Leg(0).Y && std::abs(Leg(0).Y-.30f)<.0001f);
    const auto Drive=[&](float Steer){return Check(L,0,0,0,0,0,0,Steer);};
    assert(std::abs(Apply(Drive(0),0,{0,.94f,0}).Y-.24f)<.0001f);
    assert(Drive(1)[4*12+2]<0 && Drive(-1)[4*12+2]>0);
    assert(Drive(1)[7*12+7]!=Drive(-1)[7*12+7]);
    for (int I=0; I<=1000; ++I)
    {
        const float T=I*.001f;
        Check(L,T*16,T*7,T,1-T,T,(T-.5f)*2000);
        Drive(T*2-1);
    }
    const float Bad=std::numeric_limits<float>::quiet_NaN();
    assert(Idle==Check(L,Bad,Bad,Bad,Bad,Bad,Bad,Bad));
    std::puts("Gait OK");
}
