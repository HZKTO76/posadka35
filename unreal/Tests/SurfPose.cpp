// №93. Запуск SurfPose <PosadkaData> <UtugBake>. Обе модели P35H из игры.
#include "PosadkaSurfPose.h"
#include "BridgeRig.h"
#include "PosadkaRailGrip.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaSurf;
namespace fs=std::filesystem;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
Point Minus(Point A,Point B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point WorldUE(const PosadkaFirst::Mark& M,Vec P)
{
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
Point World(const PosadkaFirst::Mark& M,Vec V){return WorldUE(M,V.UE(100));}
double Distance(Point A,Point B)
{
    const auto D=Minus(A,B);
    return std::hypot(D.X,D.Y,D.Z);
}

struct Review
{
    Span Arms,Legs,Speed[3],Sole,Deck,Rail,Clear,Hand[2],Entry[2],Top[2],Gap;
    Point Prior[2][11]{};
    double Inner=0.;
    int Tick=0;
    void Read(const Take& V,bool U,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,int Hz)
    {
        const double T=V.WaveTime(),Air=T-(U ? 5.11:4.34),Wet=Air-1.42;
        const auto M=X::Where(V,U);
        float B[27*12]{};
        const auto F=X::Face(V,U);
        const float Lids=F.Lids(X::Pose(V,U,Gait,Rig,B));
        assert(Lids>=0.f && Lids<=1.f);
        for (float A:B) assert(std::isfinite(A));
        if (!Tick)
        {
            auto Q=V;
            Q.Now=Phase::Answer;Q.T=6.;
            float Before[27*12]{};
            const auto Was=PosadkaCross::Face(Q,U);
            assert(Was==F && Was.Lids(PosadkaCross::Pose(Q,U,Gait,Rig,Before))==Lids);
            const auto Old=PosadkaCross::Where(Q,U);
            assert(M.X==Old.X && M.Y==Old.Y && M.Z==Old.Z && M.Yaw==Old.Yaw);
            assert(std::memcmp(B,Before,sizeof(B))==0);
        }
        // Глаза продолжают поворот с последней позы у диска.
        if (T>1.16 && T<=1.16+1./Hz)
        {
            float Before[27*12]{};
            PosadkaStairs::Pose(X::Motion::JoinKey(V),U,Gait,Rig,Before);
            for (int I=25*12;I<27*12;++I) assert(std::abs(B[I]-Before[I])<.01f);
        }
        const auto Track=[&](int I,Vec R)
        {
            const auto P=World(M,R);
            auto& Prev=Prior[U][I];
            if (Tick)
            {
                const double Velocity=Distance(P,Prev)*Hz*.01;
                const int Where=Air<0. ? 0:Wet<0. ? 1:2;
                Speed[Where].Add(Velocity);
            }
            Prev=P;
            return P;
        };
        const auto Head=Track(0,Get(B,4).Point({0,1.65f,.01f}));
        if (T>11.9) Top[U].Add(Head.Z+635.);
        for (int K:{5,9})
        {
            const float S=K==5 ? 1.f:-1.f;
            const auto Shoulder=Get(B,2).Point({S*.1803f,1.383f,-.005f});
            const auto Elbow=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
            const auto Wrist=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
            const auto Hip=Get(B,K+8).Point({S*.095f,.94f,0});
            const auto Knee=Get(B,K+9).Point({S*.095f,.5f,0});
            const auto Ankle=Get(B,K+10).Point({S*.095f,.08f,0});
            Arms.Add(std::sqrt((Elbow+Shoulder*(-1)).Size2())-.29);
            Arms.Add(std::sqrt((Wrist+Elbow*(-1)).Size2())-.255);
            Legs.Add(std::sqrt((Hip+Knee*(-1)).Size2())-.44);
            Legs.Add(std::sqrt((Ankle+Knee*(-1)).Size2())-.42);
            const int I=K==5 ? 1:6;
            Track(I,Elbow);Track(I+1,Wrist);Track(I+2,Knee);Track(I+3,Ankle);
            Track(I+4,Get(B,K+3).Point({S*.1783f,.69f,0}));
        }
        // У поручня проходим каждую вершину тела на каждом шаге,
        // лицо и волосы проверяем на 30 Гц. После ухода за край
        // достаточно проверить момент первого касания поверхности.
        if ((T>=2.7 && Air<.78) || (T<2.7 && Tick%(Hz/30)==0) || (Wet>-.08 && Wet<.07))
        {
            const PosadkaRailGrip::Contact Grip(V,U,B);
            Span Floor,Palms[2],Side;
            for (int Part:{PosadkaRig::Body,PosadkaRig::Face,PosadkaRig::Hair})
            {
                if (Part!=PosadkaRig::Body && (Air< -1.8 || Air>.72 || Tick%(Hz/30))) continue;
                for (const auto& J:Rig.Parts[Part].Rest)
                {
                    auto Local=PosadkaRig::Bone(B,J).Point(J.P).UE(100);
                    if (Part==PosadkaRig::Body) Grip.Apply(J,Local);
                    const auto Q=WorldUE(M,Local);
                    Side.Add(T<1.7 ? Q.Y:T<2.87 ? .60*Q.X+.80*Q.Y:Q.X);
                    Floor.Add(Q.Z);
                    if (Q.Y<210.) Deck.Add(Q.Z);
                    if (Q.Y<170. || Q.Y>220.) continue;
                    // Сплошная оболочка стоек, решётки, бордюра, скруглённой
                    // трубы и потёртой полосы металла поверх краски.
                    const double Y=std::abs(Q.Y-195.),Z=Q.Z-115.;
                    const double Tube=std::sqrt(Y*Y+Z*Z)-(std::abs(Q.X)<2.8 ? 3.48:3.16);
                    const double Wear=std::max(std::abs(Q.Y-194.785)-.215,std::abs(Z-3.12)-.047);
                    const double Post=std::max(Y-(std::abs(Q.X)<4.4 ? 4.4:3.),Q.Z-112.);
                    const double Curb=std::max(Y-11.,Q.Z-10.);
                    const double Bolt=std::max({std::abs(Q.X)-10.5,Y-8.5,Q.Z-13.84});
                    const double D=std::min({Tube,Wear,Post,Curb,Bolt});
                    Rail.Add(D);
                    const int K=J.Joint[0];
                    if (Part==PosadkaRig::Body && (K==7 || K==8 || K==11 || K==12 || (K>=21 && K<=24)))
                        Palms[J.P.X<0.f].Add(Tube);
                    else Clear.Add(D);
                }
            }
            if (Air<=-.55) Sole.Add(Floor.Lo);
            if (Air>-.735 && Air<-.086)
                for (auto& Palm:Palms) Hand[U].Add(Palm.Lo);
            if (Wet>-.08 && Wet<.07 && Floor.Lo<=-635.) Entry[U].Add(T);
            if (Tick%(Hz/30)==0 && T<=4.33)
            {
                if (!U) Inner=Side.Lo;
                else Gap.Add(Inner-Side.Hi);
            }
        }
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig[0]);BridgeRig(Rig[1]);
    std::puts("hz,ending,rhythm,frames,sole_lo,sole_hi,deck_cm,rail_cm,clear_cm,touch0_lo,touch0_hi,touch1_lo,touch1_hi,entry0_s,entry1_s,ground_m_s,air_m_s,wet_m_s,separation_cm,head0_cm,head1_cm");
    for (int Hz:{30,60,120}) for (int Ending:{5,6,7}) for (bool Rhythm:{false,true})
    {
        Take V;
        V.Now=Phase::Answer;
        V.T=6.-1./Hz;
        V.Pick=2;
        V.WaveEnding=Ending;
        V.Clock=36.22+.41*Hz+5.37*Ending+Rhythm;
        assert(V.Advance(1./Hz,0,false,false) && V.Now==Phase::Wave);
        Review R;
        for (;R.Tick<12*Hz;++R.Tick)
        {
            R.Read(V,false,Gait,Rig[0],Hz);
            R.Read(V,true,Gait,Rig[1],Hz);
            V.Advance(1./Hz,0,Rhythm && V.T>=1.65,false);
        }
        // На границе 12 с у выживших уже собственный эпилог. Не подаём
        // в позу пловца нулевой такт другой сцены.
        const auto After=Ending==6 ? Phase::Shore:Ending==7 ? Phase::Years:Phase::LastFrame;
        assert(V.Now==After && V.Rhythm==Rhythm);
        if (V.AtWave())
        {
            assert(Ending==5 && V.WaveTime()==12.);
            R.Read(V,false,Gait,Rig[0],Hz);
            R.Read(V,true,Gait,Rig[1],Hz);
            ++R.Tick;
        }
        std::printf("%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\n",
            Hz,Ending,Rhythm,R.Tick,R.Sole.Lo,R.Sole.Hi,R.Deck.Lo,R.Rail.Lo,R.Clear.Lo,
            R.Hand[0].Lo,R.Hand[0].Hi,R.Hand[1].Lo,R.Hand[1].Hi,R.Entry[0].Lo,R.Entry[1].Lo,
            R.Speed[0].Hi,R.Speed[1].Hi,R.Speed[2].Hi,R.Gap.Lo,R.Top[0].Hi,R.Top[1].Hi);
        std::fflush(stdout);
        assert(R.Arms.Within(-.00001,.00001) && R.Legs.Within(-.00001,.00001));
        assert(R.Sole.Within(-.01,.01) && R.Deck.Lo>-.01 && R.Rail.Lo>0. && R.Clear.Lo>0.);
        assert(R.Gap.Lo>9.);
        assert(R.Speed[0].Within(0.,5.) && R.Speed[1].Within(0.,13.) && R.Speed[2].Within(0.,13.));
        for (int I=0;I<2;++I)
        {
            assert(R.Hand[I].Within(0.,.1));
            assert(std::abs(R.Entry[I].Lo-(I ? 6.53:5.76))<=1./Hz+.003);
            if (Ending==5) assert(R.Top[I].Hi< -100.);
            else assert(R.Top[I].Within(7.,30.));
        }
    }
}
