// c++ -std=c++20 -O2 unreal/Tests/Garage/Shelf.cpp -o /tmp/shelf
// /tmp/shelf unreal/Content/PosadkaData/meshes/garage.p35
#include "../../Source/PosadkaBake/Private/P35BayDetails.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Bay::V;

V Local(const FVertex& A)
{
    return {37.-A.Position[1],840.+A.Position[0],A.Position[2]};
}

bool OnShelf(V P)
{
    return std::abs(P.X)<136. && P.Y>-2. && P.Y<55. && P.Z>=18. && P.Z<280.;
}

// Взгляд из центра помещения на западную стену. Измеряем реальный
// вылет поверхности по лучу в сантиметрах от X = −840 см.
double Front(const FRefinedSection& S,double X,double Z)
{
    double Y=0.;
    const auto Point=[&](Bay::Index I){return Local(S.Vertices[S.Indices[I]]);};
    for(Bay::Index I=0;I<S.Indices.size();I+=3)
    {
        const auto P=Point(I);
        if(!OnShelf(P)) continue;
        const auto A=Point(I+1)-P,B=Point(I+2)-P;
        const double D=A.X*B.Z-A.Z*B.X;
        if(std::abs(D)<1.e-7) continue;
        const double U=((X-P.X)*B.Z-(Z-P.Z)*B.X)/D;
        const double T=(A.X*(Z-P.Z)-A.Z*(X-P.X))/D;
        if(U>=-1.e-6 && T>=-1.e-6 && U+T<=1.000001)
            Y=std::max(Y,P.Y+A.Y*U+B.Y*T);
    }
    return Y;
}

void Prints(const FRefinedSection& Labels,const char* Source)
{
    if(Source)
    {
        // Эталон порядка чтения на той же стене — «НЕ КУРИТЬ» и плакат.
        std::ifstream File(Source,std::ios::binary);
        const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
        std::vector<FSection> Sections;
        assert(!Parse(Bytes,Sections) && Sections.size()==10);
        for(int I:{7,9})
        {
            const auto& M=Sections[I];
            const auto Start=I==9 ? 32u : 0u;
            assert(M.NumVertices>=Start+4 && M.Material==(I==9 ? 35u : 33u));
            const auto A=M.Vertex(Start),B=M.Vertex(Start+1),C=M.Vertex(Start+3);
            assert(A.Normal[0]>.99 && (B.Position[1]-A.Position[1])*(B.UV[0]-A.UV[0])<0.);
            assert((C.Position[2]-A.Position[2])*(C.UV[1]-A.UV[1])<0.);
        }
    }
    std::array<int,16> Cells{};
    for(Bay::Index I=0;I<Labels.Indices.size();I+=3)
    {
        const auto& A=Labels.Vertices[Labels.Indices[I]];
        if(!OnShelf(Local(A))) continue;
        const int Cell=int((A.UV[0]-1.)*4.)+4*int(A.UV[1]*4.);
        assert(Cell>=0 && Cell<16);
        ++Cells[Cell];
        for(int J=1;J<=2;++J)
        {
            const auto& B=Labels.Vertices[Labels.Indices[I+J]];
            if(B.UV[0]!=A.UV[0]) assert((B.Position[1]-A.Position[1])*(B.UV[0]-A.UV[0])<0.);
            if(B.UV[1]!=A.UV[1]) assert((B.Position[2]-A.Position[2])*(B.UV[1]-A.UV[1])<0.);
        }
    }
    for(int I=0;I<6;++I) assert(Cells[I]>=2);
    assert(Cells[4]>=24 && Cells[5]>=24);
}
}

int main(int Argc,char** Argv)
{
    FRefinedSection Mesh,Labels;
    Bay::Builder(Mesh,&Labels).Build();
    Prints(Labels,Argc>1 ? Argv[1] : nullptr);
    const auto At=[&](double X,double Z){return Front(Mesh,X,Z);};
    const auto Gap=[&](double X,double Z){return Front(Labels,X,Z)-At(X,Z);};
    // Плоские наклейки на М-8В и растворителе не совпадают с подложкой.
    for(double X:{-54.,-29.}) for(double D:{-5.,0.,5.})
        assert(Gap(X+D,110.)>.035 && Gap(X+D,110.)<.09);
    // Полуокружность эмали на верхнем ярусе не должна стать многогранной
    // болванкой, а огибающая надпись — уйти внутрь корпуса между вершинами.
    double MaxError=0.;
    for(int I=-16;I<=16;++I)
    {
        const double X=-116.+I*.53,Y=At(X,109.)-26.;
        MaxError=std::max(MaxError,std::abs(std::hypot(X+116.,Y)-10.5));
        if(std::abs(I)<=12) assert(Gap(X,109.)>.025 && Gap(X,109.)<.14);
    }
    assert(MaxError<.022);
    // Сквозная ручка, два динамика с сеткой поверх диффузоров.
    assert(At(61.,141.6)>37.8 && At(61.,137.5)==0.);
    for(double S:{-1.,1.})
    {
        const double X=61.+25.54*S+.61;
        const double Grid=At(X,117.),Cone=At(X,117.35);
        assert(Grid>50.3 && Cone>49.5 && Grid-Cone>.2);
    }
    // Старая шкала MI_29 выступает на 51 см, риски должны быть перед ней.
    assert(At(61.,125.6)<50.2 && At(61.,125.6)>49.);
    for(int I=-17;I<=17;++I) assert(At(61.+I*.529,121.05)>51.);
    std::cout<<"Shelf OK, radial error "<<MaxError<<" cm, labels, grille, tuner and handle\n";
}
