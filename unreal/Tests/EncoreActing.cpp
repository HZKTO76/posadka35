// EncoreActing hero.gait utug.rig Voices/Keys. Компилировать с -ISource/Posadka35.
#include "PosadkaDelivery.h"
#include <algorithm>
#include <filesystem>
#include <cstdint>
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaEncore;

template<typename T>
void Load(T& Object,const char* Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<unsigned char> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && Object.Load(Bytes.data(),Bytes.size()));
}
Vec operator-(Vec A,Vec B){return A+B*(-1.f);}
float Distance(Vec A,Vec B){return std::sqrt((A-B).Size2());}
float Angle(Vec A,Vec B){return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*57.29578f;}
}
namespace
{
struct Line
{
    const char* Key;
    float Start;
    bool Friend=false,Solo=false;
};
// Коэффициент Пирсона между раскрытием челюсти и локальным RMS.
// Другое окно и шаг, чем при подготовке кривых. Это не проверка фонем.
double Fit(const std::filesystem::path& Dir,const Line& Part,int Hz)
{
    std::ifstream In(Dir/(std::string(Part.Key)+".pcm"),std::ios::binary);
    std::vector<unsigned char> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && Data.size()>48000 && Data.size()%2==0);
    double X=0,Y=0,XX=0,YY=0,XY=0,N=0;
    const int Samples=int(Data.size()/2);
    for (int I=0;I<Samples;I+=24000/Hz)
    {
        double Power=0;
        const int A=std::max(0,I-720),B=std::min(Samples,I+720);
        for (int J=A;J<B;++J)
        {
            const int P=int16_t(Data[J*2]+256*Data[J*2+1]);
            Power+=double(P)*P;
        }
        const float T=Part.Start+I/24000.f;
#ifdef P35_BEFORE_ACTING
        const auto Cue=PosadkaFace::Recording(Part.Friend,true,T);
#else
        const auto Cue=PosadkaFace::Recording(Part.Friend,true,T,0.f,Part.Solo);
        assert(PosadkaFace::Recording(!Part.Friend,true,T,0.f,Part.Solo).Jaw==0);
#endif
        const double U=std::sqrt(Power/(B-A)),V=Cue.Jaw;
        X+=U; Y+=V; XX+=U*U; YY+=V*V; XY+=U*V; ++N;
    }
    const double R=(N*XY-X*Y)/std::sqrt((N*XX-X*X)*(N*YY-Y*Y));
    assert(std::isfinite(R));
    return R;
}
}

int main(int argc,char** argv)
{
    assert(argc==4);
    PosadkaGait::Library Gait;
    Model Rig;
    Load(Gait,argv[1]);
    Load(Rig,argv[2]);
    constexpr Line Parts[]={{"keys_bet_tsarev_01",0},{"keys_bet_utug_01",3.2f,true},
        {"keys_bet_tsarev_02",6.4f},{"keys_bet_tsarev_03",14},{"keys_bet_tsarev_04",14,false,true}};
    std::puts("hz,point_m,ask_m,wrist_peak_mps,tip_bone_peak_mps,elbow_min_deg,wrist_max_deg,rms_t1,rms_u1,rms_t2,rms_t3,rms_t4");
    for (int Hz:{30,60,120})
    {
        Vec Prev{},Tip{};
        float Speed=0,Peak=0,Flex=0,Elbow=180,Point=0,Ask=0;
        for (int I=0;I<=16*Hz;++I)
        {
            const float T=I/float(Hz);
            std::array<float,324> M{};
            auto* B=M.data();
            Pose(true,T,Gait,Rig,B);
            Vec S=Get(B,5).Point({.1803f,1.383f,-.005f});
            Vec E=Get(B,6).Point({.1803f,1.093f,-.005f});
            Vec H=Get(B,7).Point({.1803f,.838f,-.005f});
            Vec F=Get(B,8).Point({.1783f,.723f,-.0027f});
            Vec Last=Get(B,21).Point({.13525f,.645f,.051375f});
            if (I==int(std::round(4.53*Hz))) Point=H.Y;
            if (I==int(std::round(5.75*Hz))) Ask=H.Y;
            if (I)
            {
                Speed=std::max(Speed,Distance(H,Prev)*Hz);
                Peak=std::max(Peak,Distance(Last,Tip)*Hz);
            }
            Elbow=std::min(Elbow,Angle(S-E,H-E));
            Flex=std::max(Flex,Angle(H-E,F-H));
            Prev=H;
            Tip=Last;
#ifndef P35_BEFORE_ACTING
            std::array<float,324> Other{};
            Pose(true,T,Gait,Rig,Other.data(),true);
            auto A=PosadkaFace::Recording(true,true,T),C=PosadkaFace::Recording(true,true,T,0.f,true);
            if (I<=14*Hz || I==16*Hz)
                assert(M==Other && A.Smile==C.Smile && A.Tension==C.Tension);
            if (T>15.1f && T<15.4f)
                assert(M!=Other && A.Smile>C.Smile && C.Tension>A.Tension);
            Pose(true,T,Gait,Rig,Other.data());
            assert(M==Other);
#endif
        }
        std::printf("%d,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f",Hz,Point,Ask,Speed,Peak,Elbow,Flex);
        double Worst=1;
        for (auto& Part:Parts)
        {
            const double R=Fit(argv[3],Part,Hz);
            Worst=std::min(Worst,R);
            std::printf(",%.4f",R);
        }
        std::puts("");
        std::fflush(stdout);
#ifndef P35_BEFORE_ACTING
        assert(Worst>.72 && Point>1.48f && Ask>1.45f);
        assert(Speed<2.25f && Peak<3.4f && Flex<36.f && Elbow>40.f);
#endif
    }
}
