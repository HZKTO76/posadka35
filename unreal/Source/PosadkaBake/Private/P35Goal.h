// Рама ворот на двух исходных плитках. Сантиметры UE, Z отсчитываем от
// покрытия поля. MI66 читает шероховатость и долю металла из UV0.
#pragma once
#include "P35StreetNormals.h"
#include "PosadkaPitch.h"
#include <numbers>

namespace PosadkaBake::Goal
{
using StreetNormals::Vec;

struct Position
{
    double X,Y;           // центр ворот относительно центра плитки
    double Dx,Dy;         // продольная ось поля, единичный вектор
    double Z;             // горизонтальный уровень покрытия у ворот
};

struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
    FSection View() const
    {
        return {66,uint32_t(Vertices.size()),uint32_t(Indices.size()),
            reinterpret_cast<const uint8_t*>(Vertices.data()),reinterpret_cast<const uint8_t*>(Indices.data())};
    }
};

inline bool Selected(std::string_view Name)
{
    return Name=="detail_14" || Name=="detail_66";
}

// Чистый проём 732 x 244. Круглая стальная труба Ø100 x 3,5 мм.
// Две половины запилены по плоскости 45°. Траектория шва — эллипс.
constexpr int Sides=64;
constexpr double Radius=5.,Wall=.35,Half=366.+Radius,Height=244.+Radius;
struct Finish
{
    double R,G,B,Rough,Metal;
};

struct Frame
{
    Storage& Out;
    Position P;
    int Previous=-1;

    void Vertex(Vec A,Vec N,Finish F)
    {
        const auto M=[&](Vec V){return Vec{V.X*P.Dx-V.Y*P.Dy,V.X*P.Dy+V.Y*P.Dx,V.Z};};
        const Vec R=M(A)+Vec{P.X,P.Y,0.},D=M(N);
        const auto Byte=[](double X){ return uint8_t(std::clamp(std::round(X),0.,255.)); };
        Out.Vertices.push_back({{float(R.X),float(R.Y),float(R.Z)},
            {float(D.X),float(D.Y),float(D.Z)},
            {float(-12.-F.Rough),float(-12.-F.Metal)},{Byte(F.R),Byte(F.G),Byte(F.B),255}});
    }

    void Join(uint32_t A,uint32_t B,bool Reverse)
    {
        if (Reverse) std::swap(A,B);
        for(uint32_t I=0;I<Sides;++I)
        {
            const uint32_t J=(I+1)%Sides;
            Out.Indices.insert(Out.Indices.end(),{A+I,B+I,B+J,A+I,B+J,A+J});
        }
    }

    template<typename F>
    void Ring(bool Reverse,F Build)
    {
        const uint32_t Start=uint32_t(Out.Vertices.size());
        for(int I=0;I<Sides;++I)
            Build(2.*std::numbers::pi*I/Sides);
        if(Previous>=0) Join(uint32_t(Previous),Start,Reverse);
        Previous=int(Start);
    }

    static Finish Enamel(double A,double H,double Phase,double Seam)
    {
        // Брызги у земли и неравномерное потемнение по кромке сварного шва.
        const double Dirt=std::exp(-std::max(0.,H)/11.);
        const double Grain=std::sin(3.*A+Phase)*std::sin(7.*A-.17*Phase);
        const double Cream=190.+4.*Grain-36.*Seam;
        const double D=Dirt*(74.+26.*Grain);
        return {Cream-D*.89,Cream+1.-D,Cream-1.-D*1.10,.44+.24*Dirt+.12*Seam+.026*Grain,0.};
    }

    void Pipe(bool Inside)
    {
        Previous=-1;
        constexpr Finish Inner{32,31,26,.71,.19};
        const double R=Inside ? Radius-Wall : Radius;
        const auto Post=[&](double Side,double Elevation,double Base)
        {
            Ring(Inside,[&](double A)
            {
                const Vec N{std::cos(A),-Side*std::sin(A),0.};
                const Vec U{0.,Side*Half,Base+Elevation};
                Vertex(U+N*R,Inside ? N*(-1.) : N,Inside ? Inner : Enamel(A,Elevation,Side+.03*Elevation,0.));
            });
        };
        const auto Joint=[&](double Side)
        {
            // Касательные в крайних сечениях совпадают с трубами. Плавный
            // переход через запил и валик, без наложения торцов двух цилиндров.
            const auto Shape=[&](double A,double T)
            {
                const double Wave=std::sin(std::numbers::pi*T);
                const double HeightAdd=Inside ? 0. : Wave*Wave*(.202+.016*std::sin(19.*A+Side));
                const double Q=R+HeightAdd,S=Q*std::sin(A);
                return Vec{Q*std::cos(A),Side*(Half-S-.78*T*T),P.Z+Height-S-.78*(1.-T)*(1.-T)};
            };
            constexpr double E=1.e-5;
            const int Steps=Inside ? 4 : 14;
            for(int I=0;I<=Steps;++I)
            {
                const double T=Side<0. ? double(I)/Steps : 1.-double(I)/Steps;
                Ring(Inside,[&](double A)
                {
                    const Vec U=Shape(A+E,T)-Shape(A-E,T),V=Shape(A,T+E)-Shape(A,T-E);
                    const Vec N=U.Cross(V).Unit()*(Inside ? Side : -Side);
                    const double Bead=std::sin(std::numbers::pi*T);
                    Vertex(Shape(A,T),N,Inside ? Inner : Enamel(A,240.,Side,Bead*Bead));
                });
            }
        };
        Post(-1.,-40.,P.Z);
        if(!Inside)
            for(double H:{.5,3.,9.,19.,43.,110.,190.}) Post(-1.,H,P.Z);
        Joint(-1.);
        if(!Inside)
            for(int I=-3;I<=3;++I)
                Ring(false,[&](double A)
                {
                    const Vec N{std::cos(A),0.,-std::sin(A)};
                    Vertex(Vec{0.,98.*I,P.Z+Height}+N*R,N,Enamel(A,240.,.8*I,0.));
                });
        Joint(1.);
        if(!Inside)
            for(double H:{190.,110.,43.,19.,9.,3.,.5}) Post(1.,H,P.Z);
        Post(1.,-40.,P.Z);
    }

    void Foot(double Side,double Level)
    {
        // Труба входит в стальной стакан на 40 см. Фаски на верхней
        // кромке, сменное уплотнение вокруг стойки, без выступающих болтов.
        Previous=-1;
        for(double Q:{Radius-Wall,Radius})
            Ring(false,[&](double A)
            {
                Vertex({Q*std::cos(A),Side*Half+Q*std::sin(A),Level-40.},
                    {0.,0.,-1.},{41,41,38,.56,.64});
            });
        constexpr Finish Zinc{85,89,87,.46,.72},Seal{10,10,9,.78,0.};
        struct Row {double R,Z,Angle;};
        auto Turn=[&](std::initializer_list<Row> Profile,Finish Surface)
        {
            Previous=-1;
            for(const auto& [R,H,D]:Profile)
                Ring(false,[&](double A)
                {
                    const double Tilt=D*std::numbers::pi/180.,C=std::cos(A),S=std::sin(A);
                    Vertex({R*C,Side*Half+R*S,Level+H},
                        {C*std::cos(Tilt),S*std::cos(Tilt),std::sin(Tilt)},Surface);
                });
            // Плоскость нижнего торца не сглаживаем с цилиндром.
            Previous=-1;
            for(const auto& End:{*(Profile.end()-1),*Profile.begin()})
                Ring(false,[&](double A)
                {
                    Vertex({End.R*std::cos(A),Side*Half+End.R*std::sin(A),Level+End.Z},
                           {0.,0.,-1.},Surface);
                });
        };
        Turn({{6.,-42.,0.},{6.,-1.24,0.},{6.03,-1.16,-32.},{6.13,-1.09,-64.},
              {6.91,-.73,-64.},{7.02,-.63,-34.},{7.06,-.48,0.},{7.06,.06,0.},
              {7.01,.18,34.},{6.91,.25,68.},{6.79,.27,90.},{5.61,.27,90.},
              {5.50,.24,116.},{5.44,.17,150.},{5.43,.05,180.},{5.43,-42.,180.}},Zinc);
        Turn({{5.40,-.6,0.},{5.40,.20,0.},{5.367,.32,30.},{5.288,.425,62.},
              {5.18,.45,90.},{5.10,.432,120.},{5.045,.382,148.},
              {5.03,.30,180.},{5.03,-.6,180.}},Seal);
    }

    void Build()
    {
        Pipe(false);
        Pipe(true);
        Foot(-1.,P.Z);
        Foot(1.,P.Z);
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,
                    std::vector<FSection>& Parts,Storage& Out)
{
    if(!Selected(Name)) return false;
    const bool South=Name=="detail_14";
    using namespace PosadkaPitch;
    const double D=South ? 48. : -48.;
    const Position P{100.*(X0+D*LX+(South ? 390. : 650.)),100.*(Y0+D*LY+130.),
                     LX,LY,100.*(South ? GroundRight : GroundLeft)};
    if(std::abs(LX*LX+LY*LY-1.)>1.e-8 || std::abs(P.X)>13000. || std::abs(P.Y)>13000.) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(const auto B:Bytes) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=(South ? 0xa1044394a327d878ULL : 0x2fe78eb6704d868cULL)) return false;
    std::vector<FSection> Base;
    if(Parse(Bytes,Base) || Base.size()!=Parts.size()) return false;
    size_t Target=Parts.size();
    for(size_t I=0;I<Base.size();++I)
    {
        const auto& A=Base[I];
        const auto& B=Parts[I];
        if(A.Material!=B.Material || A.NumVertices!=B.NumVertices || A.NumIndices!=B.NumIndices ||
           A.Vertices!=B.Vertices || A.Indices!=B.Indices) return false;
        if(A.Material==66)
        {
            if(Target!=Parts.size()) return false;
            Target=I;
        }
    }
    if(Target==Parts.size()) return false;
    auto& Source=Parts[Target];
    const uint32_t Face=South ? 704 : 192;
    const auto Start=2*Face;
    if(Source.NumVertices!=(South ? 22162u : 9306u) || Source.NumIndices!=3*(South ? 14582u : 5670u))
        return false;
    // Для прежних трёх брусьев использовались 18 независимых квадов.
    // Оставляем без сдвига адреса всех остальных вершин и индексов MI66.
    for(uint32_t I=0;I<Source.NumIndices;++I)
    {
        const uint32_t K=Source.IndexAt(I);
        if(I>=3*Face && I<3*Face+108)
        {
            constexpr uint32_t Pattern[]={0,1,2,0,2,3};
            const uint32_t J=I-3*Face;
            if(K!=Start+(J/6)*4+Pattern[J%6]) return false;
        }
        else if(K>=Start && K<Start+72) return false;
    }
    Storage Generated;
    Frame{Generated,P}.Build();
    Storage Result;
    Result.Vertices.resize(Source.NumVertices);
    Result.Indices.resize(Source.NumIndices);
    std::memcpy(Result.Vertices.data(),Source.Vertices,Source.NumVertices*sizeof(FVertex));
    std::memcpy(Result.Indices.data(),Source.Indices,Source.NumIndices*sizeof(uint32_t));
    std::copy_n(Generated.Vertices.begin(),72,Result.Vertices.begin()+Start);
    Result.Vertices.insert(Result.Vertices.end(),Generated.Vertices.begin()+72,Generated.Vertices.end());
    Result.Indices.reserve(Source.NumIndices+Generated.Indices.size()-108);
    for(size_t J=0;J<Generated.Indices.size();++J)
    {
        const auto I=Generated.Indices[J];
        const auto K=I<72 ? Start+I : Source.NumVertices+(I-72);
        if(J<108) Result.Indices[3*Face+J]=K;
        else Result.Indices.push_back(K);
    }
    Out=std::move(Result);
    Source=Out.View();
    return true;
}
}
