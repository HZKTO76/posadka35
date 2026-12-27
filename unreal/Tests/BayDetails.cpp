// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/BayDetails.cpp -o BayDetails
// ./BayDetails [unreal/Content/PosadkaData/meshes/garage.p35 [out/garage.p35]]
#include "../Source/PosadkaBake/Private/P35BayDetails.h"
#include "../Source/Posadka35/PosadkaBayLight.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Bytes=std::vector<std::uint8_t>;
Bytes Encode(const std::vector<FSection>& Parts)
{
    Bytes Data{'P','3','5','M'};
    auto U32=[&](std::uint32_t X)
    {
        for (int I=0;I<32;I+=8) Data.push_back(std::uint8_t(X>>I));
    };
    U32(1);
    U32(std::uint32_t(Parts.size()));
    for(const auto& S:Parts)
    {
        U32(S.Material);
        U32(S.NumVertices);
        U32(S.NumIndices);
        Data.insert(Data.end(),S.Vertices,S.Vertices+S.NumVertices*sizeof(FVertex));
        Data.insert(Data.end(),S.Indices,S.Indices+S.NumIndices*sizeof(std::uint32_t));
    }
    return Data;
}

// Сверяем штатный garage.p35 по группам исходного экспорта независимо
// от пространственного фильтра. Кабель проходит вплотную к левым ключам.
void ValidateRacks(const FSection& Original,const FSection& Kept,const FSection& Finished)
{
    using Index=std::uint32_t;
    constexpr std::array<std::array<Index,2>,36> Removed{{
        {5640,360},{6012,360},{6384,204},{6620,36},{6716,548},{11176,288},
        {13564,120},{16166,48},{16226,72},{16310,24},{16658,312},{17198,240},
        {19412,252},{19674,168},{19864,504},{20514,84},{20608,168},{20786,168},
        {20966,420},{21396,84},{21636,336},{21982,84},{22078,504},{23176,768},{24292,384},{25786,768},{26902,384},
        {27338,1608},{28958,2520},{31490,1608},
        {33244,168},{33422,84},{33516,168},{33696,252},{33958,84},{34052,84}}};
    Index Next=0;
    for(Index I=0;I<Original.NumIndices;I+=3)
    {
        bool Tool=false;
        for(auto [Start,Count]:Removed) Tool|=I>=3*Start && I<3*(Start+Count);
        if(Tool) continue;
        assert(Next+3<=Kept.NumIndices);
        for(Index K=0;K<3;++K)
        {
            const auto A=Original.Vertex(Original.IndexAt(I+K)),B=Kept.Vertex(Kept.IndexAt(Next++));
            assert(!std::memcmp(&A,&B,sizeof(FVertex)));
        }
    }
    assert(Next==Kept.NumIndices);
    int NewMesh[5]{};
    int Eyes[6]{},Pins[6]{},Guard[9]{};
    for(Index I=Kept.NumVertices;I<Finished.NumVertices;++I)
    {
        const auto A=Finished.Vertex(I);
        const auto [X,Y,Z]=A.Position;
        if(X>-611 && X<-547 && Y>-868 && Y<-856 && Z>175 && Z<265) ++NewMesh[0];
        // В шести отдельных гнёздах западного щита проверяем сквозные
        // накидные головки и оба крепёжных штыря со стороны камеры.
        if(X>-977. && X<-971. && Y>-732. && Y<-659. && Z>139. && Z<203.)
        {
            const int J=int(std::lround((-Y-665.)/12.3));
            assert(J>=0 && J<6);
            constexpr double Widths[]={4.6,4.1,3.6,3.2,2.7,2.2};
            const double Width=Widths[J],Height=186.-5.1*J-8.6*Width;
            const double Radius=std::hypot(Y+665.+12.3*J,Z-Height)/Width;
            assert(Radius>.499);
            if(Radius<.60) ++Eyes[J];
            if(std::abs(X+973.62)<.01) ++Pins[J];
        }
        // Фронтальный край ламп MI_29 при X=-825,8 см. Девять вертикальных
        // прутьев идут перед ними с зазором даже у крайних поперечин.
        if(X>-831. && X<-820. && Y>10. && Y<62. && Z>166. && Z<204.)
        {
            const int J=int(std::lround((Y-36.)/6.27))+4;
            assert(X>-825. && J>=0 && J<9);
            ++Guard[J];
        }
        auto CheckBench=[&](int J,double Along,double Depth)
        {
            if (std::abs(Along)<175 && Depth>32 && Depth<43 && Z>136 && Z<206) ++NewMesh[J];
            if (std::abs(Along)<51 && Depth>66 && Depth<96 && Z>=99.5 && Z<132) ++NewMesh[J+1];
        };
        CheckBench(1,-X-349,1000-Y);
        CheckBench(3,Y-567,1000-X);
    }
    assert(NewMesh[0]>1500);
    for(int J=0;J<6;++J) assert(Eyes[J]>=24 && Pins[J]>=12);
    for(int N:Guard) assert(N>=4);
    for(int I:{1,3}) assert(NewMesh[I]>6500 && NewMesh[I+1]>1500);
    // Не вырезаем часть кабеля при неожиданном пересечении исходного треугольника со стендом.
    FRefinedSection Wrong,Partial;
    Wrong.Vertices.resize(Original.NumVertices);
    Wrong.Indices.resize(Original.NumIndices);
    std::memcpy(Wrong.Vertices.data(),Original.Vertices,Original.NumVertices*sizeof(FVertex));
    std::memcpy(Wrong.Indices.data(),Original.Indices,Original.NumIndices*sizeof(Index));
    for(int I:{0,5,6,11,12})
    {
        const Index J=Removed[I][0]*3;
        const auto Saved=Wrong.Indices[J];
        Wrong.Indices[J]=Wrong.Indices[0];
        assert(!Bay::ClearRacks(Wrong.View(1),Partial));
        Wrong.Indices[J]=Saved;
        Partial={};
    }
}

void ValidateLabels(const FSection& In,const FSection& Out)
{
    assert(Out.Material==33 && Out.NumIndices>In.NumIndices && Out.NumVertices>In.NumVertices);
    assert(!std::memcmp(In.Vertices,Out.Vertices,In.NumVertices*sizeof(FVertex)));
    assert(!std::memcmp(In.Indices,Out.Indices,In.NumIndices*sizeof(std::uint32_t)));
    auto Read=[](const float* P){return Bay::V{P[0],P[1],P[2]};};
    int Used[16]{};
    for(std::uint32_t J=In.NumIndices;J<Out.NumIndices;J+=3)
    {
        const auto A=Out.Vertex(Out.IndexAt(J)),B=Out.Vertex(Out.IndexAt(J+1)),C=Out.Vertex(Out.IndexAt(J+2));
        const auto P=Read(A.Position),N=(Read(B.Position)-P).Cross(Read(C.Position)-P);
        assert(N.Dot(N)>1.e-9);
        int Cell=-1;
        for(auto V:{A,B,C})
        {
            assert(N.Dot(Read(V.Normal))<0 && std::abs(Read(V.Normal).Dot(Read(V.Normal))-1.)<1.e-5);
            assert(V.UV[0]>1. && V.UV[0]<2. && V.UV[1]>0. && V.UV[1]<1.);
            const int ID=int((V.UV[0]-1)*4)+4*int(V.UV[1]*4);
            assert(Cell<0 || Cell==ID);
            Cell=ID;
            ++Used[ID];
        }
    }
    for(int N:Used) assert(N>0);
}

void ValidatePrints(const FSection& Original,const FSection& Prints)
{
    using Bay::V;
    auto Read=[](const float* P){return V{P[0],P[1],P[2]};};
    assert(Prints.Material==35);
    // Не потерять вывески, часы и нижнюю полосу стен при разбиении листов.
    for(unsigned I=0;I<Original.NumVertices;++I)
    {
        const auto A=Original.Vertex(I);
        bool Found=false;
        for(unsigned J=0;J<Prints.NumVertices && !Found;++J)
        {
            const auto B=Prints.Vertex(J);
            const V D=Read(A.Position)-Read(B.Position);
            Found=D.Dot(D)<1.e-6 && A.UV[0]==B.UV[0] && A.UV[1]==B.UV[1];
        }
        assert(Found);
    }
    double Peak[3]{};
    for(unsigned I=0;I<Prints.NumIndices;I+=3)
    {
        const auto A=Prints.Vertex(Prints.IndexAt(I)),B=Prints.Vertex(Prints.IndexAt(I+1)),
                   C=Prints.Vertex(Prints.IndexAt(I+2));
        const auto P=Read(A.Position),N=(Read(B.Position)-P).Cross(Read(C.Position)-P);
        for(const auto& Corner:{A,B,C})
        {
            const auto Normal=Read(Corner.Normal);
            assert(std::abs(Normal.Dot(Normal)-1)<.00001 && N.Dot(Normal)<0);
        }
        const auto [X,Y,Z]=P;
        if(Z<109) continue;
        auto Height=[&](int K,double H)
        {
            assert(H>=-.001 && H<(K ? 2.5 : .6));
            Peak[K]=std::max(Peak[K],H);
        };
        if(X>=-25 && X<=177 && Y<-869 && Z<=270) Height(0,Y+869.7);
        if(X>990 && Y<-600) Height(1,993-X);
        if(Y>990 && X<-650) Height(2,993-Y);
    }
    assert(Peak[0]>.2 && Peak[1]>1.5 && Peak[2]>1.5);
}

void Validate(const FSection& In,const FSection& Out)
{
    assert(In.Material==Out.Material && Out.NumIndices>In.NumIndices && Out.NumVertices>In.NumVertices);
    assert(!std::memcmp(In.Vertices,Out.Vertices,In.NumVertices*sizeof(FVertex)));
    assert(!std::memcmp(In.Indices,Out.Indices,In.NumIndices*sizeof(std::uint32_t)));
    auto Read=[](const float* P){return Bay::V{P[0],P[1],P[2]};};
    int Walls[5]{},Lights[2]{},Accents[3]{};
    double Bottom[2]{680,680},Left[2]{1000,1000},Right[2]{-1000,-1000};
    for(std::uint32_t I=In.NumVertices;I<Out.NumVertices;++I)
    {
        const auto V=Out.Vertex(I);
        const auto P=Read(V.Position),N=Read(V.Normal);
        assert(std::abs(N.Dot(N)-1)<1.e-5);
        assert(V.Color[3]==255);
        if(In.Material==29)
        {
            assert(V.UV[0]==.5 && (V.UV[1]==.5 || (V.UV[1]>=4 && V.UV[1]<=12)));
            if(V.UV[1]>.5)
            {
                if(P.Y< -860 && P.Z>380 && P.Z<440) ++Accents[0];
                else if(P.X>980 && P.Z>356 && P.Z<450) ++Accents[1];
                else if(P.Y>885 && P.Y<900 && P.Z>302 && P.Z<307) ++Accents[2];
                else assert(false);
                continue;
            }
        }
        else for(double U:V.UV) assert(U>=-13. && U<=-12.);
        // Предел заднего хода камеры по двум горизонтальным осям 760 см.
        // Внутри этого квадрата допускается сток у пола и свет выше 445 см.
        assert(std::abs(P.X)<=1000 && std::abs(P.Y)<=1000 && P.Z>=-.01 && P.Z<680);
        if (P.Z>=463. && P.Y< -790.)
        {
            assert(In.Material==1 && P.X>=-785 && P.X<=409 && P.Z>=475);
            ++Walls[3];
        }
        else if (P.Z>=463.)
        {
            const int J=P.Y>0;
            assert(std::abs(P.Y-(J?185:-94))<=11.5 && std::abs(P.X)<=257);
            if(In.Material==29) assert(std::abs(P.X-(J?-52:48))<=125 && P.Z<467);
            // Проверяем зазор до четырёх прежних подвесов и их плафонов.
            if (P.Z>=485. && P.Z<=509.)
                assert(std::hypot(std::abs(P.X)-150.,std::abs(P.Y)-200.)>26.6);
            if (P.Z>=505.)
                assert(std::hypot(std::abs(P.X)-150.,std::abs(P.Y)-200.)>1.2);
            if (P.Z<472.)
            {
                Left[J]=std::min(Left[J],P.X);
                Right[J]=std::max(Right[J],P.X);
                Bottom[J]=std::min(Bottom[J],P.Z);
            }
            ++Lights[J];
        }
        else if (std::abs(P.X)>760) ++Walls[P.X<0];
        else if (std::abs(P.Y)>760) ++Walls[2+(P.Y<0)];
        else
        {
            assert(P.Z<1. && P.Y< -230 && P.Y> -270);
            ++Walls[4];
        }
    }
    for(int N:Accents) assert(In.Material==29 ? N>400 : N==0);
    for (int N:Walls) assert(In.Material==29 ? N==0 : N>1000);
    for(int J=0;J<2;++J)
    {
        assert(Lights[J]>80);
        const auto& Fixture=PosadkaBay::Fixtures[J];
        assert(Fixture.X==(J?-52:48) && Fixture.Y==(J?185:-94));
        assert(Fixture.AimX==Fixture.X && Fixture.Z==457 && Fixture.Shadow);
        assert((Right[J]+Left[J])*.5==(J?-52:48));
        assert(Right[J]-Left[J]==(In.Material==29 ? 249 : 255));
        assert(In.Material==29 ? Bottom[J]==463. : Bottom[J]>463.);
    }
    for(std::uint32_t J=In.NumIndices;J<Out.NumIndices;J+=3)
    {
        const auto A=Out.Vertex(Out.IndexAt(J)),B=Out.Vertex(Out.IndexAt(J+1)),C=Out.Vertex(Out.IndexAt(J+2));
        const auto P=Read(A.Position),N=(Read(B.Position)-P).Cross(Read(C.Position)-P);
        assert(N.Dot(N)>1.e-9);
        for(auto V:{A,B,C}) assert(N.Dot(Read(V.Normal))<0);
    }
}
}
int main(int Argc,char** Argv)
{
    const auto Source=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/meshes/garage.p35";
    std::ifstream File(Source,std::ios::binary);
    const Bytes Raw(std::istreambuf_iterator<char>(File),{});
    std::vector<FSection> Original;
    assert(!Parse(Raw,Original));
    std::vector<FRefinedSection> Storage;
    auto BadAtlas=Original;
    BadAtlas.at(9).Material=34;
    assert(!DressBay(BadAtlas,Storage));
    Storage.clear();
    auto Parts=Original;
    assert(DressBay(Parts,Storage));
    assert(!DressBay(Parts,Storage));
    FRefinedSection Racks;
    assert(Bay::ClearRacks(Original[2],Racks));
    const auto Data=Encode(Parts);
    std::vector<FSection> Check;
    assert(!Parse(Data,Check) && Check.size()==Original.size());
    ValidateRacks(Original[2],Racks.View(1),Check[2]);
    for(std::size_t I=0;I<Parts.size();++I)
        if(I==2 || I==3) Validate(I==2 ? Racks.View(1) : Original[I],Check[I]);
        else if(I==7) ValidateLabels(Original[I],Check[I]);
        else if(I==9) ValidatePrints(Original[I],Check[I]);
        else assert(Encode({Original[I]})==Encode({Check[I]}));
    std::vector<FRefinedSection> Second;
    auto Again=Original;
    assert(DressBay(Again,Second) && Encode(Again)==Data);
    std::uint32_t Vertices=0,Triangles=0;
    for(const auto& Part:Check)
    {
        Vertices+=Part.NumVertices;
        Triangles+=Part.NumIndices/3;
    }
    // Бюджет статической сетки до сборки Nanite и резервной геометрии.
    assert(Vertices<570000 && Triangles<580000 && Data.size()<27*1024*1024);
    std::cout<<"Garage OK: "<<Vertices<<" vertices, "<<Triangles<<" triangles, "<<Data.size()<<" bytes\n";
    if(Argc==3)
    {
        assert(!std::filesystem::exists(Argv[2]) || !std::filesystem::equivalent(Source,Argv[2]));
        std::ofstream Output(Argv[2],std::ios::binary);
        Output.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Output.close();
        assert(Output);
    }
}
