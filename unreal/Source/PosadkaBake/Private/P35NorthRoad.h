// Молодёжная, проезд 205–206. Только после верификации обоих P35M в
// Porches::Prepare, до StreetLamps, Nanite и построения сложной коллизии.
#pragma once
#include "P35Porches.h"
#include "../../Posadka35/PosadkaNorthRoad.h"
#include <array>

namespace PosadkaBake::NorthRoad
{
using Molodezhnaya::Buffer;
struct Storage
{
    Porches::Storage Base;
    Buffer Pavement,Gravel,Beds,Fence;
};

inline FSection View(uint32_t Material,const Buffer& B)
{
    return {Material,uint32_t(B.Vertices.size()),uint32_t(B.Indices.size()),
        reinterpret_cast<const uint8_t*>(B.Vertices.data()),reinterpret_cast<const uint8_t*>(B.Indices.data())};
}

// Грядки сгруппированы по 48 граней, ограда — по две грани на пролёт.
// Не оставляем торчащие торцы или неиспользуемые вершины посреди проезда.
inline void ClearStrip(FSection& S,Buffer& B)
{
    std::vector<uint32_t> Remap(S.NumVertices,UINT32_MAX);
    for (uint32_t F=0;F<S.NumIndices/3;++F)
    {
        if (S.Material==78 ? (F>=336 && F<816) : ((F>=36 && F<38) || (F>=44 && F<74))) continue;
        for (uint32_t J=3*F;J<3*F+3;++J)
        {
            const auto K=S.IndexAt(J);
            if (Remap[K]==UINT32_MAX)
            {
                Remap[K]=uint32_t(B.Vertices.size());
                B.Vertices.push_back(S.Vertex(K));
            }
            B.Indices.push_back(Remap[K]);
        }
    }
    S=View(S.Material,B);
}

inline double Ease(double X)
{
    X=std::clamp(X,0.,1.);
    return X*X*(3.-2.*X);
}

// Поперечник в метрах. Просадка по двум полосам наката до 4 мм.
// Плечи плавно уходят в существующий рельеф city_95. На внутренней
// стороне сохраняем угол сарая в 2,914 м от оси на пикете 28,55.
inline FVertex Profile(double S,double Offset,double Z0,double Z1)
{
    const auto& Road=PosadkaNorthRoad::Road;
    const auto P=Road.At(S);
    const double T=S/Road.Length;
    const double Ramp=Ease(S/5.)*Ease((Road.Length-S)/5.);
    const double Pinch=Offset>0. ? Ease((S-19.)/7.)*Ease((37.-S)/7.) : 0.;
    const double A=std::abs(Offset);
    const double Edge=Ease((A-2.2)/.55);
    const double Wear=std::exp(-std::pow((A-1.05)/.34,2.));
    const double Shoulder=std::clamp((A-2.75)/1.20,0.,1.);
    const double Sway=.024*std::sin(S*2.14+Offset)+.017*std::sin(S*.79-.4*Offset);
    const double Width=A-(.28*std::min(A/2.75,1.)+.85*Shoulder)*Pinch+Edge*Ramp*Sway;
    const double Y=std::copysign(Width,Offset);
    const double WorldX=P.X+P.DY*Y,WorldY=P.Y-P.DX*Y;
    // Высоты старых поперечников, уклон и перелом у второй дуги
    // согласованы с измеренными отметками MI78, без изменения рельефа.
    const double Centre=Z0+(Z1-Z0)*T-.046*std::pow(std::sin(3.141592653589793*T),2.);
    const double Crown=.030*std::pow(std::min(A/2.75,1.),1.55);
    const double Z=Centre-Crown-.121*Shoulder-.004*Wear*Ramp;
    const double Bright=Ramp*(-.052*Wear-.13*Shoulder+.014*std::sin(S*.78+Offset));
    FVertex V{{float((WorldX+1690.)*100.),float((WorldY+1170.)*100.),float(Z*100.)},
        {0.f,0.f,0.f},{float(-WorldY*.31),float(1.-WorldX*.31)},{171,173,178,255}};
    for (unsigned I=0;I<3;++I)
        V.Color[I]=uint8_t(std::lround(V.Color[I]*(1.+Bright)+Shoulder*Ramp*(I==0 ? 12. : I==1 ? 5. : -6.)));
    return V;
}

// Стык с грунтовой обочиной. Совпадающие XYZ и нормали копируются
// побайтно. У обеих секций прежний масштаб UV дорожного покрытия.
inline void Split(Buffer& Main,Buffer& Gravel)
{
    const auto Border=[](uint32_t I)
    {
        if (I<80) return I==22 || I==23 || I==27 || I==29 ||
                         I==30 || I==31 || I==36 || I==38;
        const auto Slot=(I-80)%15;
        return Slot<=2 || Slot>=12;
    };
    Buffer Asphalt;
    Asphalt.Vertices.assign(Main.Vertices.begin(),Main.Vertices.begin()+80);
    std::vector<uint32_t> ToMain(Main.Vertices.size(),UINT32_MAX),ToRim=ToMain;
    for (uint32_t J=0;J<80;++J) ToMain[J]=J;
    for (size_t K=0;K<Main.Indices.size();K+=3)
    {
        const auto* Face=Main.Indices.data()+K;
        const bool Shoulder=K>=192 && Border(Face[0]) && Border(Face[1]) && Border(Face[2]);
        Buffer& Target=Shoulder ? Gravel : Asphalt;
        auto& Remap=Shoulder ? ToRim : ToMain;
        for (unsigned D=0;D<3;++D)
        {
            const uint32_t J=Face[D];
            if (Remap[J]==UINT32_MAX)
            {
                Remap[J]=uint32_t(Target.Vertices.size());
                Target.Vertices.push_back(Main.Vertices[J]);
            }
            Target.Indices.push_back(Remap[J]);
        }
    }
    Main=std::move(Asphalt);
}

inline bool Connect(FSection& S,Buffer& Out,Buffer& Gravel)
{
    if (S.Material!=63 || S.NumVertices!=110 || S.NumIndices!=276) return false;
    auto& V=Out.Vertices;
    auto& I=Out.Indices;
    // Последние 28 граней — два круговых окончания дороги. Сохраняем
    // обе существующие полосы и буквально используем их граничные ряды.
    for (uint32_t J=0;J<80;++J) V.push_back(S.Vertex(J));
    for (uint32_t J=0;J<192;++J)
    {
        const auto K=S.IndexAt(J);
        if (K>=V.size()) return false;
        I.push_back(K);
    }
    const double Z0=V[25].Position[2]*.01,Z1=V[34].Position[2]*.01;
    static constexpr double Across[]={3.95,3.4,2.75,2.45,1.48,1.05,.67,0.,-.67,-1.05,-1.48,-2.45,-2.75,-3.4,-3.95};
    struct Row
    {
        std::array<uint32_t,std::size(Across)> Id{};
        std::array<double,std::size(Across)> U{};
        size_t Count=0;
        void Add(uint32_t N,double Value) { Id[Count]=N; U[Count++]=Value; }
    };
    const auto End=[](const std::array<uint32_t,5>& Indices)
    {
        Row R;
        constexpr double X[]={3.95,2.75,0.,-2.75,-3.95};
        for (size_t K=0;K<Indices.size();++K) R.Add(Indices[K],X[K]);
        return R;
    };
    Row Last=End({22,23,25,27,29});
    const auto& R=PosadkaNorthRoad::Road;
    const double Knots[]={0.,R.Bends[0].Start,R.Bends[0].End,R.Bends[1].Start,R.Bends[1].End,R.Length};
    for (size_t K=1;K<std::size(Knots);++K)
    {
        const double Span=Knots[K]-Knots[K-1];
        const int Steps=int(std::ceil(Span/(K%2 ? 1.4 : .47)));
        for (int J=1;J<=Steps;++J)
        {
            Row Now;
            if (K+1==std::size(Knots) && J==Steps) Now=End({30,31,34,36,38});
            else
            {
                const double D=Knots[K-1]+Span*J/Steps;
                for (const double Y:Across)
                {
                    Now.Add(uint32_t(V.size()),Y);
                    V.push_back(Profile(D,Y,Z0,Z1));
                }
            }
            // Связываем ряды с разным числом вершин без Т-стыков.
            size_t A=0,B=0;
            while (A+1<Last.Count || B+1<Now.Count)
            {
                if (B+1==Now.Count || (A+1<Last.Count && Last.U[A+1]>=Now.U[B+1]))
                {
                    I.insert(I.end(),{Last.Id[A],Last.Id[A+1],Now.Id[B]});
                    ++A;
                }
                else
                {
                    I.insert(I.end(),{Last.Id[A],Now.Id[B+1],Now.Id[B]});
                    ++B;
                }
            }
            Last=Now;
        }
    }
    // P35M использует порядок обхода UE. Нормали взвешены по площади.
    for (size_t K=192;K<I.size();K+=3)
    {
        const auto* P=V[I[K]].Position;
        const auto* Q=V[I[K+1]].Position;
        const auto* T=V[I[K+2]].Position;
        for (unsigned D=0;D<3;++D)
        {
            const unsigned A=(D+1)%3,B=(D+2)%3;
            const float N=(T[A]-P[A])*(Q[B]-P[B])-(T[B]-P[B])*(Q[A]-P[A]);
            if (D==2 && !(N>0.)) return false;
            for (unsigned L=0;L<3;++L)
                if (I[K+L]>=80) V[I[K+L]].Normal[D]+=N;
        }
    }
    for (size_t K=80;K<V.size();++K)
    {
        auto& N=V[K].Normal;
        const float Size=std::sqrt(N[0]*N[0]+N[1]*N[1]+N[2]*N[2]);
        if (!(Size>0.)) return false;
        for (auto& C:N) C/=Size;
    }
    Split(Out,Gravel);
    S=View(63,Out);
    return true;
}

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,std::span<const uint8_t> Other,
                    std::vector<FSection>& Sections,Storage& Result)
{
    if (Name!="city_96" && Name!="detail_96") return false;
    Storage Data;
    std::vector<FSection> Parts;
    if (!Porches::Prepare(Name,Bytes,Other,Parts,Data.Base)) return false;
    if (Name=="city_96")
    {
        if (Parts.empty() || !Connect(Parts[0],Data.Pavement,Data.Gravel)) return false;
        Parts.push_back(View(75,Data.Gravel));
    }
    else
    {
        if (Parts.size()!=12 || Parts[3].Material!=78 || Parts[3].NumIndices!=3024 ||
            Parts[5].Material!=80 || Parts[5].NumIndices!=396) return false;
        ClearStrip(Parts[3],Data.Beds);
        ClearStrip(Parts[5],Data.Fence);
    }
    Result=std::move(Data);
    Sections=std::move(Parts);
    return true;
}
}
