// Tests/WarmKasper.cpp path/to/runtime/kasper_melange.rig > warm-kasper.csv
#include "PosadkaWarmKasper.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using P=PosadkaWarm::Phase;
using Animation=PosadkaWarm::Acting::Performance;
using Pose=std::array<float,27*12>;

struct Samples
{
    float HandTable=999,HandBody=999,Travel=0,Open=0,Down=0,Aperture=0;
    int Speech=0,Blinks=0;
    unsigned Phases=0;
};

// Оболочка корпуса в каждой полосе высотой 1 см. Пять опорных
// плоскостей на каждую сторону, запас ±3 см по высоте. Приводим
// кисти к исходной стойке в системе движущейся груди.
struct Clearance
{
    std::array<std::array<float,5>,190> Torso{};
    constexpr static float NX[]={1.f,.8660254f,.70710678f,.5f,0.f};
    constexpr static float NZ[]={0.f,.5f,.70710678f,.8660254f,1.f};
    std::vector<Vertex> Hands;
    explicit Clearance(const Model& Rig)
    {
        for (const auto& V:Rig.Parts[Body].Rest)
        {
            const int J=V.Joint[0];
            if (J==7 || J==8 || J==11 || J==12 || J>=21) Hands.push_back(V);
            if (J<=2 || (J>=13 && J<=20))
            {
                const int H=int(V.P.Y*100);
                for (int I=std::max(0,H-3);I<=H+3;++I)
                    for (size_t D=0;D<5;++D)
                    {
                        auto& Limit=Torso.at(I)[D];
                        Limit=std::max(Limit,100*(NX[D]*std::abs(V.P.X)+NZ[D]*V.P.Z));
                    }
            }
        }
        assert(Hands.size()>1500);
    }

    void Frame(const Pose& Matrices,const Animation& F,Samples& Stats) const
    {
        for (const auto& V:Hands)
        {
            const Vec Hand=Bone(Matrices.data(),V).Point(V.P).UE(100);
            const Vec Palm=Bone(Matrices.data(),V).Point(V.P);
            const Vec A=Palm+F.Chest.Point({})*(-1.f);
            const Vec Local{A.Dot(F.Chest.Rotate({1,0,0})),A.Dot(F.Chest.Rotate({0,1,0})),A.Dot(F.Chest.Rotate({0,0,1}))};
            float Lateral=-999;
            for (size_t D=0;D<5;++D)
                Lateral=std::max(Lateral,100*(NX[D]*std::abs(Local.X)+NZ[D]*Local.Z)-Torso.at(int(Local.Y*100))[D]);
            Stats.HandBody=std::min(Stats.HandBody,Lateral);
            Stats.Travel=std::max(Stats.Travel,Hand.Z-100.f*V.P.Y);
            // Перенос в координаты киоска. Каспер у края с Y=146 и углом −109°.
            constexpr float C=-.325568154f,S=-.945518576f;
            const float X=C*Hand.X-S*Hand.Y,Y=146+S*Hand.X+C*Hand.Y;
            const float Gap=std::max({std::abs(X)-23.f,std::abs(Y)-78.f,Hand.Z-103.f});
            Stats.HandTable=std::min(Stats.HandTable,Gap);
        }
    }
};

void LayerCheck(const Model& Rig,const Animation& F,const Pose& M)
{
    for (int L=0;L<Glasses;++L)
    {
        const auto& Part=Rig.Parts[L];
        Skin(Part,M.data(),F.Closed,[&](size_t I,Vec X,Vec N,Vec T)
        {
            F.Shape(L,Part.Rest[I],X);
            assert(X.Valid(210) && std::abs(N.Size2()-1)<.0002f && std::abs(T.Dot(N))<.001f);
        });
    }
}

void Stage(const Model& Rig,const Clearance& Check,int Pick,int Hz,bool Retry)
{
    PosadkaWarm::Take V;
    V.Now=P::Arrival;V.Past=Pick;
    Samples Stats;
    Pose M{};
    int Frames=0;
    while (V.Now!=P::Review || V.T<2.8-1.e-6)
    {
        assert(++Frames<32*Hz);
        const auto F=PosadkaWarm::Kasper(Rig,V,M.data());
        assert(F.Focused && F.Closed>=0 && F.Closed<=1);
        if (F.Closed>.99f) ++Stats.Blinks;
        if (F.Face.Jaw>0) {assert(V.KasperSpeaks());++Stats.Speech;}
        if (F.Face.Jaw>Stats.Open)
        {
            Stats.Open=F.Face.Jaw;
            if (Stats.Open>.86f && Hz==30) LayerCheck(Rig,F,M);
        }
        const unsigned Bit=1u<<unsigned(V.Now);
        if (!(Stats.Phases&Bit))
        {
            Pose Again{};
            const auto R=PosadkaWarm::Kasper(Rig,V,Again.data());
            assert(M==Again && F.Face==R.Face && F.Closed==R.Closed);
            if (Hz==30) LayerCheck(Rig,F,M);
        }
        Stats.Phases|=Bit;
        Check.Frame(M,F,Stats);
        // Парные точки на центральной кромке верхней и нижней губ.
        const auto Lip=[&](size_t I)
        {
            const auto& Vtx=Rig.Parts[Face].Rest.at(I);
            Vec X=Bone(M.data(),Vtx).Point(Vtx.P).UE(100);
            F.Shape(Face,Vtx,X);
            return X;
        };
        const float Gap=(Lip(1769)+Lip(2231)*(-1.f)).Dot(F.Head.Rotate({0,1,0}).UE())*10.f;
        assert(Gap>0 && Gap<6 && (V.KasperSpeaks() || Gap<.1f));
        Stats.Aperture=std::max(Stats.Aperture,Gap);
        for (int Eye:{0,1})
        {
            const auto& Both=Rig.Parts[Eyes].Rest;
            const auto& Pole=Both[Eye*(Both.size()/2)];
            const auto Aim=Bone(M.data(),Pole);
            assert((Aim.Point(Rig.Centers[Eye])+F.Head.Point(Rig.Centers[Eye])*(-1)).Size2()<1.e-10f);
            const auto Ray=Aim.Rotate(Pole.P+Rig.Centers[Eye]*(-1)).Unit().UE();
            if (V.Now==P::Sketch && V.T>.8)
            {
                assert(Ray.Z<-.32f && Ray.Y>0);
                const auto EyePoint=Aim.Point(Rig.Centers[Eye]).UE(100);
                const auto Target=EyePoint+Ray*((103.f-EyePoint.Z)/Ray.Z);
                constexpr float C=-.325568154f,S=-.945518576f;
                assert(std::abs(C*Target.X-S*Target.Y)<23.f && std::abs(146+S*Target.X+C*Target.Y)<78.f);
                Stats.Down=std::max(Stats.Down,-Ray.Z);
            }
            if (V.Now==P::Arrival) assert(std::abs(Ray.Z)<.1f && Ray.Y>.20f && Ray.Y<.47f);
        }
        const bool Choose=V.Now==P::Choose && V.T>.32;
        const bool Miss=V.Now==P::Miss && V.T>.96;
        const bool Press=V.Now==P::Wait && (!Retry || V.Assist) && V.T+1.e-6>=V.Centre();
        V.Advance(1./Hz,Choose ? Pick:Miss ? 2:0,Press);
    }
    assert(V.Pick==Pick && V.Assist==Retry);
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%x\n",
        Hz,Pick,Retry,Frames,Stats.Speech,Stats.Blinks,Stats.Open,Stats.Down,
        Stats.Travel,Stats.HandTable,Stats.HandBody,Stats.Aperture,Stats.Phases);
    assert(Stats.Down>.4f && Stats.Blinks>0 && Stats.Speech>Hz*3 && Stats.Open>.72f);
    assert(Stats.HandTable>1 && Stats.HandBody>2 && Stats.Travel>25 && Stats.Aperture>3);
    assert(Stats.Phases==(Retry ? 0x3feu:0x3deu));
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Model Rig;
    assert(Rig.Load(Bytes.data(),Bytes.size()) && PosadkaKasper::FitTongue(Rig));
    const Clearance Check(Rig);
    std::puts("hz,pick,retry,frames,speech,eyes_closed,max_jaw,look_down,hand_rise_cm,table_cm,torso_cm,lip_gap_mm,phases_hex");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Retry:{false,true})
        Stage(Rig,Check,Pick,Hz,Retry);
}
