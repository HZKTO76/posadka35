// Рамки проёмов и наружная отделка до формовки металла. Размеры в см.
// Стекло, окантовка и двери остаются на соответствующих разрушаемых узлах.
#pragma once
#include "P35Refine.h"
#include <numbers>
#include <string_view>

namespace PosadkaBake::WindowFrame
{
struct Section
{
    double Half,Base,Top,A,Header,B,C,Rear,Foot,Upper,Lower;
};

// Стойки задаются на уровне подоконника и водостока. Геометрия стекла
// задаёт поперечный наклон, продольную кривизну добавляет Coachwork::Form.
inline constexpr Section Profiles[]={
    {83,95,141.5,79,26,-24,-78.3,-180,-203,8,10.9},   // 2104
    {81,95,140.5,79,26,-24,-77.8,-84,-132,13.6,24.8}, // 2106
    {82.5,92,135.5,95,16,-34,-79.8,-112,-186,15.7,34.8},
    {83,93,136.5,97,20,-30,-80.3,-100,-180,12,28.7},
    {84,95,138.5,97,30,-20,-81.3,-86,-146,18,30.8},
    {85,100,146.5,101,32,-18,-80.8,-88,-148,18,30.8},
    {85,96,140.5,97,30,-20,-81.3,-86,-146,18,30.8}
};

struct Sweep
{
    int Model,Side;
    const Section& P;
    FRefinedSection& Mesh;

    // Эллиптический профиль с замкнутыми торцами. Вся окантовка идёт
    // по уклону стекла, в том числе её край у форточки и углы.
    void Strip(double X0,double T0,double X1,double T1,double Width,double Depth,
               double Lift,int Shade,bool Chrome=false)
    {
        const double H=P.Top-P.Base,W=P.Half-7.5;
        const double Slope=(P.Half*(Model<2 ? .725 : .69)-W)/H;
        const double DX=X1-X0,DZ=(T1-T0)*H;
        const double Length=std::hypot(DX,DZ);
        if (Length<.01) return;
        const double NX=-DZ/Length,NZ=DX/Length;
        const int Segments=std::max(1,int(std::ceil(Length/4.)));
        constexpr unsigned N=8;
        const auto Start=std::uint32_t(Mesh.Vertices.size());
        const auto Grey=std::uint8_t(Shade);
        for (int I=0;I<=Segments;++I)
        {
            const double T=double(I)/Segments;
            for (unsigned J=0;J<N;++J)
            {
                const double Angle=2*std::numbers::pi*J/N;
                const double C=std::cos(Angle),S=std::sin(Angle);
                const double X=X0+DX*T+NX*Width*C;
                const double Z=T0*H+DZ*T+NZ*Width*C;
                const double Phi=std::numbers::pi*Z/H;
                const double Y=W+Slope*Z+.4*std::sin(Phi)-.8+Lift+Depth*S;
                const double A=NX*Depth*C,B=Width*S,D=NZ*Depth*C-B*(Slope+.4*std::numbers::pi*std::cos(Phi)/H);
                const double Len=std::hypot(A,B,D);
                Mesh.Vertices.push_back({{float(X),float(Side*Y),float(P.Base+Z)},
                   {float(A/Len),float(Side*B/Len),float(D/Len)},
                   {Chrome ? -12.18f : -12.51f,Chrome ? -12.96f : -12.f},{Grey,Grey,Grey,255}});
            }
        }
        auto Triangle=[&](std::uint32_t A,std::uint32_t B,std::uint32_t C)
        {
            if (Side<0) std::swap(B,C);
            Mesh.Indices.insert(Mesh.Indices.end(),{A,B,C});
        };
        for (int I=0;I<Segments;++I)
        for (unsigned J=0;J<N;++J)
        {
            const auto A=Start+I*N+J,B=Start+I*N+(J+1)%N;
            Triangle(A,B,A+N);
            Triangle(B,B+N,A+N);
        }
        const auto End=Start+Segments*N;
        for (unsigned I=1;I<N-1;++I)
        {
            Triangle(Start,Start+I+1,Start+I);
            Triangle(End,End+I,End+I+1);
        }
    }

    void Seal(double X0,double T0,double X1,double T1,double Width=1.12)
    {
        const bool Frame=Model==1 && (T0>.9 || T1>.9 || (T0<.03 && T1<.03));
        const double Depth=Frame ? 1.53 : .70;
        Strip(X0,T0,X1,T1,Width,Depth,Depth-.19,4);
        if (Model==1) Strip(X0,T0,X1,T1,.64,.32,Depth*2.-.16,192,true);
    }

    void FrontDoor()
    {
        Seal(P.B+.7,.018,P.B+1.6,.957,1.55);
        Seal(P.A,.012,P.Header,.96);
        Seal(P.B+.95,.955,P.Header+1.,.955,1.28);
        Seal(P.B+.7,.018,P.A,.018);
        if (Model==1)
        {
            // Треугольная поворотная форточка и ось её защёлки.
            Seal(53,.02,51,.525,1.22);
            Strip(51,.206,48.5,.206,.88,.64,.77,143,true);
        }
    }

    void RearDoor()
    {
        const double L=P.C+(Model ? 4. : -2.);
        const double U=P.C+(Model ? 10. : 5.);
        Seal(P.B-1.9,.016,P.B-.8,.955,1.6);
        Seal(L,.016,U,.96,1.47);
        Seal(L,.016,P.B-1.9,.016);
        Seal(U,.955,P.B-.8,.955,1.28);
        if (Model==0) Seal(-63,.017,-61,.955,.9);
    }

    void Quarter()
    {
        const double End=P.Foot+P.Lower+1.,Top=P.Rear+P.Upper+.5;
        const double L=P.C+(Model ? 4. : -2.);
        const double U=P.C+(Model ? 10. : 5.);
        Seal(End,.018,L,.018);
        Seal(End,.018,Top,.955,1.5);
        if (Top<U) Seal(Top,.955,U,.955,1.28);
        if (Model==1 || Model==2 || Model==3)
        {
            // На «шестёрке» короткая вытяжка в основании стойки, на
            // хетчбэках длинная наклонная решётка за боковым стеклом.
            const bool Sedan=Model==1;
            const int Count=Sedan ? 6 : 10;
            const double Low=Sedan ? .111 : .135,High=Sedan ? .323 : .695;
            const double Width=Sedan ? 5.15 : 3.85;
            const auto Axis=[&](double T){ return std::lerp(End,Top,T)-(Sedan ? 15. : 8.); };
            Strip(Axis(Low-.018),Low-.018,Axis(High+.018),High+.018,Width,1.11,1.70,3);
            for (int I=0;I<Count;++I)
            {
                const double T=std::lerp(Low,High,double(I)/(Count-1));
                Strip(Axis(T)-Width*.89,T,Axis(T)+Width*.89,T,.32,.48,2.67,7);
            }
        }
    }
};

// На 2106 старые четыре прорези заменяет решётка с общей подложкой.
// У 2190 в базовом исполнении боковина отлита без накладного молдинга.
inline void BodyTrim(int Model,FRefinedSection& Mesh)
{
    if (Model==1 || Model==5)
    {
        const auto Replace=[&](const FVertex& V)
        {
            const auto [X,Y,Z]=V.Position;
            if (V.UV[1]!=-12.f) return false;
            if (Model==1) return X<-114 && X>-125 && std::abs(Y)>66 && Z>102 && Z<113 &&
                V.Color[0]==2 && std::abs(V.UV[0]+12.36f)<.001f;
            return std::abs(X)<95 && std::abs(Y)>84 && Z>47 && Z<53 &&
                V.Color[0]==4 && std::abs(V.UV[0]+12.5f)<.001f;
        };
        auto& Indices=Mesh.Indices;
        std::size_t Write=0;
        for (std::size_t K=0;K<Indices.size();K+=3)
        {
            if (Replace(Mesh.Vertices[Indices[K]]) && Replace(Mesh.Vertices[Indices[K+1]]) &&
                Replace(Mesh.Vertices[Indices[K+2]])) continue;
            for (unsigned I=0;I<3;++I) Indices[Write++]=Indices[K+I];
        }
        Indices.resize(Write);
    }
    if (Model!=1 && Model!=3) return;
    for (auto& V:Mesh.Vertices)
    {
        auto& P=V.Position;
        if (std::abs(P[0])>95 || std::abs(P[1])<81 || P[2]<47.8 || P[2]>52.2 ||
            V.Color[0]!=4 || std::abs(V.UV[0]+12.5f)>.001f || V.UV[1]!=-12.f) continue;
        if (Model==3)
        {
            // Широкая защитная планка Samara-2 повторяет рельеф дверей.
            P[2]=47.f+(P[2]-50.f)*1.78f;
            V.Normal[2]/=1.78f;
            const auto L=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
            if (L>0) for (float& A:V.Normal) A/=L;
            continue;
        }
        // У «шестёрки» сужаем накладку в светлый кант у порога.
        P[1]=std::copysign(78.35f+(std::abs(P[1])-82.6f)*.76f,P[1]);
        P[2]=23.8f+(P[2]-50.f)*.38f;
        V.Normal[1]/=.76f;
        V.Normal[2]/=.38f;
        const auto L=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
        if (L>0) for (float& A:V.Normal) A/=L;
        V.Color[0]=V.Color[1]=V.Color[2]=159;
        V.UV[0]=-12.22f;
        V.UV[1]=-12.92f;
    }
}

inline bool Fit(int Model,std::string_view Id,const std::vector<FSection>& Parts,
                std::vector<FRefinedSection>& Storage)
{
    if (Model<0 || Model>=int(std::size(Profiles)) || Parts.size()!=Storage.size()) return false;
    if (Id.starts_with("mod_")) return true;
    const bool Whole=Id.find('_')==Id.npos || Id=="saray_tuned";
    const bool Shell=Whole || Id.ends_with("_0") || Id=="saray_base";
    const bool LF=Id.ends_with("_10") || Id.ends_with("_doorFL");
    const bool RF=Id.ends_with("_11") || Id.ends_with("_doorFR");
    const bool LR=Id.ends_with("_12") || Id.ends_with("_doorRL");
    const bool RR=Id.ends_with("_13") || Id.ends_with("_doorRR");
    if (!Shell && !LF && !RF && !LR && !RR) return true;
    std::size_t K=0;
    while (K<Parts.size() && Parts[K].Material!=1) ++K;
    if (K==Parts.size()) return false;
    auto& Mesh=Storage[K];
    BodyTrim(Model,Mesh);
    for (int Side:{-1,1})
    {
        Sweep Trim{Model,Side,Profiles[Model],Mesh};
        if (Whole || (Side<0 ? LF : RF)) Trim.FrontDoor();
        if (Whole || (Side<0 ? LR : RR)) Trim.RearDoor();
        if (Shell) Trim.Quarter();
    }
    return true;
}
}
