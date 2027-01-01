// №93. RailGrip <PosadkaData> <UtugBake> [--baseline]. Положение каждой
// кисти в мире после скиннинга, без обращения к целям решателя хвата.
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
using namespace PosadkaRig;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
namespace fs=std::filesystem;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}

struct Range
{
    float Lo=1e6f,Hi=-1e6f;
    void Add(float X) {assert(std::isfinite(X));Lo=std::min(X,Lo);Hi=std::max(X,Hi);}
};

bool Hand(const Vertex& J)
{
    const int K=J.Joint[0];
    return K==7 || K==8 || K==11 || K==12 || (K>=21 && K<=24);
}

float Length(Vec V){return std::sqrt(V.Size2());}
float Tube(Vec P){return std::hypot(P.Y-195.f,P.Z-115.f)-3.16f;}

// Проецируем отрезок на поперечное сечение трубы. Минимум на ребре
// может оказаться внутри металла при обеих вершинах снаружи.
float Gap(Vec A,Vec B)
{
    const auto D=B+A*(-1);
    const float W=((195.f-A.Y)*D.Y+(115.f-A.Z)*D.Z)/std::max(1e-16f,D.Y*D.Y+D.Z*D.Z);
    const float Dist=Tube(A+D*std::clamp(W,0.f,1.f));
    // Следы цинка с верхней стороны. Для всего диапазона ширин
    // D из CrossBridge берём прямоугольник от Y−1.5D до Y−0.5D.
    if (std::max(A.Z,B.Z)<118.073f || std::min(A.Z,B.Z)>118.167f) return Dist;
    float Lo=0.f,Hi=1.f;
    const auto Cut=[&](float P,float Delta,float L,float H)
    {
        if (std::abs(Delta)<1e-8f) return P>=L && P<=H;
        const float From=(L-P)/Delta,To=(H-P)/Delta;
        Lo=std::max(Lo,std::min(From,To));Hi=std::min(Hi,std::max(From,To));
        return Lo<=Hi;
    };
    if (Cut(A.Y,D.Y,194.355f,194.915f) && Cut(A.Z,D.Z,118.073f,118.167f)) return std::min(0.f,Dist);
    return Dist;
}

struct Sample
{
    Range Palm,Finger,Tip,Thumb,Distal,Under;
    Vec Low{};
    int Near=0;
    float Shift=0.f;
    void Read(const Vertex& J,Vec Q)
    {
        const int K=J.Joint[0];
        const float D=Tube(Q);
        if (D<.25f) ++Near;
        if (K==23 || K==24) Thumb.Add(D);
        else if (K==7 || K==11) Palm.Add(D);
        else
        {
            Finger.Add(D);
            if (K==21 || K==22)
            {
                Distal.Add(D);
                if (Q.Y>195.f && Q.Z<115.f) Under.Add(Q.X);
                if (Q.Z<Tip.Lo) Low=Q;
                Tip.Add(Q.Z);
            }
        }
    }
};

struct Results
{
    Range Onset,Release,Wrap,TubeGap,SweepGap,Stretch,Palm,Finger,Thumb,Distal,X,Y,Z,Near,Slip,Shift,Turn,Speed;
    int Edges=0;
    double Strain2=0.;
    int Frames=0;

    void Hold(const Sample& S)
    {
        ++Frames;
        Palm.Add(S.Palm.Lo);Finger.Add(S.Finger.Lo);Thumb.Add(S.Thumb.Lo);
        Distal.Add(S.Distal.Lo);
        Wrap.Add(std::max(0.f,S.Under.Hi-S.Under.Lo));
        X.Add(S.Low.X);Y.Add(S.Low.Y);Z.Add(S.Low.Z);Near.Add(float(S.Near));
    }
    void Report(int Hz,bool U,int Side,bool Base) const
    {
        assert(Frames>=.27*Hz && Edges>0);
        std::printf("%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.0f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.3f\n",
            Hz,U,Side,Frames,TubeGap.Lo,Stretch.Lo,Stretch.Hi,Palm.Hi,Finger.Hi,Thumb.Hi,
            X.Lo,Y.Lo,Z.Hi,Near.Lo,Slip.Hi,Shift.Hi,Turn.Hi,Speed.Hi,SweepGap.Lo,Distal.Hi,std::sqrt(Strain2/Edges),Wrap.Lo);
        std::fflush(stdout);
        assert(TubeGap.Lo>0.f && SweepGap.Lo>0.f);
        assert(Slip.Hi>=0.f && Slip.Hi<.05f && Speed.Hi<10.f);
        assert(Palm.Hi<.5f && Thumb.Hi<.1f && Finger.Hi<.15f && Distal.Hi<.22f);
        const float WristX=(U ? -88.f:90.f)+(Side ? -29.7f:29.7f);
        assert(X.Lo>WristX-10.f && X.Hi<WristX+10.f);
        assert(Stretch.Lo>.35f && Stretch.Hi<1.75f && std::sqrt(Strain2/Edges)<.15);
        if (Base) return;
        // Пальцы огибают внешнюю сторону трубы и опускаются ниже её оси.
        assert(Z.Hi<113.f && Z.Lo>110.f && Y.Lo>197.f && Y.Hi<200.f);
        assert(Wrap.Lo>8.f && Near.Lo>=20 && Palm.Hi<.12f);
        assert(Turn.Hi>1.f && Shift.Hi>5.f && Shift.Hi<11.f);
        // На подходе и при отпускании видим промежуточные позы.
        assert(Onset.Lo<.2f && Onset.Hi>3.f && Release.Lo<.2f && Release.Hi>3.f);
    }
};

void Test(const PosadkaGait::Library& Gait,const Model& Rig,int Hz,bool U,bool Base)
{
    const auto& S=Rig.Parts[Body];
    std::vector<Vec> SkinP(S.Rest.size()),World(S.Rest.size()),Prev(S.Rest.size()),First(S.Rest.size());
    std::vector<Vec> Offset(S.Rest.size());
    Results Out[2];
    // До отрыва выбор финала не меняет хват. На каждой частоте
    // берём другую ветку и фазу фоновой анимации.
    Take V;
    V.Now=Phase::Wave;V.WaveEnding=Hz==30 ? 5:Hz==60 ? 6:7;V.Pick=2;V.Pass=true;V.Rhythm=Hz==60;
    const double Launch=U ? 5.11:4.34;
    const int Begin=int((Launch-1.2)*Hz);
    for (int Tick=Begin;Tick<=(Launch+.28)*Hz;++Tick)
    {
        V.T=double(Tick)/Hz;V.Clock=V.T+13.47+Hz;
        const double T=V.WaveTime()-Launch;
        const bool Hold=T>=-.56 && T<=-.255;
        const auto M=PosadkaSurf::Where(V,U);
        const float Angle=M.Yaw*std::numbers::pi_v<float>/180.f;
        const float C=std::cos(Angle),D=std::sin(Angle);
        float B[27*12]{};
        PosadkaSurf::Pose(V,U,Gait,Rig,B);
        const PosadkaRailGrip::Contact Grip(V,U,B);
        if (Hold && !Out[0].Frames)
        {
            auto Other=V;
            Other.Pick=1;
            assert(!PosadkaRailGrip::Contact(Other,U,B).Active);
            Other.Pick=2;Other.Now=Phase::Answer;
            assert(!PosadkaRailGrip::Contact(Other,U,B).Active);
        }
        Sample Now[2];
        Skin(S,B,0.f,[&](size_t I,Vec P,Vec N,Vec Tangent)
        {
            const auto& J=S.Rest[I];
            const auto Original=N,Across=Tangent;
            SkinP[I]=P;
            if (!Base) Grip.Apply(J,P,&N,&Tangent);
            const bool H=Hand(J);
            if (!H || T<-.81 || T>-.02)
            {
                assert((P+SkinP[I]*(-1)).Size2()==0.f && (N+Original*(-1)).Size2()==0.f);
                assert((Tangent+Across*(-1)).Size2()==0.f);
            }
            const Vec Q{M.X+P.X*C-P.Y*D,M.Y+P.X*D+P.Y*C,M.Z+P.Z};
            World[I]=Q;
            if (!H) return;
            assert(std::abs(N.Size2()-1.f)<.001f && std::abs(Tangent.Size2()-1.f)<.001f);
            assert(std::abs(N.Dot(Tangent))<.001f);
            const int Side=J.P.X<0.f;
            auto& R=Out[Side];
            const auto Delta=P+SkinP[I]*(-1);
            assert(Length(Delta+Offset[I]*(-1))*Hz<120.f);
            Offset[I]=Delta;
            Now[Side].Shift=std::max(Now[Side].Shift,Length(Delta));
            R.Turn.Add(Length(N+Original*(-1)));
            if (Tick>Begin)
            {
                R.Speed.Add(Length(Q+Prev[I]*(-1))*Hz*.01f);
                R.SweepGap.Add(Gap(Prev[I],Q));
            }
            Prev[I]=Q;
            if (!Hold) return;
            Now[Side].Read(J,Q);
            if (!R.Frames) First[I]=Q;
            if (Tube(First[I])<.5f) R.Slip.Add(Length(Q+First[I]*(-1)));
        });
        for (size_t I=0;I<S.Index.size();I+=3)
        {
            for (int K:{0,1,2})
            {
                const int A=S.Index[I+K],E=S.Index[I+(K+1)%3];
                if (!Hand(S.Rest[A]) && !Hand(S.Rest[E])) continue;
                auto& R=Out[S.Rest[A].P.X<0.f];
                const float Before=Length(SkinP[A]+SkinP[E]*(-1));
                // Ниже 0,5 мм на отношение длин сильнее влияет квантование.
                if (Before>.05f)
                {
                    const float Ratio=Length(World[A]+World[E]*(-1))/Before;
                    R.Stretch.Add(Ratio);
                    if (Hold)
                    {
                        assert(Ratio>.55f);
                        R.Strain2+=(Ratio-1.)*(Ratio-1.);
                        ++R.Edges;
                    }
                }
                R.TubeGap.Add(Gap(World[A],World[E]));
            }
        }
        for (int Side:{0,1})
        {
            auto& R=Out[Side];
            const float Shift=Now[Side].Shift;
            if (Hold) R.Hold(Now[Side]);
            else if (T<-.56) R.Onset.Add(Shift);
            else R.Release.Add(Shift);
            R.Shift.Add(Shift);
        }
    }
    for (int Side:{0,1}) Out[Side].Report(Hz,U,Side,Base);
}
}

int main(int argc,char** argv)
{
    assert(argc==3 || (argc==4 && std::strcmp(argv[3],"--baseline")==0));
    PosadkaGait::Library Gait;
    Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig[0]);BridgeRig(Rig[1]);
    std::puts("hz,utug,right,hold_frames,gap_cm,edge_min,edge_max,palm_cm,finger_cm,thumb_cm,tip_x,tip_y,tip_z,near_vertices,slip_cm,shift_cm,normal_delta,speed_m_s,swept_gap_cm,distal_gap_cm,edge_rms,wrap_width_cm");
    for (int Hz:{30,60,120}) for (bool U:{false,true})
        Test(Gait,Rig[U],Hz,U,argc==4);
}
