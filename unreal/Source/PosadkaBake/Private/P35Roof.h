// Водосток и обе стойки кузова составляют один профиль из 15 колец.
// В углу крыши исходный вектор сечения почти параллелен оси стойки.
// Строим сечение в поперечной плоскости без такого вырождения.
#pragma once
#include "P35Mesh.h"
#include <algorithm>
#include <numbers>

namespace PosadkaBake::Roof
{
struct V
{
    double X,Y,Z;
    V operator+(V B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    V operator-(V B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    V operator*(double S) const { return {X*S,Y*S,Z*S}; }
    V Cross(V B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
    V Unit() const { return *this*(1./std::hypot(X,Y,Z)); }
};

// Лист крыши в заводских мешах имеет по три отдельных вершины на
// треугольник. Отделяем его от стойки и рейлингов по развёртке 20×24
// (48×24 на универсале), проверяем отсутствие общих индексов.
inline void Crown(const FSection& S,std::vector<FVertex>& Buffer,double Front,double Back,V Center,bool Wagon)
{
    const int Across=Wagon ? 48 : 20;
    const auto Node=[Across](const FVertex& A)
    {
        return int(std::round(A.UV[1]*24))*(Across+1)+int(std::round(A.UV[0]*Across));
    };
    std::vector<unsigned> Faces;
    std::vector<unsigned> Uses(Buffer.size());
    for (unsigned I=0;I<S.NumIndices;++I) ++Uses[S.IndexAt(I)];
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        bool In=true;
        for (int J=0;J<3;++J)
        {
            const auto Index=S.IndexAt(I+J);
            const auto& A=Buffer[Index];
            const double U=A.UV[0], T=A.UV[1];
            if (A.Position[2]<Center.Z-3.1 || A.Normal[2]>-.5 ||
                U<0 || U>1 || T<0 || T>1 ||
                std::abs(A.Position[1]-(1.-2.*U)*(Center.Y+.4))>.005 ||
                std::abs(A.Position[0]-std::lerp(Front,Back,T))>3.51)
            { In=false; break; }
            if (Uses[Index]!=1) return;
        }
        if (In) Faces.push_back(I);
    }
    if (Faces.size()!=unsigned(Across*24*2)) return;
    // В углу исходный лист уходит на 3 см под стекло. Поднимаем
    // завальцовку до верхней границы проёма, сохраняя рёбра в середине.
    std::vector<V> Normals((Across+1)*25);
    for (auto I:Faces)
    {
        // Исходная наружная поверхность обращена внутрь салона.
        std::swap(Buffer[S.IndexAt(I+1)],Buffer[S.IndexAt(I+2)]);
        V P[3];
        for (int J=0;J<3;++J)
        {
            auto& A=Buffer[S.IndexAt(I+J)];
            const double U=1.-2.*A.UV[0],T=std::abs(2.*A.UV[1]-1.);
            A.Position[2]+=float((.35+2.*U*U+.9*std::pow(U,10))*std::pow(T,14));
            P[J]={A.Position[0],A.Position[1],A.Position[2]};
        }
        const auto N=(P[2]-P[0]).Cross(P[1]-P[0]);
        for (int J=0;J<3;++J)
        {
            auto& Total=Normals[Node(Buffer[S.IndexAt(I+J)])];
            Total=Total+N;
        }
    }
    for (auto I:Faces) for (int J=0;J<3;++J)
    {
        auto& A=Buffer[S.IndexAt(I+J)];
        const auto N=Normals[Node(A)].Unit();
        A.Normal[0]=float(N.X); A.Normal[1]=float(N.Y); A.Normal[2]=float(N.Z);
    }
}

inline bool Fit(const FSection& S,std::vector<FVertex>& Buffer,bool Wagon)
{
    struct Sample { unsigned Index; int Row,Column,Side; };
    std::vector<Sample> Samples;
    struct Knot { V Raw,Position,Normal; };
    Knot Knots[2][15][12]{};
    V Centers[2][15]{};
    unsigned Mask[2][15]{};
    // Совпадения единичных UV есть и на крыше, и на окантовках.
    // Требуем целую ячейку сетки 14×12, затем полный комплект с обоих бортов.
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        Sample Tri[3];
        int MinI=14,MaxI=0,MinJ=12,MaxJ=0;
        float Top=0;
        for (int K=0;K<3;++K)
        {
            const auto Index=S.IndexAt(I+K);
            const auto& A=Buffer[Index];
            if (A.Position[2]<83 || std::abs(A.Position[1])<48) { Top=0; break; }
            const double U=14.*A.UV[0],W=12.*A.UV[1];
            const int P=int(std::round(U)),Q=int(std::round(W));
            if (P<0 || P>14 || Q<0 || Q>12 || std::abs(U-P)>.0005 || std::abs(W-Q)>.0005)
            { Top=0; break; }
            Top=std::max(Top,A.Position[2]);
            MinI=std::min(MinI,P); MaxI=std::max(MaxI,P);
            MinJ=std::min(MinJ,Q); MaxJ=std::max(MaxJ,Q);
            Tri[K]={Index,P,Q%12,A.Position[1]<0};
        }
        if (Top<118 || MaxI-MinI!=1 || MaxJ-MinJ!=1) continue;
        for (auto P:Tri)
        {
            Samples.push_back(P);
            auto& Seen=Mask[P.Side][P.Row];
            if (Seen&(1u<<P.Column)) continue;
            Seen|=1u<<P.Column;
            auto& C=Centers[P.Side][P.Row];
            const auto& A=Buffer[P.Index].Position;
            const V Q={A[0],A[1],A[2]};
            Knots[P.Side][P.Row][P.Column].Raw=Q;
            C=C+Q*(1./12.);
        }
    }
    // У сменного кузова «Сарая» экспортёр заранее дробит четыре
    // длинных пролёта. Их исходные кольца сохраняются в той же UV-сетке.
    const bool Divided=Wagon && Samples.size()==2*10*12*6;
    if (!Divided && Samples.size()!=2*14*12*6) return false;
    if (Divided) for (const auto& A:Buffer)
    {
        const double U=14.*A.UV[0],W=12.*A.UV[1];
        const int I=int(std::round(U)),J=int(std::round(W));
        if ((I!=0 && I!=7 && I!=14) || J<0 || J>12 || std::abs(U-I)>.0005 || std::abs(W-J)>.0005) continue;
        const V Q={A.Position[0],A.Position[1],A.Position[2]};
        const V Ref=I==0 ? V{83,75.5,94} : I==7 ? V{-77,60.175,141.5} : V{-202,74.3675,95};
        if (std::hypot(Q.X-Ref.X,std::abs(Q.Y)-Ref.Y,Q.Z-Ref.Z)>3.6) continue;
        const int Side=Q.Y<0;
        if (Mask[Side][I]&(1u<<(J%12))) continue;
        Mask[Side][I]|=1u<<(J%12);
        Knots[Side][I][J%12].Raw=Q;
        Centers[Side][I]=Centers[Side][I]+Q*(1./12.);
    }
    for (auto& Side:Mask) for (auto M:Side) if (M!=4095) return false;
    Crown(S,Buffer,Centers[0][6].X+12.5,Centers[0][8].X-(Wagon ? 9.5 : 13.5),Centers[0][7],Wagon);
    // Оси эллипса остаются поперёк и по высоте стойки. Распределяем
    // старый поворот шва UV равномерно, чтобы не сложить ни одной грани.
    constexpr double Phase[]={0,0,0,0,0,0,0,8,24,43,63,83,103,123,140};
    constexpr double Estate[]={0,0,0,0,0,0,0,25,47,69,91,113,135,157,165};
    constexpr double Height[]={2.75,2.8,2.8,2.8,2.7,2.65,2.6,2.6,2.7,2.8,3.1,3.46,3.8,4.1,4.8};
    constexpr double Narrow[]={3.1,3.1,3.,2.9,2.8,2.7,2.6,2.6,2.6,2.72,2.8,2.9,3.,3.1,3.1};
    constexpr double Width[]={2.25,2.25,2.25,2.25,2.25,2.25,2.25,2.25,2.25,2.32,2.41,2.54,2.63,2.65,2.7};
    for (int Side=0;Side<2;++Side) for (int I=0;I<15;++I)
    {
        const auto& C=Centers[Side];
        const auto D=(C[std::min(14,I+1)]-C[std::max(0,I-1)]).Unit();
        const auto Up=V{0,1,0}.Cross(D).Unit(),Out=D.Cross(Up);
        const double Roll=Wagon ? Estate[I] : Phase[I];
        const double H=Wagon ? Narrow[I] : Height[I],W=Width[I];
        for (int J=0;J<12;++J)
        {
            // В исходном профиле обход направлен внутрь. Меняем направление
            // вдоль кольца, чтобы наружная нормаль совпала с лицом грани UE.
            const double A=(-J*30.+(Side ? -Roll : Roll))*std::numbers::pi/180.;
            auto Pow=[](double X,double Exp){ return std::copysign(std::pow(std::abs(X),Exp),X); };
            auto& K=Knots[Side][I][J];
            K.Position=C[I]+Up*(H*Pow(std::cos(A),.92))+Out*(W*Pow(std::sin(A),.92));
            K.Normal=(Up*(Pow(std::cos(A),1.08)/H)+Out*(Pow(std::sin(A),1.08)/W)).Unit();
        }
    }
    auto Set=[](FVertex& B,V Q,V N)
    {
        B.Position[0]=float(Q.X); B.Position[1]=float(Q.Y); B.Position[2]=float(Q.Z);
        B.Normal[0]=float(N.X); B.Normal[1]=float(N.Y); B.Normal[2]=float(N.Z);
    };
    if (Divided)
    {
        // Восстанавливаем барицентрические координаты на исходной
        // диагонали. Проверка позиции отделяет соседние листы с такими же UV.
        for (auto& B:Buffer)
        {
            if (B.Position[2]<86 || std::abs(B.Position[1])<48 ||
                B.UV[0]<0 || B.UV[0]>1 || B.UV[1]<0 || B.UV[1]>1) continue;
            const auto& G=Knots[B.Position[1]<0];
            const double U=B.UV[0]*14.,W=B.UV[1]*12.;
            const int I=std::min(13,int(U)),J=std::min(11,int(W));
            const double A=U-I,D=W-J;
            auto Blend=[&](V Knot::* Field)
            {
                const double E=std::max(0.,A+D-1.);
                return G[I][J].*Field*(1.-A-D+E)+G[I+1][J].*Field*(A-E)+
                       G[I][(J+1)%12].*Field*(D-E)+G[I+1][(J+1)%12].*Field*E;
            };
            const auto Q=Blend(&Knot::Raw);
            if (std::hypot(B.Position[0]-Q.X,B.Position[1]-Q.Y,B.Position[2]-Q.Z)<.01)
                Set(B,Blend(&Knot::Position),Blend(&Knot::Normal).Unit());
        }
    }
    else for (auto P:Samples)
    {
        const auto& K=Knots[P.Side][P.Row][P.Column];
        Set(Buffer[P.Index],K.Position,K.Normal);
    }
    return true;
}
}
