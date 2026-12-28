// Разборное колесо из штатной модели после WheelTrim. Посадочный диаметр
// меняет спицы и обод, центр ступицы и разболтовка остаются на месте.
#pragma once
#include "P35Refine.h"
#include <utility>

namespace PosadkaBake::FactoryRim
{
inline double Radius(const FVertex& V)
{
    return std::hypot(double(V.Position[0]),double(V.Position[2]));
}

inline void Resize(FVertex& V,double Seat,double Delta)
{
    constexpr double Hub=6.15;
    const double R=Radius(V);
    if (!Delta || R<=Hub+1.e-5) return;
    // Внутри ступицы сдвига нет, на последних 28 мм сдвиг постоянный.
    // Между ними масштаб плавный, с положительной производной на всех четырёх размерах.
    const double Width=Seat-2.8-Hub;
    const double T=std::clamp((R-Hub)/Width,0.,1.);
    const double Tangent=1.+Delta*T*T*(3.-2.*T)/R;
    const double Radial=1.+Delta*6.*T*(1.-T)/Width;
    const double X=V.Position[0]/R,Z=V.Position[2]/R;
    V.Position[0]=float(V.Position[0]*Tangent);
    V.Position[2]=float(V.Position[2]*Tangent);
    // Обратная транспонированная матрица в полярном базисе.
    const double A=(X*V.Normal[0]+Z*V.Normal[2])/Radial;
    const double B=(X*V.Normal[2]-Z*V.Normal[0])/Tangent;
    const double L=std::hypot(A,B,double(V.Normal[1]));
    V.Normal[0]=float((X*A-Z*B)/L);
    V.Normal[1]=float(V.Normal[1]/L);
    V.Normal[2]=float((Z*A+X*B)/L);
}

// У сменных шин посадочная кромка находится на Y=±8,6 или ±9,2 см.
// Заводской обод заканчивается около ±7,5. Заводим резину до пересечения
// с металлом. Борт принадлежит шине: у узкой штатной шины он уже есть.
// Развёртка, порядок обхода и разрешение каждой стороны берутся из её сетки.
inline bool SeatTyre(std::vector<FSection>& Sections,FRefinedSection& Out)
{
    if (Sections.empty()) return false;
    const auto S=Sections.front();
    if ((S.Material!=13 && S.Material!=47 && S.Material!=48) || S.NumIndices%3 || !S.NumVertices)
        return false;
    double Seat=1000;
    for (unsigned I=0;I<S.NumVertices;++I) Seat=std::min(Seat,Radius(S.Vertex(I)));
    if (Seat<18.89 || Seat>23.71) return false;

    FRefinedSection Next;
    Next.Vertices.resize(S.NumVertices);
    Next.Indices.resize(S.NumIndices);
    std::memcpy(Next.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Next.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
    unsigned Edges[2]{};
    for (unsigned I=0;I<S.NumIndices;I+=3)
    for (unsigned J=0;J<3;++J)
    {
        const auto A=S.Vertex(S.IndexAt(I+J)),B=S.Vertex(S.IndexAt(I+(J+1)%3));
        if (Radius(A)>Seat+.001 || Radius(B)>Seat+.001) continue;
        const double Width=std::abs(A.Position[1]);
        if (std::abs(A.Position[1]-B.Position[1])>.001 ||
            (std::abs(Width-8.6)>.001 && std::abs(Width-9.2)>.001)) return false;
        ++Edges[A.Position[1]>0];
        const auto First=std::uint32_t(Next.Vertices.size());
        // Короткая фаска в месте перехода к боковине. Зазор по радиусу
        // учитывает разницу между 64 хордами шины и 48 хордами обода.
        auto Pair=[&](double Inset,double Depth,double Tilt)
        {
            for (auto V:{A,B})
            {
                const double R=Radius(V),X=V.Position[0]/R,Z=V.Position[2]/R;
                const double N=1./std::hypot(1.,Tilt);
                V.Position[0]=float((R-Inset)*X);
                V.Position[2]=float((R-Inset)*Z);
                V.Position[1]=float(std::copysign(Width-Depth,V.Position[1]));
                V.Normal[0]=float(-X*N);
                V.Normal[1]=float(std::copysign(Tilt*N,V.Position[1]));
                V.Normal[2]=float(-Z*N);
                V.UV[1]+=float((V.UV[1]<.5f ? -1. : 1.)*Depth*.022);
                Next.Vertices.push_back(V);
            }
        };
        Pair(0,0,.75);
        Pair(.14,.24,.14);
        Pair(.19,Width-7.28,.02);
        for (auto K:{First,First+2})
            Next.Indices.insert(Next.Indices.end(),{K+1,K,K+2,K+1,K+2,K+3});
    }
    if (Edges[0]!=64 || Edges[1]!=64) return false;
    Out=std::move(Next);
    Sections.front()=Out.View(S.Material);
    return true;
}

// Storage держит буферы до конца запекания обоих мешей. Возвращаем родную
// шину только для штатного размера, остальным нужна шина из каталога.
inline bool Split(const FSection& Dressed,int Size,bool Stamped,std::vector<FRefinedSection>& Storage,
                  std::vector<FSection>& Rim,std::vector<FSection>& StockTyre)
{
    constexpr double Seats[]={21.9,23.7,18.9,21.3};
    const int Native=Stamped ? 2 : 0;
    if (Size<0 || Size>3 || Dressed.Material!=1 || !Dressed.Vertices || !Dressed.Indices ||
        Dressed.NumIndices%3) return false;
    const double Seat=Seats[Native],Delta=Seats[Size]-Seat;
    enum { Face,Lip,Hardware,Tyre };
    std::vector<FRefinedSection> Next(4);
    // После отделения от диска оставляем общие вершины дорожки общими.
    // Расщеплённые на фасках нормали и угловой UV-шов остаются независимыми.
    std::vector<std::uint32_t> TyreMap(Size==Native ? Dressed.NumVertices : 0,Dressed.NumVertices);
    double Inner=100,Outer=0;
    for (std::uint32_t I=0;I<Dressed.NumIndices;I+=3)
    {
        FVertex Tri[3];
        bool Rubber=true,Metal=true,Barrel=false;
        double R=100;
        for (int J=0;J<3;++J)
        {
            const auto Index=Dressed.IndexAt(I+J);
            if (Index>=Dressed.NumVertices) return false;
            auto& V=Tri[J];
            V=Dressed.Vertex(Index);
            const auto C=V.Color[0];
            const bool Grey=C==V.Color[1] && C==V.Color[2];
            Rubber&=Grey && C<=7;
            Metal&=Grey && (Stamped ? (C==17 || C==23) : (C==96 || C==128 || C==178));
            Barrel|=V.UV[0]>-12.2f || std::abs(V.Position[1])>6.;
            R=std::min(R,Radius(V));
        }
        // Рельеф боковины тоже состоит из тёмной резины. У клапана
        // собственный оттенок, он всегда остаётся с диском.
        const int Part=Rubber ? Tyre : !Metal ? Hardware : Barrel && R>=Seat-2.801 ? Lip : Face;
        if (Part==Tyre)
        {
            Inner=std::min(Inner,R);
            if (Size!=Native) continue;
            auto& Out=Next[Tyre];
            for (unsigned J=0;J<3;++J)
            {
                auto& To=TyreMap[Dressed.IndexAt(I+J)];
                if (To==Dressed.NumVertices)
                {
                    To=std::uint32_t(Out.Vertices.size());
                    Out.Vertices.push_back(Tri[J]);
                }
                Out.Indices.push_back(To);
            }
            continue;
        }
        auto& Out=Next[Part];
        for (auto& V:Tri)
        {
            if (Metal)
            {
                Outer=std::max(Outer,Radius(V));
                // На внутренней стороне край полки уходил за боковину
                // на 1,75 мм. Доводим полку до того же радиуса, что и лицевую.
                if (Part==Lip && std::abs(std::abs(V.Position[1])-7.7f)<.001f &&
                    std::abs(Radius(V)-Seat)<.001)
                {
                    const double Scale=1.+.20/Seat;
                    V.Position[0]=float(V.Position[0]*Scale);
                    V.Position[2]=float(V.Position[2]*Scale);
                    V.Position[1]=std::copysign(7.68f,V.Position[1]);
                }
                Resize(V,Seat,Delta);
                // MI_14 и MI_15 умножают цвет вершины на пигмент. На литье
                // компенсируем штатный серебристый, на штамповке сохраняем
                // контраст выштамповки относительно сменной тёмной эмали.
                const auto C=V.Color[0];
                const auto Shade=Stamped ? (C==17 ? 188 : 255) :
                    Part==Lip ? (C==178 ? 254 : 183) : (C==96 ? 171 : 228);
                V.Color[0]=V.Color[1]=V.Color[2]=std::uint8_t(Shade);
            }
            else if (Part==Hardware && R>Seat-2.)
            {
                // Клапан перемещается целиком, без растяжения резьбы и колпачка.
                const double Side=V.Position[1]>0 ? 1. : -1.;
                V.Position[0]+=float(Side*Delta*std::cos(2.));
                V.Position[2]+=float(Delta*std::sin(2.));
            }
            Out.Indices.push_back(std::uint32_t(Out.Vertices.size()));
            Out.Vertices.push_back(V);
        }
    }
    if (std::abs(Inner-Seat)>.001 || std::abs(Outer-Seat-.2)>.001 ||
        Next[Face].Vertices.empty() || Next[Lip].Vertices.empty() || Next[Hardware].Vertices.empty()) return false;
    Storage.swap(Next);
    Rim={Storage[Face].View(14),Storage[Lip].View(15),Storage[Hardware].View(1)};
    StockTyre.clear();
    if (Size==Native) StockTyre.push_back(Storage[Tyre].View(1));
    return true;
}
}
