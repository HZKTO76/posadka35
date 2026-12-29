// Подвеска у пассажирской платформы Харовской. Сантиметры плитки detail_39.
// Проверенные точки на рамах и проектные размеры см. Docs/Handoff/Catenary.md.
#pragma once
#include "P35KharovskStation.h"
#include "P35StreetNormals.h"

namespace PosadkaBake::Catenary
{
using StreetNormals::Vec;
struct Storage
{
    std::vector<FVertex> V;
    std::vector<uint32_t> I;
};
inline constexpr Vec Up{0.,0.,1.};
struct Tint { uint8_t R,G,B; };
inline constexpr Tint Steel{70,76,78},Copper{83,66,53},Porcelain{54,94,85};
using Path=std::array<Vec,49>;

inline Vec Anchor(const FSection& S,unsigned Portal,unsigned Track)
{
    const unsigned First=832+Portal*72;
    auto Post=[&](unsigned Id)
    {
        Vec Center{};
        for(unsigned J=0;J<24;++J)
            Center=Center+StreetNormals::Read(S.Vertex(First+24*Id+J).Position);
        return Vec{Center.X/24.,Center.Y/24.,0.};
    };
    auto Base=Post(0);
    const auto Across=(Post(1)-Base).Unit();
    double Soffit=1.e8;
    for(unsigned J=48;J<72;++J)
        Soffit=std::min(Soffit,double(S.Vertex(First+J).Position[2]));
    return Base+Across*(Track==0 ? 800. : 320.)+Up*Soffit;
}

// The carrier sags between adjacent portal attachments, the contact wire
// stays nearly straight. Each dropper meets an actual subdivision of both.
inline Path Line(const FSection& S,unsigned Track,bool Carrier)
{
    Path P{};
    Vec A=Anchor(S,0,Track);
    for(unsigned Span=0;Span<4;++Span)
    {
        const Vec B=Anchor(S,Span+1,Track);
        for(unsigned J=0;J<=12;++J)
        {
            const double T=J/12.;
            const double H=(Carrier ? 17. : 59.)+(Carrier ? 25. : 1.)*4.*T*(1.-T);
            P[12*Span+J]=A+(B-A)*T-Up*H;
        }
        A=B;
    }
    return P;
}

struct Builder
{
    Storage& Out;
    void Add(Vec P,Vec N,double U,double V,Tint Color) const
    {
        Out.V.push_back({{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
            {float(U),float(V)},{Color.R,Color.G,Color.B,255}});
    }
    // UE front faces use (C-A) cross (B-A). Each pair of rings is closed
    // across the UV discontinuity. MI71 reads colour directly from vertices.
    void Join(uint32_t A,unsigned Count) const
    {
        for(unsigned K=0;K<Count;++K)
        {
            const uint32_t B=A+K,C=A+(K+1)%Count;
            Out.I.insert(Out.I.end(),{B,B+Count,C+Count,B,C+Count,C});
        }
    }
    void Cable(const Path& P,bool Carrier) const
    {
        constexpr unsigned N=10;
        const double Radius=Carrier ? .75 : .6;
        double Length=0.;
        for(unsigned J=0;J<P.size();++J)
        {
            const Vec T=(P[std::min(J+1,48u)]-P[J ? J-1 : 0]).Unit();
            const Vec X=T.Cross(Up).Unit(),Y=T.Cross(X);
            if(J) Length+=(P[J]-P[J-1]).Length();
            const auto Start=uint32_t(Out.V.size());
            for(unsigned I=0;I<N;++I)
            {
                const double Angle=6.283185307179586*I/N;
                const Vec Normal=X*std::cos(Angle)+Y*std::sin(Angle);
                Add(P[J]+Normal*Radius,Normal,Length*.01,double(I)/N,Carrier ? Steel : Copper);
            }
            if(J) Join(Start-N,N);
        }
    }
    // A turned part between two horizontal circles. Split normals at
    // the shoulders. The fixing ends lie inside the two mating parts.
    void Collar(Vec A,Vec B,double R,double Top,Tint Color,unsigned N=16) const
    {
        const auto Start=uint32_t(Out.V.size());
        for(unsigned J=0;J<2;++J)
            for(unsigned I=0;I<N;++I)
            {
                const double Angle=6.283185307179586*I/N;
                const Vec D{std::cos(Angle),std::sin(Angle),0.};
                const auto Normal=(D*(B.Z-A.Z)+Up*(R-Top)).Unit();
                Add((J ? B : A)+D*(J ? Top : R),Normal,double(I)/N,J,Color);
            }
        Join(Start,N);
    }
    void Disk(Vec Center,double Radius,bool Top,unsigned N) const
    {
        const auto Start=uint32_t(Out.V.size());
        const Vec Normal=Top ? Up : Up*(-1.);
        Add(Center,Normal,.5,.5,Steel);
        for(unsigned I=0;I<N;++I)
        {
            const double Angle=6.283185307179586*I/N;
            const Vec D{std::cos(Angle),std::sin(Angle),0.};
            Add(Center+D*Radius,Normal,.5+.5*D.X,.5+.5*D.Y,Steel);
            const uint32_t A=Start+1+I,B=Start+1+(I+1)%N;
            Out.I.insert(Out.I.end(),{Start,Top ? B : A,Top ? A : B});
        }
    }
    void Hanger(Vec A,Vec B,bool AtPortal) const
    {
        const double R=AtPortal ? 1.55 : .92;
        const unsigned N=AtPortal ? 16 : 10;
        // Recess wire ends in the terminal clips, with a narrow central strand.
        const auto Foot=A-Up*.93,Neck=A+Up*1.45,Shoulder=B-Up*1.4;
        Disk(Foot,R,false,N);
        Collar(Foot,Neck,R,R,Steel,N);
        Collar(Neck,Neck+Up*.75,R,.4,Steel,N);
        Collar(Neck+Up*.75,Shoulder-Up*.75,.4,.4,Steel,N);
        Collar(Shoulder-Up*.75,Shoulder,.4,R,Steel,N);
        const auto Crown=B+Up*(AtPortal ? 2.4 : 1.05);
        Collar(Shoulder,Crown,R,R,Steel,N);
        if(!AtPortal) { Disk(Crown,R,true,N); return; }
        // Three weather sheds and the collar bolted into the crossbeam.
        for(unsigned J=0;J<3;++J)
        {
            const Vec P=Crown+Up*(3.6*J);
            Collar(P,P+Up*.42,R,5.1,Porcelain);
            Collar(P+Up*.42,P+Up*.98,5.1,5.1,Porcelain);
            Collar(P+Up*.98,P+Up*2.52,5.1,R,Porcelain);
            Collar(P+Up*2.52,P+Up*3.6,R,R,Porcelain);
        }
        const Vec Stem=Crown+Up*10.8;
        Collar(Stem,Stem+Up*1.7,R,3.25,Steel);
        Collar(Stem+Up*1.7,B+Up*17.2,3.25,3.25,Steel);
    }
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_39" || Sections.size()!=26) return false;
    auto& S=Sections[3];
    if(S.Material!=71 || S.NumVertices!=10872 || S.NumIndices!=19002 || !S.Vertices || !S.Indices) return false;
    // Exclude the lamps from the position fingerprint. KharovskStation has
    // already adjusted their feet to the platform profile on this pass.
    if(KharovskStation::Hash({S.Vertices+832*sizeof(FVertex),360*sizeof(FVertex)})!=0xd6c48e886d8a774dULL ||
       KharovskStation::Hash({S.Indices,S.NumIndices*sizeof(uint32_t)})!=0x331485cfabc4e2dcULL) return false;
    Storage Work;
    Work.V.reserve(S.NumVertices+14000);
    Work.I.reserve(S.NumIndices+45000);
    for(uint32_t I=0;I<S.NumVertices;++I) Work.V.push_back(S.Vertex(I));
    for(uint32_t I=0;I<S.NumIndices;++I) Work.I.push_back(S.IndexAt(I));
    Builder Build{Work};
    const Path Lines[]={Line(S,0,false),Line(S,0,true),Line(S,1,false),Line(S,1,true)};
    for(unsigned J=0;J<4;++J) Build.Cable(Lines[J],J%2!=0);
    for(unsigned T:{0u,2u})
        for(unsigned J=0;J<49;J+=2)
            Build.Hanger(Lines[T][J],Lines[T+1][J],J%12==0);
    Out=std::move(Work);
    S={71,uint32_t(Out.V.size()),uint32_t(Out.I.size()),
       reinterpret_cast<const uint8_t*>(Out.V.data()),reinterpret_cast<const uint8_t*>(Out.I.data())};
    return true;
}
}
