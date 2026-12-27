// Секции задней оптики после сгущения сетки и до общей формовки кузова.
// Сантиметры в системе P35M, u от номера к крылу, v снизу вверх.
#pragma once
#include "P35Refine.h"
#include <array>

namespace PosadkaBake::Tail
{
namespace Optics
{
struct Aperture
{
    double Half,Width,Inner,Outer,Low,High;
};
// Размеры вырезов в заднем листе. Снимаем изгиб с той же параболы,
// что у кузова: фонарь опирается по контуру на металл с обеих сторон.
constexpr Aperture Openings[]={
    {208,83,54,71.5,56.5,87.5},{206,81,45,69,66,80},
    {200,82.5,35.5,63.5,69,83},{207,83,36,64,69,83},
    {216,84,34,65,71,84.5},{212,85,49,69,64,95},{216,85,35,66,71,84.5}
};
struct Pigment
{
    int R,G,B;
    float Rough,Metal;
};
constexpr Pigment Rubber{3,3,4,.59f,.04f}, Nickel{144,153,160,.23f,.83f},
    Stop{172,3,4,.17f,0}, TailLight{112,2,3,.19f,0}, Reflex{95,1,2,.27f,.22f},
    Amber{233,51,2,.21f,.23f}, Clear{157,163,167,.23f,.44f}, Smoke{83,78,76,.2f,.34f};

struct Unit
{
    int Model,Side;
    FRefinedSection& Trim;
    FRefinedSection& Red;
    FRefinedSection& Cover;
    Aperture A;
    FVertex At(double U,double V,double Depth,Pigment Tone,double Bright=1.) const
    {
        const double Q=A.Inner+(A.Outer-A.Inner)*U,Z=A.Low+(A.High-A.Low)*V;
        const double X=-A.Half+.06*(Z-50.)+(Model==1 ? 2.8 : 8.5)*Q*Q/(A.Width*A.Width)-Depth;
        const auto Byte=[&](double C){ return std::uint8_t(std::clamp(C*Bright+.5,0.,255.)); };
        return {{float(X),float(Q*Side*(Model==1 ? .975 : .945)),float(Z)},
            {-1.f,0.f,0.f},{-12.f-Tone.Rough,-12.f-Tone.Metal},
            {Byte(Tone.R),Byte(Tone.G),Byte(Tone.B),255}};
    }

    // Сетка по реальной кривизне рассеивателя. Нормали у двух сторон
    // рельефа разные, вершины вдоль каждого шва совпадают по позиции.
    template<class Sample>
    void Grid(FRefinedSection& G,int W,int H,Sample Vertex) const
    {
        auto& B=G.Vertices;
        const auto First=std::uint32_t(B.size());
        for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
            B.push_back(Vertex(double(I)/W,double(J)/H,I,J));
        for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
        {
            const auto L=First+std::uint32_t(J*(W+1)+I),R=L+1,T=L+W+1;
            const auto* A0=B[L-(I>0)].Position;
            const auto* A1=B[L+(I<W)].Position;
            const auto* B0=B[L-(J>0 ? W+1 : 0)].Position;
            const auto* B1=B[L+(J<H ? W+1 : 0)].Position;
            auto& N=B[L].Normal;
            for (int K=0;K<3;++K)
            {
                const int M=(K+1)%3,P=(K+2)%3;
                N[K]=float(Side)*((A1[P]-A0[P])*(B1[M]-B0[M])-(A1[M]-A0[M])*(B1[P]-B0[P]));
            }
            const auto Length=std::hypot(N[0],N[1],N[2]);
            for (float& C:N) C/=Length;
            if (I==W || J==H) continue;
            if (Side==1) G.Indices.insert(G.Indices.end(),{L,R,T,T,R,T+1});
            else G.Indices.insert(G.Indices.end(),{L,T,R,T,T+1,R});
        }
    }

    // Подложка и ступенчатый цоколь. Внешний скат чёрный, у «Классика»
    // между уплотнителем и стеклом находится тонкий полированный пояс.
    void Bezel() const
    {
        Grid(Trim,10,8,[&](double U,double V,int,int){return At(U,V,.37,Rubber);});
        const auto Edge=[&](int K,double T,double Inset,double Depth,Pigment C)
        {
            const double U=Inset/(A.Outer-A.Inner),V=Inset/(A.High-A.Low);
            const double X=U+(1.-2.*U)*T,Z=V+(1.-2.*V)*T;
            switch (K)
            {
            case 0: return At(X,V,Depth,C);
            case 1: return At(1.-U,Z,Depth,C);
            case 2: return At(1.-X,1.-V,Depth,C);
            default:return At(U,1.-Z,Depth,C);
            }
        };
        constexpr double Width[]={-.41,-.24,.03,.48,.69};
        constexpr double Rise[]={-.19,1.07,1.39,1.43,.37};
        for (int K=0;K<4;++K) for (int Row=0;Row<4;++Row)
        {
            const auto C=Model==1 && (Row==1 || Row==2) ? Nickel : Rubber;
            // Совпадение с сеткой линзы на всём контуре обязательно и
            // после нелинейного загиба крыла, и после удара в багажник.
            Grid(Trim,K%2 ? 16 : 20,1,[&](double U,double,int,int J)
            {
                return Edge(K,U,Width[Row+J],Rise[Row+J],C);
            });
        }
        // Рассеиватель — самостоятельный материал MI_5, как и штатные
        // стёкла. Край совпадает с верхней ступенью окантовки.
        Grid(Cover,20,16,[&](double U,double V,int,int)
        {
            const double L=.48/(A.Outer-A.Inner),B=.48/(A.High-A.Low);
            const double Dome=16.*U*(1.-U)*V*(1.-V);
            auto Vtx=At(L+U*(1.-2.*L),B+V*(1.-2.*B),1.43+(Model<4 ? .36 : .74)*Dome,
                        {188,202,210,.04f,0});
            Vtx.UV[0]=float(U);
            Vtx.UV[1]=float(1.-V);
            return Vtx;
        });
    }

    // Между секциями оставляем пропускающий тень зазор. Форма отражателя
    // под цветным пластиком видна за счёт чаши и радиального пояса Френеля.
    void Cell(double U0,double U1,double V0,double V1,Pigment C,bool Lit=false) const
    {
        const double W=A.Outer-A.Inner,H=A.High-A.Low;
        const double X0=.7+U0*(W-1.4)+.09, X1=.7+U1*(W-1.4)-.09;
        const double Z0=.7+V0*(H-1.4)+.09, Z1=.7+V1*(H-1.4)-.09;
        const int NX=2*std::max(3,int(std::ceil((X1-X0)*.65)));
        const int NZ=2*std::max(2,int(std::ceil((Z1-Z0)*.54)));
        Grid(Lit ? Red : Trim,NX,NZ,[&](double U,double V,int I,int J)
        {
            const double X=2.*U-1.,Z=2.*V-1.;
            const double D=X*X+Z*Z;
            const double Bright=.60+.32*std::exp(-3.*D)+.28*std::exp(-24.*(D-.58)*(D-.58));
            const double Prism=(I&1 ? .055 : 0.)+(J&1 ? .083 : 0.);
            const double Depth=.53+.42*(1.-X*X)*(1.-Z*Z)+Prism;
            auto P=At((X0+U*(X1-X0))/W,(Z0+V*(Z1-Z0))/H,Depth,C,
                      Bright*(I&1 ? .87 : 1.)*(J&1 ? .89 : 1.07));
            if (Lit)
            {
                P.UV[0]=float(U);
                P.UV[1]=float(1.-V);
            }
            return P;
        });
    }

    void Build() const
    {
        Bezel();
        if (Model==1)
        {
            // ВАЗ-2106: белое окно посередине двух красных полос.
            Cell(0,.25,0,1,Stop,true);
            Cell(.25,.71,0,.34,TailLight,true);
            Cell(.25,.71,.34,.73,Smoke);
            Cell(.25,.71,.73,1,Reflex);
            Cell(.71,1,0,1,Amber);
        }
        else if (Model==2 || Model==3)
        {
            // Семейство 2109/2114: задний ход внизу, полноразмерная
            // янтарная секция на крыле, рядом огни торможения и габарита.
            Cell(0,.18,0,1,TailLight,true);
            Cell(.18,.49,0,.51,Clear);
            Cell(.18,.49,.51,1,Reflex);
            Cell(.49,.71,0,.45,TailLight,true);
            Cell(.49,.71,.45,1,Stop,true);
            Cell(.71,1,0,1,Amber);
        }
        else if (Model==5)
        {
            // 2190: высокий блок с красной верхушкой и светлым поясом.
            Cell(0,1,0,.14,Reflex);
            Cell(0,1,.14,.46,TailLight,true);
            Cell(0,.47,.46,.68,Clear);
            Cell(.47,1,.46,.68,Smoke);
            Cell(0,1,.68,1,Stop,true);
        }
        else
        {
            // Седан 2170 и ДПС: раздельные внутренние секции под
            // общей линзой. На наружном углу габарит завёрнут на крыло.
            Cell(0,.29,0,.34,Reflex);
            Cell(.29,1,0,.34,TailLight,true);
            Cell(0,.47,.34,.62,Clear);
            Cell(.47,1,.34,.62,Smoke);
            Cell(0,.43,.62,1,TailLight,true);
            Cell(.43,1,.62,1,Stop,true);
        }
    }
};

// Из MI_1 удаляем только штатные плоские цветные окна. Короб и монтаж
// остаются на кузове. Из MI_5 удаляем задние линзы, не затрагивая фары.
inline void Remove(FRefinedSection& Section,int Model,bool Plastics)
{
    auto& I=Section.Indices;
    auto& V=Section.Vertices;
    std::vector<std::uint32_t> New(V.size());
    std::size_t N=0;
    for (std::size_t J=0;J<I.size();J+=3)
    {
        const auto& A=V[I[J]];
        const auto* C=A.Color;
        const auto& P=A.Position;
        const bool Window=std::abs(A.UV[0]+12.21f)<.001f && std::abs(A.UV[1]+12.18f)<.001f &&
            ((C[0]==235 && C[1]==54 && C[2]==2) || (C[0]==148 && C[1]==158 && C[2]==161));
        if (P[0]<-Openings[Model].Half+11 && P[2]>=60 && (!Plastics || Window)) continue;
        for (int K=0;K<3;++K)
        {
            I[N++]=I[J+K];
            New[I[J+K]]=1;
        }
    }
    I.resize(N);
    std::uint32_t Next=0;
    for (std::uint32_t K=0;K<V.size();++K) if (New[K])
    {
        New[K]=Next;
        V[Next++]=V[K];
    }
    V.resize(Next);
    for (auto& Id:I) Id=New[Id];
}
}

inline bool Lamps(int Model,const std::vector<FSection>& Source,std::vector<FRefinedSection>& Refined)
{
    if (Source.size()!=Refined.size() || Model<0 || Model>6) return false;
    std::size_t Trim=Source.size(),Red=Trim,Lens=Trim;
    for (std::size_t I=0;I<Source.size();++I)
    {
        switch (Source[I].Material)
        {
        case 1: Trim=I; break;
        case 4: Red=I; break;
        case 5: Lens=I; break;
        }
    }
    if (Red==Source.size()) return true;
    // На 2104 уже стоят сменные вертикальные блоки с рифлением.
    // Сохраняем геометрию и холодное стекло, выравниваем плотность
    // красной секции с остальным парком. В мастерской линза отделена.
    if (!Model)
    {
        for (auto& V:Refined[Red].Vertices)
            if (V.Position[0]<-190 && V.Color[0]==50 && V.Color[1]==1 && V.Color[2]==1)
                V.Color[0]=std::uint8_t(93.+45.*std::abs(V.Normal[0]));
        return true;
    }
    if (Trim==Source.size() || Lens==Source.size()) return false;
    Optics::Remove(Refined[Trim],Model,true);
    Optics::Remove(Refined[Red],Model,false);
    Optics::Remove(Refined[Lens],Model,false);
    for (int Side:{1,-1})
        Optics::Unit{Model,Side,Refined[Trim],Refined[Red],Refined[Lens],Optics::Openings[Model]}.Build();
    return true;
}
}
