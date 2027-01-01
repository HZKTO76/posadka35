// PhoneContact DATA UTUG [--aim]. Сборка с -DP35_PHONE_BEFORE для исходного хвата.
// Первые 1,9 с на площади. Обе руки в локальных сантиметрах телефона.
#define POSADKA_CONTACT_LIBRARY
#include "PassengerClearance.cpp"
#include "StationGesture.h"

namespace
{
Vec Foot(Vec P,Vec A,Vec B)
{
    const Vec U=B-A;
    return A+U*std::clamp((P-A).Dot(U)/std::max(1.e-20f,U.Size2()),0.f,1.f);
}

float ToFace(Vec P,const Triangle& T)
{
    const Vec U=T.B-T.A,V=T.C-T.A,N=Cross(U,V);
    const float D=N.Size2(),X=Cross(P-T.A,V).Dot(N),Y=Cross(U,P-T.A).Dot(N);
    if (D>1.e-18f && X>=0 && Y>=0 && X+Y<=D)
    {
        const float H=(P-T.A).Dot(N);
        return H*H/D;
    }
    return std::min({(P-Foot(P,T.A,T.B)).Size2(),(P-Foot(P,T.B,T.C)).Size2(),
                     (P-Foot(P,T.C,T.A)).Size2()});
}

// Квадрат расстояния. Кроме вершин и граней, учитываем внутренние точки рёбер.
float Distance2(const Triangle& A,const Triangle& B)
{
    if (A.PiercedBy(B) || B.PiercedBy(A)) return 0.f;
    const Vec X[]={A.A,A.B,A.C,A.A},Y[]={B.A,B.B,B.C,B.A};
    float Best=1.e9f;
    for (int I=0;I<3;++I)
    {
        Best=std::min({Best,ToFace(X[I],B),ToFace(Y[I],A)});
        for (int J=0;J<3;++J)
        {
            const Vec U=X[I+1]-X[I],V=Y[J+1]-Y[J],N=Cross(U,V),W=Y[J]-X[I];
            const float D=N.Size2(),S=Cross(W,V).Dot(N),T=Cross(W,U).Dot(N);
            if (D>1.e-18f && S>0 && T>0 && S<D && T<D)
                Best=std::min(Best,(U*(S/D)-V*(T/D)-W).Size2());
        }
    }
    return Best;
}

float Bound(const Box& A,const Box& B)
{
    const Vec U=A.Lo-B.Hi,V=B.Lo-A.Hi;
    return Vec{std::max({0.f,U.X,V.X}),std::max({0.f,U.Y,V.Y}),std::max({0.f,U.Z,V.Z})}.Size2();
}

void Nearest(const Surface& Device,const Triangle& T,const Box& Bounds,float& Best,int I=0)
{
    const auto& N=Device.Tree[I];
    if (Bound(N.Bounds,Bounds)>=Best) return;
    if (N.Left>=0)
    {
        int L=N.Left,R=N.Right;
        if (Bound(Device.Tree[L].Bounds,Bounds)>Bound(Device.Tree[R].Bounds,Bounds)) std::swap(L,R);
        Nearest(Device,T,Bounds,Best,L);
        Nearest(Device,T,Bounds,Best,R);
        return;
    }
    for (int J=N.Begin;J<N.End;++J)
    {
        Box B;
        B.Include(Device.Faces[J]);
        if (Bound(B,Bounds)<Best) Best=std::min(Best,Distance2(T,Device.Faces[J]));
    }
}

// Большие пальцы имеют отдельные кости. Остальные разделяем на исходном
// веере P35H по просветам между пальцами, до деформации общей фаланги.
int Digit(const PosadkaRig::Vertex& V)
{
    const int K=Joint(V),Offset=V.P.X>0.f ? 0:5;
    if (K==23 || K==24) return Offset;
    if (V.P.Y>.736f || (K!=7 && K!=8 && K!=11 && K!=12 && K!=21 && K!=22)) return -1;
    const float Z=100*V.P.Z,D=73-100*V.P.Y;
    return Offset+(Z>2.45f+.12f*D ? 1:Z>.25f-.16f*D ? 2:Z>-2.425f-.27f*D ? 3:4);
}

struct Gap
{
    float First=0,Last=0,Min=1.e6f,Max=0,Speed=0,At=0;
    int Frames=0;
    void Add(float Mm,int Hz,float Time)
    {
        if (!Frames++) First=Mm;
        else Speed=std::max(Speed,std::abs(Mm-Last)*Hz);
        Last=Mm;
        Max=std::max(Max,Mm);
        if (Mm<Min) {Min=Mm;At=Time;}
    }
};

void Sweep(const PosadkaRig::Model& Rig,const PosadkaGait::Library& Gait,const Surface& Device,bool Utug,bool Aim)
{
    const auto& Body=Rig.Parts[PosadkaRig::Body];
    std::vector<Vec> Local(Body.Rest.size());
    std::vector<std::pair<int,size_t>> Faces;
    for (size_t I=0;I<Body.Index.size();I+=3)
    {
        const auto Id=[&](size_t J){return Digit(Body.Rest[Body.Index[I+J]]);};
        const int A=Id(0),B=Id(1),C=Id(2);
        const int K=A==B || A==C ? A:B==C ? B:-1;
        if (K>=0) Faces.emplace_back(K,I);
    }
    const auto MeasurePads=[&](const PosadkaPassenger::Frame& F,float T)
    {
        float Bones[27*12]{};
        auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,true);
        PosadkaPassenger::Focus(F,Layer);
        Layer.Gaze(Rig,Bones,0);
        Gait.Sample(T,0,0,0,0,0,0,Bones,&Layer.Posture);
        PosadkaPassenger::Pose(F,Bones);
        const PosadkaPassenger::Mount Mount(F);
        Skin(Body,Bones,0,[&](size_t K,Vec P,Vec,Vec)
        {
            if (F.Hold()>0) PosadkaPassenger::Fingers(Mount,Body.Rest[K],P);
            const Vec D=Vec{-P.Y,P.Z,P.X}-Mount.Centre*100;
            Local[K]={D.Dot(Mount.Forward),D.Dot(Mount.Right),D.Dot(Mount.Up)};
        });
        std::array<float,10> Best;
        Best.fill(1.e9f);
        for (const auto& [K,I]:Faces)
        {
            const Triangle Face{Local[Body.Index[I]],Local[Body.Index[I+1]],Local[Body.Index[I+2]]};
            Box Bounds;
            Bounds.Include(Face);
            Nearest(Device,Face,Bounds,Best[K]);
        }
        return Best;
    };
    if (Aim)
    {
        // Корпус может быть близок к указательному пальцу при оторванном
        // большом. Для обеих рук измеряем именно треугольники подушечек.
        for (int Hz:{30,60,120}) for (float Yaw:{-18.f,18.f})
        {
            StationReview::Run R(Utug,false);
            Gap Thumbs[2]{};
            for (int Tick=0;Tick<=Hz*11/5;++Tick)
            {
                R.Step(Tick,Hz,Yaw,-6.f);
                if (Tick>Hz/2 && Tick<Hz*7/5) continue;
                const auto Best=MeasurePads(R.Pose,R.Take.Seconds);
                for (int Side=0;Side<2;++Side)
                    Thumbs[Side].Add(10.f*std::sqrt(Best[Side*5]),Hz,float(Tick)/Hz);
            }
            for (int Side=0;Side<2;++Side)
            {
                const auto& G=Thumbs[Side];
                std::printf("%d,%s,%.0f,%s,%d,%.4f,%.4f,%.4f\n",Hz,Utug ? "utug":"hero",Yaw,
                            Side ? "right":"left",G.Frames,G.Min,G.Max,G.Last);
                Check(G.Min>.20f && G.Max<1.f && std::abs(G.First-G.Last)<.01f,"thumb contact during aim");
            }
        }
        return;
    }
    Gap Report[3][10]{};
    // Частоты вложены. Измеряем заново каждую позу, включая границы дожима.
    for (int Tick=0;Tick<228;++Tick)
    {
        const float T=Tick/120.f;
        auto F=PosadkaPassenger::ShowPrint(Utug,T);
#ifdef P35_PHONE_BEFORE
        F.Middle=F.Ring=0.f;
#endif
        Check(F.Close,"missing phone insert");
        const auto Best=MeasurePads(F,T);
        for (int J=0;J<3;++J) if (Tick%(4>>J)==0)
            for (int K=0;K<10;++K) Report[J][K].Add(10*std::sqrt(Best[K]),30<<J,T);
    }
    constexpr const char* Names[]={"thumb","index","middle","ring","little"};
    for (int J=0;J<3;++J) for (int K=0;K<10;++K)
    {
        const auto& G=Report[J][K];
        std::printf("%d,%s,%s,%s,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",30<<J,Utug ? "utug":"hero",
            K<5 ? "left":"right",Names[K%5],G.Frames,G.First,G.Min,G.At,G.Max,G.Last,G.Speed);
        Check(G.Frames==(57<<J) && G.Min>0.f && G.Max<100.f,"phone crossing or missing digit");
        if (!K) Check(G.Max<1.f,"left thumb lost support");
        Check(std::abs(G.Last-G.First)<.05f,"grip not released");
#ifndef P35_PHONE_BEFORE
        if (K==7 || K==8)
        {
            const float Press=K==7 ? 1.8f:2.3f;
            Check(G.Min>.25f && G.Min<.65f && G.Speed<6.5f && std::abs(G.First-G.Min-Press)<.1f,"missing right pad pressure");
            continue;
        }
#endif
        Check(G.Max-G.Min<.01f,"unexpected finger movement");
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Aim=argc==4 && std::string(argv[3])=="--aim";
    if (argc!=3 && !Aim) return 2;
    const auto Device=Handset();
    PosadkaGait::Library Gait;
    const auto Clips=Read(fs::path(argv[1])/"runtime/hero.gait");
    Check(Gait.Load(Clips.data(),Clips.size()),"hero.gait");
    std::puts(Aim ? "hz,actor,yaw,side,frames,min_mm,max_mm,final_mm":
              "hz,actor,side,digit,frames,initial_mm,min_mm,at_s,max_mm,final_mm,peak_rate_mm_s");
    for (bool Utug:{false,true})
    {
        PosadkaRig::Model Rig;
        const auto Bytes=Read(fs::path(argv[Utug ? 2:1])/"runtime"/(Utug ? "utug.rig":"hero.rig"));
        Check(Rig.Load(Bytes.data(),Bytes.size()) && PosadkaUtug::IsWitness(Rig)==Utug,"passenger");
        if (!Utug) Check(PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig),"portrait");
        Sweep(Rig,Gait,Device,Utug,Aim);
    }
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"PhoneContact: %s\n",E.what());
    return 1;
}
