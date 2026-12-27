// Наружная арматура боковин. Строится после окончательной формовки крыла
// и дверей. Номера панелей совпадают с узлами отрыва, размеры в см UE.
#pragma once
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaLineup.h"
#include <array>
#include <initializer_list>

namespace PosadkaBake::FactoryDetails
{
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Vintage::Point;

inline constexpr Finish Rubber{0x030304,.68f,.01f},Well{0x070809,.59f,.02f},
    Polymer{0x101315,.35f,.09f},Edge{0x25292b,.31f,.16f},Zinc{0x727a81,.27f,.86f},
    Chrome{0xb3bdc2,.19f,.92f},Dark{0x010101,.85f,0.f},Amber{0xe24703,.20f,.11f},
    Resin{0x872003,.30f,.17f},Bright{0xfc730a,.19f,.12f};

// Распознаём только штатные вставки по палитре, координатам и паре
// шероховатость/металл. Внутренние ручки и захваты защёлок не трогаем.
inline int Fixture(const FVertex& V,bool Estate)
{
    const auto [X,Y,Z]=Point(V);
    const int Right=int(Y>0.);
    const auto R=V.Color[0];
    if (std::abs(Y)<67. || Z<57. || Z>95.) return 0;
    if (X>145. && X<186. && Z<80.)
    {
        if (Estate ? (Match(V,.38,.1) && R==3) || Match(V,.19,.21) || Match(V,.17,.2)
                   : Match(V,.15,0.) && R==217 && V.Color[1]==77) return 8+Right;
    }
    if (X< -82. || X>10. || std::abs(Y)<75. || Z<73.) return 0;
    const bool Plate=Match(V,Estate ? .57 : .60,0.) && R==2;
    const bool Pull=Estate ? Match(V,.27,.28) && R==13 :
        (Match(V,.25,0.) && R==5) || (Match(V,.25,1.) && R==199 && std::abs(Y)>80.);
    const bool Key=Estate && X> -18. && X< -12. && Z<82. && Z>78. &&
        ((Match(V,.23,.8) && R==173) || (Match(V,.5,0.) && R==2));
    return Plate || Pull || Key ? (X< -49. ? 12 : 10)+Right : 0;
}

struct Bounds
{
    double A=1.e4,B=-1.e4,C=1.e4,D=-1.e4;
    void Add(V3 P)
    {
        A=std::min(A,P.X); B=std::max(B,P.X);
        C=std::min(C,P.Z); D=std::max(D,P.Z);
    }
};

// Луч вдоль Y находит внешний лист именно этой двери. Даже у фары на
// закруглённом крыле основание повторяет поверхность по всему периметру.
struct Patch
{
    struct Triangle { V3 A,U,V; double Inv; };
    std::vector<Triangle> Faces;
    Patch(const FRefinedSection& Paint,int Side,double X,double Z)
    {
        const auto& F=Paint.Indices;
        for (std::size_t K=0;K<F.size();K+=3)
        {
            const auto A=Point(Paint.Vertices[F[K]]);
            if (A.Y*Side<52. || std::abs(A.X-X)>25. || std::abs(A.Z-Z)>20.) continue;
            const auto B=Point(Paint.Vertices[F[K+1]]),C=Point(Paint.Vertices[F[K+2]]);
            if (std::min({A.X,B.X,C.X})>X+10. || std::max({A.X,B.X,C.X})<X-10. ||
                std::min({A.Z,B.Z,C.Z})>Z+7. || std::max({A.Z,B.Z,C.Z})<Z-7.) continue;
            const auto U=B-A,V=C-A;
            const double Det=U.X*V.Z-U.Z*V.X;
            if (std::abs(Det)>1.e-8) Faces.push_back({A,U,V,1./Det});
        }
    }

    double Skin(double X,double Z) const
    {
        double Outer=0.;
        for (const auto& P:Faces)
        {
            const double U=X-P.A.X,V=Z-P.A.Z;
            const double A=(U*P.V.Z-V*P.V.X)*P.Inv;
            if (A< -1.e-6 || A>1.000001) continue;
            const double B=(V*P.U.X-U*P.U.Z)*P.Inv;
            if (B< -1.e-6 || A+B>1.000001) continue;
            Outer=std::max(Outer,std::abs(P.A.Y+A*P.U.Y+B*P.V.Y));
        }
        return Outer;
    }
};

struct Detail
{
    FRefinedSection& Mesh;
    const Patch& Skin;
    int Side;
    double X,Z;
    bool Valid=true;

    FVertex Vertex(double U,double V,double Height,Finish F)
    {
        const double Y=Skin.Skin(X+U,Z+V);
        if (Y<63. || Y>95.) Valid=false;
        FVertex P{};
        P.Position[0]=float(X+U);
        P.Position[1]=float(Side*(Y+Height));
        P.Position[2]=float(Z+V);
        Vintage::FinishVertex(P,F);
        return P;
    }

    struct Layer { double Width,Height,Depth; Finish Mat; };

    // Скруглённый прямоугольник, овал или цилиндрический замок.
    // Профиль идёт от уплотнения под краской к наружной стороне.
    void Stamp(double U,double V,double Power,int Slices,std::initializer_list<Layer> Rings)
    {
        const auto At=[&](const Layer& L,double T,Finish F)
        {
            const double A=T*2.*std::numbers::pi,C=std::cos(A),S=std::sin(A);
            const double R=std::pow(std::pow(std::abs(C),Power)+std::pow(std::abs(S),Power),-1./Power);
            return Vertex(U+L.Width*C*R,V+L.Height*S*R,L.Depth,F);
        };
        auto Prev=*Rings.begin();
        for (auto It=Rings.begin()+1;It!=Rings.end();++It)
        {
            Vintage::Grid(Mesh,Slices,1,[&](double T,double H)
            {
                return At(H>0. ? *It : Prev,T,It->Mat);
            },Side>0);
            Prev=*It;
        }
        // Независимые нормали торца, чтобы полированная фаска не перетягивала блик.
        const auto Centre=std::uint32_t(Mesh.Vertices.size());
        auto P=Vertex(U,V,Prev.Depth,Prev.Mat);
        P.Normal[1]=float(Side);
        Mesh.Vertices.push_back(P);
        for (int K=0;K<Slices;++K)
        {
            auto Q=At(Prev,double(K)/Slices,Prev.Mat);
            Q.Normal[1]=float(Side);
            Mesh.Vertices.push_back(Q);
            auto A=Centre+1+K,B=Centre+1+(K+1)%Slices;
            if (Side<0) std::swap(A,B);
            Mesh.Indices.insert(Mesh.Indices.end(),{Centre,A,B});
        }
    }

    void Cylinder(double U,double V,double H)
    {
        Stamp(U,V,2.,24,{{1.22,1.22,H-.19,Rubber},{1.22,1.22,H+.09,Rubber},
            {1.07,1.07,H+.21,Rubber},{.99,.99,H+.32,Zinc},{.91,.91,H+.38,Chrome},
            {.79,.79,H+.37,Chrome},{.75,.75,H+.31,Dark},{.68,.68,H+.365,Zinc}});
        Stamp(U,V,4.,12,{{.128,.53,H+.32,Zinc},{.098,.48,H+.384,Dark}});
    }

    void Door(bool Front,bool Classic,bool Polished,bool Bridge)
    {
        const double W=Classic ? 7.94 : 7.54;
        const double H=Bridge ? 2.67 : Classic ? 2.22 : 1.96;
        Stamp(0.,0.,Bridge ? 2.2 : 5.,36,{{W,H,-.23,Rubber},{W,H,.075,Rubber},
            {W-.19,H-.14,.24,Rubber},{W-.39,H-.25,.32,Polished ? Zinc : Edge},
            {W-.68,H-.45,.26,Polymer},{W-1.1,H-.64,.12,Well}});
        if (Bridge)
        {
            // Дуга опирается на две отдельные пятки, под средней частью есть просвет.
            for (int S:{-1,1})
                Stamp(S*6.05,.06,3.1,20,{{1.67,1.67,-.17,Rubber},{1.60,1.64,.49,Well},
                    {1.52,1.52,1.24,Polymer},{1.34,1.35,1.88,Edge},{1.25,1.24,2.02,Polymer}});
            Vintage::Grid(Mesh,24,14,[&](double T,double A)
            {
                const double B=2.*T-1.,D=1.-B*B,Angle=2.*std::numbers::pi*A;
                return Vertex(5.72*B,.06+.34*D+(1.-.17*D)*std::sin(Angle),
                              1.18+1.86*D+.67*std::cos(Angle),Polymer);
            },Side>0);
            if (Front) Cylinder(-6.05,.06,2.02);
        }
        else
        {
            const auto Face=Polished ? Chrome : Polymer;
            Stamp(0.,.51,5.,32,{{W-.53,1.14,.10,Dark},{W-.55,1.13,.67,Well},
                {W-.63,1.06,1.67,Polished ? Zinc : Polymer},{W-.71,.94,1.93,Polished ? Chrome : Edge},
                {W-.84,.76,2.02,Face}});
            Stamp(0.,-.25,6.,24,{{W-1.12,.10,1.85,Dark},{W-1.21,.074,2.04,Well}});
            if (Front) Cylinder(-4.1,-H-1.54,0.);
        }
    }

    void Repeater(bool Classic)
    {
        // Резиновое основание, ободок, янтарное стекло и вертикальные призмы.
        const double W=Classic ? 4.39 : 4.23,H=Classic ? 1.96 : 1.83;
        Stamp(0.,0.,Classic ? 5.8 : 3.4,32,{{W,H,-.25,Rubber},{W,H,.15,Rubber},
            {W-.15,H-.12,.28,Well},{W-.32,H-.22,.32,Classic ? Zinc : Edge},
            {W-.42,H-.34,.59,Resin},{W-.55,H-.48,.92,Amber}});
        Vintage::Grid(Mesh,56,6,[&](double U,double V)
        {
            const double T=2.*U-1.,A=2.*V-1.,K=std::cos(U*28.*std::numbers::pi);
            const double EdgeFade=std::min(1.,std::min(1.-std::abs(T),1.-std::abs(A))*12.);
            return Vertex((W-.7)*T,(H-.58)*A*std::sqrt(1.-.93*T*T),
                          .89+EdgeFade*(.21-.075*K-.065*A*A),K>.5 ? Resin : K<-.5 ? Bright : Amber);
        },Side>0);
    }
};

inline bool Build(int Version,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Version==20) return true; // У Matiz собственные крепления.
    if (Version<0 || Version>=PosadkaLineup::Count || Panel< -1 || Panel>14 ||
        Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (PosadkaLineup::Offroad(Version) || (Panel>=0 && (Panel<8 || Panel>13))) return true;
    const bool Estate=Version==0;
    const int Source=PosadkaLineup::Cars[Version].Source;
    const unsigned Paint=Source==0 ? 0u : Source==1 ? 17u : 17u+unsigned(Source);
    std::size_t Metal=Parts.size(),Body=Parts.size();
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material==1) Metal=K;
        if (Parts[K].Material==Paint) Body=K;
    }
    if (Body==Parts.size() || Metal==Parts.size()) return true;
    std::array<Bounds,6> Mounts;
    const auto Identify=[&](const FVertex& V)
    {
        const auto Slot=Fixture(V,Estate);
        return (Panel<0 || Slot==Panel) ? Slot : 0;
    };
    auto& Original=Storage[Metal];
    for (const auto& V:Original.Vertices)
    {
        const auto Slot=Identify(V);
        if (Slot && (Slot<=9 || Match(V,Estate ? .57 : .60,0.))) Mounts[Slot-8].Add(Point(V));
    }
    // Собираем отдельно до удаления исходных деталей. Сторонний кузов
    // без узнаваемых точек крепления остаётся без изменений.
    FRefinedSection Insert;
    for (int Slot=8;Slot<=13;++Slot)
    {
        const auto& M=Mounts[Slot-8];
        if (M.A>M.B) continue;
        const bool NearDoor=Version==PosadkaLineup::Torp && Slot<=9;
        const double X=NearDoor ? 103. : .5*(M.A+M.B),Z=NearDoor ? 66. : .5*(M.C+M.D);
        const int Side=Slot%2 ? 1 : -1;
        const Patch Sheet(Storage[Body],Side,X,Z);
        Detail D{Insert,Sheet,Side,X,Z};
        if (Slot<=9) D.Repeater(Source<=1 || NearDoor);
        else D.Door(Slot<=11,Source<=1,Version==1 || Version==11,Version==4 || Version==5);
        if (!D.Valid) return false;
    }
    if (Insert.Indices.empty()) return true;
    if (!Vintage::Remove(Original,[&](const FVertex& V){
        const int Slot=Identify(V);
        return Slot && Mounts[Slot-8].A<=Mounts[Slot-8].B;
    })) return false;
    const auto Base=std::uint32_t(Original.Vertices.size());
    Original.Vertices.insert(Original.Vertices.end(),Insert.Vertices.begin(),Insert.Vertices.end());
    for (auto I:Insert.Indices) Original.Indices.push_back(Base+I);
    Parts[Metal]=Original.View(1);
    return true;
}
}
