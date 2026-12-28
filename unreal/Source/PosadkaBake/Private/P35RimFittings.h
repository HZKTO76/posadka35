// Маркировка точек крепления в третьей секции раздельного диска.
// Не меняет исходный P35M или общий MI_1. На нештатном профиле остаётся MI_1.
#pragma once
#include "P35MatizRim.h"
#include <cstring>
#include <array>

namespace PosadkaBake::RimFittings
{
struct Layout
{
    int Side=0;
    unsigned Valve=0;
    double Flange=0.;
    bool Studs=false;
    int Cover=0;
};

inline bool Identify(std::string_view Name,const std::vector<FSection>& Parts,Layout& Spec)
{
    if (Parts.size()!=3 || Parts[2].Material!=1) return false;
    for (const auto& S:Parts)
        if (!S.NumVertices || !S.NumIndices || S.NumIndices%3 || !S.Vertices || !S.Indices) return false;
    Spec.Side=Name.ends_with("_r") ? 1 : Name.ends_with("_l") ? -1 : 0;
    if (!Spec.Side) return false;
    Name.remove_suffix(2);
    int Size=0;
    unsigned Material=14;
    if (Name.starts_with("mod_rims_"))
    {
        Name.remove_prefix(9);
        if (Name.size()>=4 && Name.substr(Name.size()-3,2)=="_s")
        {
            Size=Name.back()-'0';
            if (Size<1 || Size>3) return false;
            Name.remove_suffix(3);
        }
        // У нулевого комплекта вентиль стоит на внутренней тарелке.
        if (Name.empty() || Name.size()>2 || Name.front()=='0') return false;
        int Style=0;
        for (char C:Name)
        {
            if (C<'0' || C>'9') return false;
            Style=Style*10+C-'0';
        }
        if (Style>22) return false;
        Material=Style==1 ? 14 : 45;
        Spec.Valve=2;
        Spec.Studs=Style==5;
    }
    else
    {
        if (!Name.starts_with("stock_") || Name.size()<12 || Name.substr(Name.size()-4,3)!="rim") return false;
        Size=Name.back()-'0';
        if (Size<0 || Size>3) return false;
        Name.remove_suffix(4);
        Name.remove_prefix(6);
        if (Name=="steel_" || Name=="alloy_") Spec.Valve=27;
        else if (Name=="niva_") Spec.Valve=28;
        else if (Name=="m150_" || Name=="samara_" || Name=="tico_" || Name=="lanos_" ||
                 (Name=="vaz2112_" && Size==2)) Spec.Valve=1;
        else return false;
        if (Size==2)
            Spec.Cover=Name=="m150_" ? PosadkaLineup::Matiz : Name=="tico_" ? PosadkaLineup::Tico :
                       Name=="lanos_" ? PosadkaLineup::Lanos : 0;
    }
    if (Parts[0].Material!=Material || Parts[1].Material!=Material+1) return false;
    constexpr double Lip[]={22.1,23.9,19.1,21.5};
    Spec.Flange=Name=="vaz2112_" ? 20.37 : Lip[Size];
    double Radius=0.;
    const auto& Barrel=Parts[1];
    for (unsigned I=0;I<Barrel.NumVertices;++I)
        Radius=std::max(Radius,FactoryRim::Radius(Barrel.Vertex(I)));
    return std::abs(Radius-Spec.Flange)<.001;
}

inline bool Near(double A,double B) { return std::abs(A-B)<.001; }

// У головки одного из винтов и основания вентиля перекрываются проекции.
// Различаем их по высоте и выводим номер винта в реальных осях X,Z.
inline unsigned Catalogue(const FVertex& V,const Layout& Spec)
{
    const auto* P=V.Position;
    const double H=P[1]*Spec.Side;
    if (Spec.Studs && (Near(H,8.3) || Near(H,9.)))
    {
        constexpr double Step=WheelTrim::Builder::Circle/24.;
        const int K=(int(std::lround(std::atan2(P[2],P[0])/Step))+24)%24;
        const double R=Spec.Flange-1.65;
        const double D=std::hypot(P[0]-R*std::cos(K*Step),P[2]-R*std::sin(K*Step));
        if ((Near(D,0.) || Near(D,H<8.5 ? .36 : .30)) && Near(V.UV[0],-12.2) && Near(V.UV[1],-12.95))
            return 3+K;
    }
    const double R=Spec.Flange-1.2;
    const double D=std::hypot(P[0]+Spec.Side*R*std::cos(.52),P[2]+R*std::sin(.52));
    struct Ring { double Height,Radius,Rough,Metal; };
    constexpr Ring Profile[]={{7.8,.56,.56,0.},{9.7,.46,.23,.85},{9.8,.38,.56,0.},
                              {10.4,.46,.26,.79},{10.5,0.,.5,0.}};
    for (auto Row:Profile)
        if (Near(H,Row.Height) && Near(D,Row.Radius) && Near(V.UV[0],-12.-Row.Rough)
            && Near(V.UV[1],-12.-Row.Metal)) return 2;
    return 0;
}

// Alpha 255 оставляем металлу других секций. В этой секции 0 неподвижен,
// коды 1–29 — жёсткие детали, 30 — упругий колпак с пазом под вентиль.
inline bool Mark(std::string_view Name,const std::vector<FSection>& Parts,FRefinedSection& Out)
{
    Layout Spec;
    if (!Identify(Name,Parts,Spec)) return false;
    const auto& S=Parts[2];
    const bool Custom=Spec.Valve==2;
    FRefinedSection Shape,Next;
    if (!Custom) WheelTrim::Builder{Shape,Spec.Side}.Valve(Spec.Flange-1.42);
    const double X=Spec.Side*(Spec.Flange-1.42)*std::cos(2.),Z=(Spec.Flange-1.42)*std::sin(2.);
    // Проверяем хвост отдельно, чтобы не тянуть за колпаком гайки и ступицу.
    FRefinedSection Cover;
    if (Spec.Cover)
    {
        WheelTrim::Builder B{Cover,Spec.Side};
        if (Spec.Cover==PosadkaLineup::Tico) MatizRim::WheelCover<PosadkaLineup::Tico>(B);
        else if (Spec.Cover==PosadkaLineup::Lanos) MatizRim::WheelCover<PosadkaLineup::Lanos>(B);
        else MatizRim::WheelCover<>(B);
        if (Cover.Vertices.size()>S.NumVertices || Cover.Indices.size()>S.NumIndices) return false;
    }
    const unsigned Tail=S.NumVertices-unsigned(Cover.Vertices.size());
    const unsigned Begin=S.NumIndices-unsigned(Cover.Indices.size());
    std::array<unsigned,31> Verts{},Corners{};
    Next.Vertices.reserve(S.NumVertices);
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        auto V=S.Vertex(I);
        if (V.Color[3]!=255) return false;
        const auto* P=V.Position;
        unsigned Code=0;
        if (I>=Tail)
        {
            if (std::memcmp(&V,&Cover.Vertices[I-Tail],sizeof(V))) return false;
            Code=30;
        }
        else if (Custom) Code=Catalogue(V,Spec);
        else if (P[1]*Spec.Side>5.37 && P[1]*Spec.Side<8.51 && std::hypot(P[0]-X,P[2]-Z)<.561)
            Code=Spec.Valve;
        ++Verts[Code];
        V.Color[3]=std::uint8_t(Code);
        Next.Vertices.push_back(V);
    }
    if (Verts[Spec.Valve]!=(Custom ? 120u : Spec.Valve==27 ? 564u : 388u)) return false;
    std::vector<unsigned char> Seen(S.NumVertices);
    Next.Indices.reserve(S.NumIndices);
    for (unsigned I=0;I<S.NumIndices;++I)
    {
        const auto K=S.IndexAt(I);
        if (K>=S.NumVertices || (Custom && Seen[K])) return false;
        if ((K>=Tail)!=(I>=Begin) || (I>=Begin && K-Tail!=Cover.Indices[I-Begin])) return false;
        Seen[K]=1;
        const auto& V=Next.Vertices[K];
        const unsigned Code=V.Color[3];
        if (I%3 && Code!=Next.Vertices[Next.Indices.back()].Color[3]) return false;
        // Сверяем штатный вентиль с генератором по углам треугольников.
        // В FactoryRim индексы развернуты, в остальных моделях общие.
        if (!Custom && Code==Spec.Valve)
        {
            if (Corners[Code]>=Shape.Indices.size()) return false;
            const auto& Check=Shape.Vertices[Shape.Indices[Corners[Code]]];
            for (int J=0;J<3;++J)
                if (!Near(V.Position[J],Check.Position[J]) || !Near(V.Normal[J],Check.Normal[J]) ||
                    V.Color[J]!=Check.Color[J]) return false;
            if (!Near(V.UV[0],Check.UV[0]) || !Near(V.UV[1],Check.UV[1])) return false;
        }
        ++Corners[Code];
        Next.Indices.push_back(K);
    }
    if (std::find(Seen.begin(),Seen.end(),0)!=Seen.end()) return false;
    if (Corners[Spec.Valve]!=(Custom ? 120u : Shape.Indices.size())) return false;
    if (Spec.Studs)
    {
        for (int I=3;I<=26;++I) if (Verts[I]!=72 || Corners[I]!=72) return false;
        // У mod_rims_5 вентиль попадает на головку винта. Вращаем всю
        // деталь в соседний промежуток: -7π/8 справа и -π/8 слева.
        const double Angle=Spec.Side*(WheelTrim::Builder::Circle/16.-.52);
        const double C=std::cos(Angle),B=std::sin(Angle);
        const auto Turn=[&](float* V)
        {
            const double U=V[0],W=V[2];
            V[0]=float(C*U-B*W);
            V[2]=float(B*U+C*W);
        };
        for (auto& V:Next.Vertices)
            if (V.Color[3]==Spec.Valve)
            {
                Turn(V.Position);
                Turn(V.Normal);
                V.Color[3]=29;
            }
    }
    Out=std::move(Next);
    return true;
}
}
