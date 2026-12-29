// Южная горловина Харовской. Профиль над ручьём восстанавливается по
// уклонам соседних звеньев игры. Сантиметры в координатах плитки 40.
#pragma once
#include "P35KharovskStation.h"
#include "P35SleeperEnds.h"
#include "P35StreetNormals.h"
#include "SouthWalls.h"

namespace PosadkaBake::SouthTrack
{
using StreetNormals::Read;
using StreetNormals::Vec;
struct Storage
{
    std::vector<FVertex> Rail,Bed;
    std::vector<uint32_t> Faces;
    SleeperEnds::Storage Ties;
};
inline constexpr unsigned SectionsAt[]={0,44,88,129,170,211};
inline constexpr unsigned TiesAt[]={0,351,702,1035,1369,1704};

inline std::string_view Partner(std::string_view Name)
{
    if(Name=="city_40") return "detail_40";
    if(Name=="detail_40") return "city_40";
    return {};
}

struct Grade
{
    Vec A,Axis;
    double H[11];

    // Sample the original centre between both 70 mm heads. Keep the original
    // two boundary nodes, their exterior slopes, and all XY coordinates.
    Grade(const FSection& Rail,unsigned Track)
    {
        const auto Center=[&](unsigned J)
        {
            const unsigned First=24*(SectionsAt[Track]+J);
            Vec P{};
            for(unsigned K:{0u,1u,12u,13u}) P=P+Read(Rail.Vertex(First+K).Position);
            return P*.25;
        };
        A=Center(0);
        Axis=Center(10)-A;
        Axis.Z=0.;
        Axis=Axis.Unit();
        for(unsigned J=0;J<=10;++J) H[J]=Center(J).Z;
        const double In=(H[2]-H[1])*8.,Out=(Center(11).Z-H[10])*8.;
        for(unsigned J=3;J<10;++J)
        {
            const double T=(J-2)/8.,U=1.-T;
            H[J]=H[2]+(H[10]-H[2])*T*T*(3.-2.*T)+T*U*(In*U-Out*T);
        }
    }

    double Distance(Vec P) const { return (P-A).Dot(Axis); }
    double Top(Vec P) const
    {
        // Interpolate the actual six-metre chords, not a second smooth curve.
        const auto T=std::clamp(Distance(P)/600.,0.,10.);
        const unsigned J=std::min(9u,unsigned(T));
        return H[J]+(H[J+1]-H[J])*(T-J);
    }
};

inline void Normal(FVertex& V,Vec N)
{
    V.Normal[0]=float(N.X);
    V.Normal[1]=float(N.Y);
    V.Normal[2]=float(N.Z);
}

inline void Heads(Storage& Work,unsigned Track,const Grade& Line)
{
    for(unsigned J=2;J<10;++J)
        for(unsigned Side:{0u,12u})
        {
            auto* V=Work.Rail.data()+24*(SectionsAt[Track]+J)+Side;
            for(unsigned K=0;K<12;++K)
            {
                const bool Far=K==2 || K==3 || K==5 || K==6 || K==8 || K==11;
                const bool Foot=K==4 || K==5 || K==8 || K==9;
                const unsigned Node=J+unsigned(Far);
                if(Node!=2 && Node!=10)
                    V[K].Position[2]=float(Line.H[Node]-(Foot ? 20. : 0.));
            }
            const Vec A=Read(V[0].Position);
            const auto N=(Read(V[2].Position)-A).Cross(Read(V[1].Position)-A).Unit();
            for(unsigned K=0;K<4;++K) Normal(V[K],N);
        }
}

inline void Shoulders(Storage& Work)
{
    // Close only edges with measured daylight to MI78. A single triangle
    // meets the unsplit upper edge. The lower fan follows the bank profile.
    for(const auto& W:Walls)
    {
        auto& V=Work.Bed;
        const auto Base=uint32_t(V.size());
        const FVertex A=V[W.A],B=V[W.B];
        const Vec P=Read(A.Position),D=Read(B.Position)-P,Down{0,0,-1};
        const bool Reverse=W.A%10==8;
        const Vec N=Down.Cross(D).Unit()*(Reverse ? -1. : 1.);
        // Unfold along the bank edge. One metre spans .31 UV units,
        // including on the newly closed vertical faces.
        const double DU=B.UV[0]-A.UV[0],DV=B.UV[1]-A.UV[1];
        const double Step=(Reverse ? -.0031 : .0031)/std::hypot(DU,DV);
        const auto Put=[&](double T,double Drop)
        {
            FVertex R=A;
            const auto Point=P+D*T+Down*Drop;
            R.Position[0]=float(Point.X); R.Position[1]=float(Point.Y); R.Position[2]=float(Point.Z);
            Normal(R,N);
            R.UV[0]=float(A.UV[0]+DU*T-DV*Step*Drop);
            R.UV[1]=float(A.UV[1]+DV*T+DU*Step*Drop);
            for(unsigned K=0;K<3;++K)
                R.Color[K]=uint8_t(std::round((A.Color[K]+(B.Color[K]-A.Color[K])*T)*(Drop ? .78 : 1.)));
            V.push_back(R);
        };
        Put(0,0);Put(1,0);Put(1,1);Put(W.T,W.Peak);Put(0,1);
        constexpr uint32_t Faces[3][3]={{0,1,3},{1,2,3},{3,4,0}};
        for(const auto& F:Faces)
            Work.Faces.insert(Work.Faces.end(),{Base+F[0],Base+F[1+Reverse],Base+F[1+!Reverse]});
    }
}

inline void Ballast(Storage& Work,const Grade (&Lines)[3])
{
    // The second strip spans the three southern tracks. Bank edges are
    // immutable. Keep both ends of the strip and the original planar mapping.
    auto& V=Work.Bed;
    for(unsigned J=0;J<8;++J)
    {
        const unsigned Start=330+J*10;
        for(unsigned K:{1u,3u,4u,5u,6u,7u})
        {
            const unsigned Row=J+unsigned(K==3 || K==5 || K==7);
            if(Row<2 || Row>7) continue;
            auto& P=V[Start+K];
            const auto& G=Lines[K<4 ? 2 : (K<6 ? 1 : 0)];
            P.Position[2]=float(G.Top(Read(P.Position))-23.);
            // On the deep bank 21 ends overhang the old shoulder by up to
            // 52.47 mm in Z. Widen just the upper bench to 1.4 m from
            // the track centre, leaving the outside edge at the water fixed.
            if(K<4 && Row>=3 && Row<=5)
            {
                const auto& Edge=V[Start+K-1];
                for(unsigned Axis=0;Axis<2;++Axis)
                {
                    const float Delta=float((Edge.Position[Axis]-P.Position[Axis])*(40./300.));
                    P.Position[Axis]+=Delta;
                    P.UV[1-Axis]-=Delta*.0031f;
                }
            }
        }
    }
    // Recompute the normal from neighbouring cross-sections. Equal normals
    // at coincident rows keep the strip smooth across the eight-metre joins.
    constexpr unsigned StartId[]={0,1,4,6,8},EndId[]={2,3,5,7,9};
    const auto Position=[&](unsigned J,unsigned K)
    {
        return Read(V[330+(J ? (J-1)*10+EndId[K] : StartId[K])].Position);
    };
    for(unsigned J=1;J<=8;++J)
        for(unsigned K=0;K<5;++K)
        {
            const Vec Along=Position(J+1,K)-Position(J-1,K);
            const Vec P=Position(J,K);
            const Vec Left=(P-Position(J,K ? K-1 : 0)).Unit();
            const Vec Right=(Position(J,std::min(4u,K+1))-P).Unit();
            const Vec N=Along.Cross(Left+Right).Unit();
            Normal(V[330+J*10+StartId[K]],N);
            Normal(V[330+(J-1)*10+EndId[K]],N);
        }
    Shoulders(Work);
}

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Main,
                    std::span<const uint8_t> Other,std::vector<FSection>& Sections,Storage& Out)
{
    if(Partner(Name).empty() || Sections.size()!=8) return false;
    const bool City=Name=="city_40";
    const auto Solid=City ? Main : Other,Detail=City ? Other : Main;
    if(KharovskStation::Hash(Solid)!=0x1b05a89325ffe2bdULL ||
       KharovskStation::Hash(Detail)!=0xc779653919f5dccfULL) return false;
    std::vector<FSection> Source,Props;
    if(Parse(Solid,Source) || Parse(Detail,Props)) return false;
    const auto& Raw=City ? Source : Props;
    for(unsigned J=0;J<8;++J)
    {
        const auto& A=Sections[J]; const auto& B=Raw[J];
        if(A.Vertices!=B.Vertices || A.Indices!=B.Indices || A.NumVertices!=B.NumVertices ||
           A.NumIndices!=B.NumIndices || A.Material!=B.Material) return false;
    }
    const auto& Rail=Source[6];
    const auto& Bed=Source[5];
    const auto& Timber=Props[1];
    const Grade Lines[]={{Rail,2},{Rail,3},{Rail,4}};
    Storage Work;
    if(City)
    {
        Work.Rail.reserve(Rail.NumVertices);
        Work.Bed.reserve(Bed.NumVertices+5*std::size(Walls));
        Work.Faces.reserve(Bed.NumIndices+9*std::size(Walls));
        for(unsigned K=0;K<Rail.NumVertices;++K) Work.Rail.push_back(Rail.Vertex(K));
        for(unsigned K=0;K<Bed.NumVertices;++K) Work.Bed.push_back(Bed.Vertex(K));
        for(unsigned K=0;K<Bed.NumIndices;++K) Work.Faces.push_back(Bed.IndexAt(K));
        for(unsigned T=2;T<5;++T) Heads(Work,T,Lines[T-2]);
        Ballast(Work,Lines);
    }
    else
    {
        auto& Ties=Work.Ties;
        Ties.Vertices.reserve(Timber.NumVertices+1704*20);
        Ties.Indices.reserve(Timber.NumIndices+1704*36);
        for(unsigned K=0;K<Timber.NumVertices;++K) Ties.Vertices.push_back(Timber.Vertex(K));
        for(unsigned K=0;K<Timber.NumIndices;++K) Ties.Indices.push_back(Timber.IndexAt(K));
        for(unsigned T=2;T<5;++T)
            for(unsigned Id=TiesAt[T];Id<TiesAt[T+1];++Id)
            {
                auto* V=Ties.Vertices.data()+Id*12;
                const Vec C=(Read(V[8].Position)+Read(V[10].Position))*.5;
                const auto& G=Lines[T-2];
                if(G.Distance(C)<1199.9 || G.Distance(C)>6000.1) continue;
                const float Z=float(G.Top(C)-14.);
                for(unsigned K=0;K<12;++K) V[K].Position[2]=Z;
            }
        for(unsigned Id=0;Id<1704;++Id) SleeperEnds::Finish(Ties,Id,0);
        // The 2.6 m side is stored as two world-space floats. Normalise
        // the end cuts after subtracting them, especially at the tile edges.
        for(size_t K=Timber.NumVertices;K<Ties.Vertices.size();++K)
            Normal(Ties.Vertices[K],Read(Ties.Vertices[K].Normal).Unit());
    }
    Out=std::move(Work);
    if(City)
    {
        Sections[6].Vertices=reinterpret_cast<const uint8_t*>(Out.Rail.data());
        Sections[5]={75,uint32_t(Out.Bed.size()),uint32_t(Out.Faces.size()),
            reinterpret_cast<const uint8_t*>(Out.Bed.data()),reinterpret_cast<const uint8_t*>(Out.Faces.data())};
    }
    else
        Sections[1]={76,uint32_t(Out.Ties.Vertices.size()),uint32_t(Out.Ties.Indices.size()),
            reinterpret_cast<const uint8_t*>(Out.Ties.Vertices.data()),reinterpret_cast<const uint8_t*>(Out.Ties.Indices.data())};
    return true;
}
}
