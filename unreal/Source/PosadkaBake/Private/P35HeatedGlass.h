// Керамическая кромка, контактные площадки и дорожки подогрева.
// Все накладки следуют фактической поверхности после формовки и остаются
// в той же секции подвижной крышки либо неподвижного каркаса.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::HeatedGlass
{
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
struct Sheet
{
    V3 Nodes[7][11]{};
    using Sampler=V3 (*)(double,double);
    Sampler Surface{};
    bool Read(const FRefinedSection& Window,bool Front=false)
    {
        bool Got[7][11]{};
        for (const auto& V:Window.Vertices)
        {
            if (Front)
            {
                if (V.Position[0]<0.f || V.Normal[0]<.3f || std::abs(V.Normal[1])>.47f) continue;
            }
            else if (V.Position[0]>-68.f || V.Normal[0]>-.3f || std::abs(V.Normal[1])>.34f) continue;
            const double I=(V.UV[0]-2.)*10.,J=V.UV[1]*6.;
            const int X=int(std::round(I)),Y=int(std::round(J));
            if (X<0 || X>10 || Y<0 || Y>6 || std::abs(I-X)+std::abs(J-Y)>.001) continue;
            Nodes[Y][X]=Vintage::Point(V);
            Got[Y][X]=true;
        }
        for (auto& Row:Got) for (bool Present:Row) if (!Present) return false;
        return true;
    }
    V3 Sample(double U,double V) const
    {
        if (Surface) return Surface(U,V);
        const double X=U*10.,Y=V*6.;
        const int I=std::clamp(int(X),0,9),J=std::clamp(int(Y),0,5);
        const auto Mix=[](V3 A,V3 B,double T)
        {
            return V3{std::lerp(A.X,B.X,T),std::lerp(A.Y,B.Y,T),std::lerp(A.Z,B.Z,T)};
        };
        return Mix(Mix(Nodes[J][I],Nodes[J][I+1],X-I),
                   Mix(Nodes[J+1][I],Nodes[J+1][I+1],X-I),Y-J);
    }
    FVertex At(double U,double V,double Depth,Finish Layer) const
    {
        const auto P=Sample(U,V);
        const auto N=(Sample(U,V+.001)-Sample(U,V-.001)).Cross(Sample(U+.001,V)-Sample(U-.001,V));
        const double D=Depth/std::sqrt(N.Dot(N));
        FVertex Out{{float(P.X+N.X*D),float(P.Y+N.Y*D),float(P.Z+N.Z*D)},{},{},{}};
        Vintage::FinishVertex(Out,Layer);
        return Out;
    }
    void Dress(FRefinedSection& M,bool Hatch,int Year)
    {
        constexpr Finish Trace{0x301b10,.43f,.36f},Bus{0x200f09,.41f,.42f},Frit{0x020303,.39f,.01f};
        const auto Band=[&](double U0,double V0,double U1,double V1,double D,Finish F)
        {
            Vintage::Grid(M,U1-U0>.4 ? 40 : 1,V1-V0>.3 ? 18 : 1,[&](double U,double V)
                {return At(std::lerp(U0,U1,U),std::lerp(V0,V1,V),D,F);},true);
        };
        const double Side=Year>=2000 ? .022 : .014;
        for (double X:{0.,1.-Side}) Band(X,0.,X+Side,1.,.085,Frit);
        Band(Side,0.,1.-Side,.043,.09,Frit);
        Band(Side,.954,1.-Side,1.,.09,Frit);
        for (double X:{.038,.962})
        {
            Band(X-.0035,.09,X+.0035,.91,.093,Bus);
            Band(X-.005,.465,X+.005,.535,.116,Trace);
        }
        const int Count=Hatch ? 12 : 10;
        for (int I=0;I<Count;++I)
        {
            const double V=std::lerp(.095,.905,double(I)/(Count-1));
            Band(.038,V-.00096,.962,V+.00096,.099,Trace);
        }
        if (!Hatch) return;
        // Прижимная кромка, перемычки щётки, шарнир и его резиновый чехол.
        constexpr Finish Arm{0x050607,.32f,.24f},Blade{0x010202,.53f,.01f};
        const auto Bar=[&](double U0,double V0,double U1,double V1,double R,double D0,double D1,Finish F)
        {
            const double DX=135.*(U1-U0),DY=56.*(V1-V0),L=std::hypot(DX,DY);
            Vintage::Grid(M,18,10,[&](double T,double A)
            {
                const double Phi=2.*std::numbers::pi*A;
                const double W=R*std::cos(Phi)/L;
                return At(std::lerp(U0,U1,T)-DY*W/135.,std::lerp(V0,V1,T)+DX*W/56.,
                          std::lerp(D0,D1,T)+R*.63*std::sin(Phi),F);
            });
        };
        Bar(.106,.778,.519,.891,.52,.48,.45,Blade);
        Bar(.115,.781,.31,.834,.44,.86,1.75,Arm);
        Bar(.31,.834,.51,.889,.44,1.75,.86,Arm);
        Bar(.31,.834,.535,.945,.67,2.1,2.45,Arm);
        Bar(.445,.903,.535,.945,.99,2.3,2.51,Arm);
        Vintage::Grid(M,20,4,[&](double A,double T)
        {
            const double Phi=2.*std::numbers::pi*A;
            const double R=T>.9 ? .12 : 2.17-.65*T;
            return At(.535+R*std::cos(Phi)/136.,.945+R*std::sin(Phi)/58.,3.42*T,Arm);
        });
    }
};

inline bool Build(int Id,int Panel,int Year,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id==8 || Id==9 || Id==17 || Id==18) return true;
    const bool Hatch=Id==0 || Id==2 || Id==3 || Id==7 || Id==12 || Id==16;
    if (Panel!=-1 && Panel!=(Hatch ? 14 : 0)) return true;
    auto Glass=Parts.size(),Metal=Glass;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material==2) Glass=K;
        if (Parts[K].Material==1) Metal=K;
    }
    Sheet Window;
    if (Glass==Parts.size() || !Window.Read(Storage[Glass])) return false;
    if (Metal==Parts.size()) { Parts.emplace_back(); Storage.emplace_back(); }
    Window.Dress(Storage[Metal],Hatch,Year);
    // Верхняя отбортовка задней двери 2104 скрыта за козырьком.
    if (Id==0) Vintage::Grid(Storage[Metal],60,5,[&](double U,double V)
    {
        return Window.At(U,std::lerp(-.049,.014,V),-1.42+.86*V,{0x070809,.63f,.01f});
    },true);
    // В нижних углах кромка стекла и загнутая кромка крыла расходятся
    // при взгляде вдоль стойки. Внутренняя полка резинового уплотнения
    // уходит под обе поверхности и движется вместе с самой панелью.
    if (Id==1 || Id==3 || Id==4 || Id==6 || Id==10 || Id==11 || Id==15 || Id==19)
    {
        constexpr Finish Gasket{0x060709,.66f,.01f};
        for (int S:{-1,1}) Vintage::Grid(Storage[Metal],6,24,[&](double U,double V)
        {
            const double Width=.012+.009*Coachwork::Step(0.,.22,V);
            const double T=std::lerp(-Width,.009,U);
            return Window.At(S<0 ? T : 1.-T,std::lerp(.55,1.042,V),-.66-1.35*(1.-U),Gasket);
        },S<0);
    }
    Parts[Metal]=Storage[Metal].View(1);
    return true;
}
}
