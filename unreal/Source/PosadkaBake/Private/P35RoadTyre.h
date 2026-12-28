// Шоссейная покрышка. У протектора и обоих плеч единая сетка без накладных
// шашек. Координаты в см до масштабирования ступиц PosadkaLineup.
#pragma once
#include "P35FactoryRim.h"
#include <array>
#include <numbers>

namespace PosadkaBake::RoadTyre
{
struct Row
{
    double Y,Radius,Cut,Phase;
};
// Поперечный разрез от середины к плечу. Два водоотвода с каждого борта,
// фаски, непрерывное центральное ребро и наклонные каналы в боковых рядах.
// Последнее кольцо стыкуется с закраиной исходной боковины.
inline constexpr Row Profile[]={
    {0.,28.48,0.,0.},{1.23,28.46,.14,.19},{1.395,28.37,.14,.19},
    {1.57,27.73,0.,.19},{2.24,27.73,0.,.19},{2.43,28.35,.47,.19},
    {2.58,28.44,.57,.20},{3.82,28.43,.59,.30},{4.82,28.40,.55,.49},
    {4.98,28.30,.45,.49},{5.13,27.70,0.,.49},{5.81,27.70,0.,.49},
    {5.99,28.26,.46,.49},{6.13,28.36,.55,.49},{7.20,28.16,.53,.38},
    {7.84,27.81,.36,.24},{8.29,27.30,.18,.09},{8.52,26.80,0.,0.},
    {8.6625,26.148,0.,0.}
};
inline constexpr int Last=int(std::size(Profile))-1;
inline constexpr int Samples=4;
inline constexpr double Tau=2.*std::numbers::pi;

struct Direction
{
    double X{},Y{},Z{};
    void Add(Direction V) {X+=V.X;Y+=V.Y;Z+=V.Z;}
    double Dot(Direction V) const {return X*V.X+Y*V.Y+Z*V.Z;}
    Direction Unit() const
    {
        const double L=std::sqrt(Dot(*this));
        return L<1.e-10 ? Direction{} : Direction{X/L,Y/L,Z/L};
    }
};

inline Direction Normal(const FVertex& A,const FVertex& B,const FVertex& C)
{
    double D[3],E[3];
    for (int J=0;J<3;++J)
    {
        D[J]=C.Position[J]-A.Position[J];
        E[J]=B.Position[J]-A.Position[J];
    }
    return Direction{D[1]*E[2]-D[2]*E[1],D[2]*E[0]-D[0]*E[2],D[0]*E[1]-D[1]*E[0]}.Unit();
}

// Старые кольца сохраняют посадку, рельеф надписей и границу материала.
// Между кольцами боковины и дорожки шаг меняется вчетверо без
// T-образных стыков, включая угловой шов UV.
inline bool Rebuild(std::vector<FSection>& Parts,FRefinedSection& Out,bool Wide)
{
    const auto S=Parts.front();
    const unsigned Pitch=Wide ? 64 : 48, Length=Pitch*Samples, Source=Pitch*29*6;
    if (S.Material!=(Wide ? 13u : 1u) || S.NumVertices<Source || S.NumIndices<Source) return false;
    const double Seat=FactoryRim::Radius(S.Vertex(0));
    const bool Tall=Seat<20.;
    const int Flip=S.Vertex(0).Position[0]>0 ? 1 : -1;
    if (std::abs(Seat-(Tall ? 18.9 : 21.9))>.001 || (Tall && Wide)) return false;

    FRefinedSection Next;
    auto& V=Next.Vertices;
    auto& F=Next.Indices;
    V.reserve(S.NumVertices+2*Last*Length);
    F.reserve(S.NumIndices+12*Last*Length);
    // На ободе оставляем исходный профиль. Нормали на выпуклой боковине
    // выводим из касательных к сечению вместо блика на каждом пояске.
    for (unsigned I=0;I<Source;++I)
    {
        const unsigned Band=(I/6)%29;
        if (Band>=4 && Band<25) continue;
        auto P=S.Vertex(I);
        const double R=FactoryRim::Radius(P),H=std::abs(P.Position[1]);
        const unsigned J=std::min(Band,28-Band);
        constexpr double Levels[]={7.525,8.3125,8.925,8.75,8.6625};
        const unsigned K=std::abs(H-Levels[J]*(Wide ? 8./7. : 1.))<.001 ? J : J+1;
        constexpr double Radial[]={-.68,-.38,-.04,.085,.22};
        const double N=Radial[K];
        P.Normal[0]=float(N*P.Position[0]/R);
        P.Normal[1]=float(std::copysign(std::sqrt(1.-N*N),P.Position[1]));
        P.Normal[2]=float(N*P.Position[2]/R);
        F.push_back(std::uint32_t(V.size()));
        V.push_back(P);
    }
    const unsigned Start=unsigned(V.size()),First=unsigned(F.size());
    unsigned Previous=0;
    for (int I=-Last;I<=Last;++I)
    {
        const int K=std::abs(I);
        const unsigned Begin=unsigned(V.size()),Count=K==Last ? Pitch : Length;
        const auto P=Profile[K];
        for (unsigned J=0;J<=Count;++J)
        {
            // Последний сектор имеет отдельные UV, но общую нормаль с первым.
            constexpr double Steps[]={0.,.084,.49,.916};
            const unsigned Slot=K==Last ? 0 : J%Samples;
            const double T=K==Last ? J : J/Samples+Steps[Slot];
            const double Variation=.085*std::sin(Tau*7*T/Pitch);
            const double Stagger=I<0 ? .33*std::clamp((Last-K)*.5,0.,1.) : 0.;
            // У плеча высокой шины с опережением рисунка выводим дно канавки ближе
            // к началу шага на 1,06 мм. Глубина и гребни остаются прежними.
            // Так сжатие не выворачивает косую стенку поперечного канала.
            const double Lead=Tall && I<0 && K==Last-2 && Slot==0 ? .03 : 0.;
            const double A=Tau*(T+P.Phase+Stagger-Lead+(K>=Last-1 ? 0. : Variation))/Pitch;
            const double Y=std::copysign(P.Y,I);
            const double D=Slot==0 ? P.Cut : 0.;
            const double R=P.Radius-D+(Tall ? 0. : .72*std::max(0.,1.-(Last-K)*.4));
            const double H=Y*(Wide ? 8./7. : 1.);
            const double Darkness=std::clamp(std::max(D/.57,(28.25-P.Radius)*2.),0.,1.);
            const bool Groove=(K==3 || K==4 || K==10 || K==11);
            const double Shade=Groove ? 1. : D>0 ? Darkness : 0.;
            const auto C=std::uint8_t(std::lround((Wide ? 9. : 4.)*(1.-.7*Shade)));
            const float U=Wide ? float(T/Pitch) : float(-12.79-.19*Shade);
            const float W=Wide ? float(.5+.3*Y/8.6625) : -12.f;
            FVertex Q{{float(Flip*R*std::cos(A)),float(Flip*H),float(R*std::sin(A))},
                      {0,0,0},{U,W},{C,C,C,255}};
            // Точное совпадение с исходной сеткой, включая поворот на правом борту.
            if (K==Last)
            {
                const auto B=S.Vertex(J%Pitch*174+(I<0 ? 24 : 150));
                if (std::abs(FactoryRim::Radius(B)-R)>.001 || std::abs(B.Position[1]-Flip*H)>.001) return false;
                Q=B;
                if (Wide && J==Count) Q.UV[0]=1.f;
            }
            V.push_back(Q);
        }
        if (I>-Last)
        {
            // Между кольцами разного шага соединяем каждый сектор веером.
            const unsigned Old=Begin-Previous-1;
            for (unsigned J=0,L=0;J<Old || L<Count;)
            {
                const unsigned A=Previous+J,B=Begin+L;
                if ((2*J+1)*Count<=(2*L+1)*Old)
                {
                    F.insert(F.end(),{A,A+1,B});
                    ++J;
                }
                else
                {
                    F.insert(F.end(),{A,B+1,B});
                    ++L;
                }
            }
        }
        Previous=Begin;
    }
    const auto SmoothEnd=unsigned(V.size());
    std::vector<Direction> Smooth(SmoothEnd-Start);
    const auto Face=[&](unsigned I){return Normal(V[F[I]],V[F[I+1]],V[F[I+2]]);};
    for (unsigned I=First;I<F.size();I+=3)
    {
        const Direction N=Face(I);
        if (N.Dot(N)<.99) return false;
        for (int J=0;J<3;++J) Smooth[F[I+J]-Start].Add(N);
    }
    for (unsigned I=0;I<Smooth.size();)
    {
        const unsigned End=I+(I==0 || I+Pitch+1==Smooth.size() ? Pitch : Length);
        Smooth[I].Add(Smooth[End]);
        Smooth[End]=Smooth[I];
        I=End+1;
    }
    for (auto& N:Smooth) N=N.Unit();
    // На стенках прорезей не усредняем встречные нормали соседних граней.
    for (unsigned I=First;I<F.size();I+=3)
    {
        const Direction N=Face(I);
        for (int J=0;J<3;++J)
        {
            auto& Index=F[I+J];
            auto M=Smooth[Index-Start];
            if (M.Dot(N)<.62)
            {
                V.push_back(V[Index]);
                Index=unsigned(V.size()-1);
                M=N;
            }
            auto& Q=V[Index];
            Q.Normal[0]=float(M.X); Q.Normal[1]=float(M.Y); Q.Normal[2]=float(M.Z);
        }
    }
    // Впадина между встречными стенками могла потерять все общие
    // нормали. Убираем вершины, на которые больше не ссылается ни одна грань.
    std::vector<unsigned> IndexMap(V.size());
    for (unsigned Index:F) IndexMap[Index]=1;
    unsigned Used=0;
    for (unsigned I=0;I<V.size();++I) if (IndexMap[I])
    {
        IndexMap[I]=Used;
        V[Used++]=V[I];
    }
    for (auto& Index:F) Index=IndexMap[Index];
    V.resize(Used);
    // Сохраняем подворот борта, диск и клеймо. Все ссылки смещаются вместе.
    const auto Offset=unsigned(V.size())-Source;
    for (unsigned I=Source;I<S.NumVertices;++I) V.push_back(S.Vertex(I));
    for (unsigned I=Source;I<S.NumIndices;++I)
    {
        if (S.IndexAt(I)<Source) return false;
        F.push_back(S.IndexAt(I)+Offset);
    }
    Out=std::move(Next);
    Parts.front()=Out.View(S.Material);
    return true;
}
}
