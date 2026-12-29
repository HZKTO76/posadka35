// Станция Харовская. Размеры в см, исходные высоты и колея головок сохранены.
// Приспособленный к перепадам рельефа профиль в зоне 616 прижимных узлов.
// Вызывать на паре после KharovskStation и SleeperEnds, до создания мешей.
#pragma once
#include "P35KharovskStation.h"
#include "P35StreetNormals.h"

namespace PosadkaBake::RailSection
{
using StreetNormals::Vec;
using StreetNormals::Read;
using Storage=KharovskStation::Buffer;
inline constexpr Vec Up{0,0,1};
inline constexpr uint32_t Plate0=1178, Pitch=144;
inline constexpr double Half=7.5, Lip=1.4, Step=8.7;

inline void Place(FVertex& V,Vec A)
{
    V.Position[0]=float(A.X);
    V.Position[1]=float(A.Y);
    V.Position[2]=float(A.Z);
}

struct Writer
{
    Storage& Out;
    Vec Get(uint32_t K) const {return Read(Out.V[K].Position);}

    // Tangent directions are per face. The existing metal materials use vertex tint.
    void Face(Vec A,Vec B,Vec C,Vec D,Vec External,uint8_t Color,bool Tri=false)
    {
        const Vec N=(C-A).Cross(B-A).Unit();
        // The section changes at each splice. A twisted quad needs two
        // independent tangent bases, one per face of the transition.
        if(!Tri && N.Dot((D-A).Cross(C-A).Unit())<.95)
        {
            Face(A,B,C,{},External,Color,true);
            Face(A,C,D,{},External,Color,true);
            return;
        }
        const bool Flip=N.Dot(External)<0.;
        const Vec Axis=Flip ? N*(-1.) : N;
        const uint32_t Id=uint32_t(Out.V.size());
        auto Add=[&](Vec P,float U,float V)
        {
            Out.V.push_back({{float(P.X),float(P.Y),float(P.Z)},
                {float(Axis.X),float(Axis.Y),float(Axis.Z)},{U,V},{Color,Color,Color,255}});
        };
        Add(A,0,0); Add(B,1,0); Add(C,1,1);
        if(!Tri) Add(D,0,1);
        for(uint32_t K=1;K<=(Tri ? 1u : 2u);++K)
            Out.I.insert(Out.I.end(),{Id,Id+K+unsigned(Flip),Id+K+unsigned(!Flip)});
    }

    // The clamp retains the original top, back, bolt and footprint.
    // Recess the inside under the toe to clear a 150 mm rail foot.
    void Clamp(uint32_t Id,bool Left)
    {
        const uint32_t K=Plate0+Pitch*Id;
        const uint32_t B=K+(Left ? 82u : 20u);
        const Vec Y=(Get(K)-Get(K+1)).Unit()*(Left ? -1. : 1.);
        const Vec X=(Get(K)-Get(K+5)).Unit();
        const double Seat=Get(K+2).Z+Lip;
        Vec Low[2],High[2],Edge[2];
        for(unsigned J=0;J<2;++J)
        {
            const bool Reverse=Left!=(J==1);
            const uint32_t Outer=B+J*4+unsigned(Reverse);
            const uint32_t Inner=B+J*4+unsigned(!Reverse);
            const Vec Old=Get(Outer),Tip=Get(Inner);
            const Vec Back=Get(B+J*4+(Reverse ? 2 : 3));
            const Vec Dir=J ? X*(-1.) : X;
            Low[J]=Old+Y*(Step-13.05);
            High[J]={Low[J].X,Low[J].Y,Seat};
            Edge[J]=High[J]+Y*(Half-Step)+Up*.04;
            Place(Out.V[Outer],High[J]);
            Place(Out.V[Inner],{Tip.X,Tip.Y,Seat});
            Face(High[J],Back,Old,Low[J],Dir,61);
        }
        const uint32_t Toe=B+(Left ? 12u : 8u);
        for(uint32_t J=Toe;J<Toe+2;++J) Out.V[J].Position[2]=float(Seat);
        Face(Low[0],Low[1],High[1],High[0],Y*(-1.),46);
        Face(High[0],High[1],Edge[1],Edge[0],Up*(-1.),41);
    }

    struct Slice
    {
        Vec Centre,Y;
        bool Merge=false;
        bool Bearing=false;
        // Web, fillet, slope, flange edge, bottom edge.
        std::array<Vec,5> Side(double Sign) const
        {
            const Vec Dir=Y*Sign;
            constexpr double W[]={.9,1.3,3.,Half,Half};
            constexpr double H[]={2.8,2.2,Lip,Lip,0.};
            std::array<Vec,5> Result;
            for(int J=0;J<5;++J)
                Result[J]=Centre+Dir*(Merge ? 3.5 : W[J])+Up*(Merge ? (4-J)*1.4 : H[J]);
            return Result;
        }
    };

    void Profile(const std::vector<FSection>& Raw,unsigned Track,unsigned Rail)
    {
        const uint32_t Start=192+Track*1056+15*24+Rail*12;
        std::array<Vec,21> Mid,Side;
        for(unsigned J=0;J<=20;++J)
        {
            const uint32_t P=Start+24*std::min(J,19u);
            const Vec A=Get(P+(J==20 ? 3u : 0u)),B=Get(P+(J==20 ? 2u : 1u));
            Mid[J]=(A+B)*.5;
            Side[J]=(B-A).Unit();
            if(J<20)
            {
                // Retain both top faces, four side faces and all six face numbers.
                for(uint32_t K:{4u,5u,8u,9u})
                    Out.V[P+K].Position[2]=Out.V[P+K+(K%2 ? 1 : 3)].Position[2]-3.4f;
            }
        }
        std::vector<Slice> Bed;
        Bed.reserve(322);
        for(int J=0;J<=160;++J)
        {
            const int Slot=J-1-int(Track);
            const bool Fixed=Slot>=0 && Slot<154;
            Vec A,B,Y1,Y2;
            if(Fixed)
            {
                // Same global 35 mm translation as Profile::Fasteners.
                const uint32_t Id=Track*308+2*uint32_t(Slot)+(1-Rail);
                const auto P=[&](uint32_t I){return Read(Raw[2].Vertex(Plate0+Pitch*Id+I).Position);};
                const Vec Along=Get(195)-Get(192);
                const Vec Gauge=Vec{-Along.Y,Along.X,0}.Unit()*(Rail ? 3.5 : -3.5);
                Y1=(P(6)-P(7)).Unit();
                Y2=(P(3)-P(2)).Unit();
                A=(P(6)+P(7))*.5+Gauge;
                B=(P(2)+P(3))*.5+Gauge;
            }
            else
            {
                const uint32_t First=308+12*(125+350*Track+uint32_t(J));
                const auto P=[&](uint32_t I){return Read(Raw[4].Vertex(First+I).Position);};
                Y1=(P(8)-P(11)).Unit();
                Y2=(P(9)-P(10)).Unit();
                A=(P(8)+P(11))*.5+Y1*(Rail ? 79.5 : -79.5);
                B=(P(9)+P(10))*.5+Y2*(Rail ? 79.5 : -79.5);
            }
            // At either splice the original wall is still buried in a
            // sleeper. End the new foot at the top of that same sleeper.
            if(J==0) Bed.push_back({{Mid[0].X,Mid[0].Y,A.Z},Side[0],true,true});
            else Bed.push_back({A,Y1,false,true});
            if(J==160) Bed.push_back({{Mid.back().X,Mid.back().Y,B.Z},Side.back(),true});
            else Bed.push_back({B,Y2});
        }
        for(double Sign:{-1.,1.})
        {
            // Preserve the 70 mm head at the measuring plane 13 mm below the top.
            std::array<Vec,21> Upper;
            std::array<Vec,4> Previous{};
            for(unsigned J=0;J<=20;++J)
            {
                std::array<Vec,4> Line;
                constexpr double W[]={3.5,2.9,1.5,.9};
                constexpr double H[]={3.4,4.,4.3,4.9};
                for(int K=0;K<4;++K)
                    Line[K]=Mid[J]+Side[J]*(Sign*((J==0 || J==20) ? 3.5 : W[K]))-Up*H[K];
                const uint32_t Anchor=Start+24*std::min(J,19u);
                Line[0]=Get(Anchor+(Sign>0. ? (J==20 ? 5u : 4u) : (J==20 ? 8u : 9u)));
                if(J)
                    for(int K=0;K<3;++K)
                        Face(Previous[K],Line[K],Line[K+1],Previous[K+1],Side[J]*Sign-Up,65);
                Upper[J]=Line[3];
                Previous=Line;
            }
            // The flange rests flat on every support. The head uses the
            // original 6 m spans. A single strip joins both lists of vertices.
            std::vector<Vec> Lower;
            Lower.reserve(Bed.size());
            for(size_t J=0;J<Bed.size();++J)
            {
                const auto Line=Bed[J].Side(Sign);
                Lower.push_back(Line[0]);
                if(!J) continue;
                const auto Prev=Bed[J-1].Side(Sign);
                for(int K=0;K<4;++K)
                    Face(Prev[K],Line[K],Line[K+1],Prev[K+1],Bed[J].Y*Sign+Up,74);
            }
            // A second row follows the underside of the head every 75 cm.
            // This keeps triangles away from the irregular steps in the feet.
            std::array<Vec,161> Guide;
            for(unsigned J=0;J<=160;++J)
            {
                const auto K=std::min(J/8,19u);
                const double T=(J-K*8)*.125;
                const auto Centre=Mid[K]*(1.-T)+Mid[K+1]*T;
                const auto Dir=Side[K]*(1.-T)+Side[K+1]*T;
                Guide[J]=Centre+Dir*(Sign*((J==0 || J==160) ? 3.5 : .9))-Up*6.1;
            }
            const auto Strip=[&](const auto& Top,const auto& Bottom)
            {
                size_t A=0,B=0;
                while(A+1<Top.size() || B+1<Bottom.size())
                {
                    const Vec Wall=Side[10]*Sign;
                    if(B+1==Bottom.size() || (A+1<Top.size() &&
                       (Top[A+1]-Bottom[B]).Length()<(Bottom[B+1]-Top[A]).Length()))
                    {
                        Face(Top[A],Top[A+1],Bottom[B],{},Wall,59,true);
                        ++A;
                    }
                    else
                    {
                        Face(Top[A],Bottom[B+1],Bottom[B],{},Wall,59,true);
                        ++B;
                    }
                }
            };
            Strip(Upper,Guide);
            Strip(Guide,Lower);
        }
        for(size_t J=1;J<Bed.size();++J)
        {
            const auto& A=Bed[J-1];
            const auto& B=Bed[J];
            if(!A.Bearing)
                Face(A.Side(-1)[4],B.Side(-1)[4],B.Side(1)[4],A.Side(1)[4],Up*(-1.),44);
        }
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Partner,
                    std::vector<FSection>& Sections,Storage& Out)
{
    const bool City=Name=="city_39";
    if((!City && Name!="detail_39") || Sections.size()!=(City ? 18u : 26u) ||
       KharovskStation::Hash(Partner)!=(City ? 0x7fa48a5ced7e4981ULL : 0xb75ff48cad8537a2ULL)) return false;
    std::vector<FSection> Raw;
    if(Parse(Partner,Raw)) return false;
    auto& S=Sections[City ? 11 : 2];
    if(!S.Vertices || !S.Indices) return false;
    if(City ? (S.Material!=71 || S.NumVertices!=5472 || S.NumIndices!=8208) :
              (S.Material!=1 || S.NumVertices!=90026 || S.NumIndices!=124278)) return false;
    Storage Work;
    Work.V.reserve(S.NumVertices+(City ? 62000u : 21000u));
    Work.I.reserve(S.NumIndices+(City ? 84000u : 31000u));
    for(uint32_t I=0;I<S.NumVertices;++I) Work.V.push_back(S.Vertex(I));
    for(uint32_t I=0;I<S.NumIndices;++I) Work.I.push_back(S.IndexAt(I));
    Writer Build{Work};
    if(City)
    {
        for(unsigned I=0;I<2;++I)
            for(unsigned J=0;J<2;++J) Build.Profile(Raw,I,J);
    }
    else
    {
        for(uint32_t I=0;I<616;++I)
            for(bool Left:{false,true}) Build.Clamp(I,Left);
    }
    Out=std::move(Work);
    S={S.Material,uint32_t(Out.V.size()),uint32_t(Out.I.size()),
        reinterpret_cast<const uint8_t*>(Out.V.data()),reinterpret_cast<const uint8_t*>(Out.I.data())};
    return true;
}
}
