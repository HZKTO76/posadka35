// Аргумент — папка готовых torp_0.p35 … torp_14.p35 после запекания.
// Проверяются именно поставляемые панели, без повторной формовки в тесте.
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaBake;
constexpr int Id=PosadkaLineup::Torp;
constexpr auto Layout=PosadkaLineup::Layout(Id);

struct Vec
{
    double X,Y,Z;
    Vec operator-(Vec P) const {return {X-P.X,Y-P.Y,Z-P.Z};}
    double Dot(Vec P) const {return X*P.X+Y*P.Y+Z*P.Z;}
    Vec Cross(Vec P) const {return {Y*P.Z-Z*P.Y,Z*P.X-X*P.Z,X*P.Y-Y*P.X};}
};
Vec Read(const float* P) {return {P[0],P[1],P[2]};}

struct Span
{
    double Low=1000.,High=-1000.;
    void Add(double D) {Low=std::min(Low,D); High=std::max(High,D);}
    double Size() const {return High-Low;}
};

bool Near(double A,double B) {return std::abs(A-B)<=.05;} // полмиллиметра

struct Lamp
{
    double Area=0.,Y=0.,Z=0.;
    void Add(double Lateral,double Height,double Weight)
    {
        Area+=Weight;
        Y+=Lateral*Weight;
        Z+=Height*Weight;
    }
    void Check(double ExpectedY,double ExpectedZ) const
    {
        assert(Area>0.);
        assert(Near(Y/Area,ExpectedY) && Near(Z/Area,ExpectedZ));
    }
};

struct Model
{
    Span Length,Body,Mirrors,Height,Stop;
    Lamp Front[2],Tail[2],Brake;
    unsigned Triangles=0,Defects=0;

    void Section(int Panel,const FSection& Part)
    {
        for (unsigned I=0;I<Part.NumVertices;++I)
        {
            const auto V=Part.Vertex(I);
            const auto N=Read(V.Normal);
            assert(std::abs(N.Dot(N)-1.)<1.e-5);
            const auto [X,Y,Z]=Read(V.Position);
            Length.Add(X);
            Height.Add(Z);
            // Исключаем из ширины только корпуса зеркал на передних дверях.
            if ((Panel==10 || Panel==11) && Part.Material==1 && X>60. && X<82. && Z>93. && Z<108.)
                Mirrors.Add(Y);
            else Body.Add(Y);
            if (Panel==14 && Part.Material==4) Stop.Add(Y);
        }
        unsigned Flat=0,Inverted=0;
        for (unsigned K=0;K<Part.NumIndices;K+=3)
        {
            ++Triangles;
            const auto A=Part.Vertex(Part.IndexAt(K)),B=Part.Vertex(Part.IndexAt(K+1)),
                       C=Part.Vertex(Part.IndexAt(K+2));
            const auto P=Read(A.Position),Q=Read(B.Position),R=Read(C.Position);
            // В P35M используется порядок индексов UE. Каждая нормаль
            // должна быть направлена наружу, даже вдоль узкого скругления.
            const auto Face=(R-P).Cross(Q-P);
            const double TwiceArea=std::sqrt(Face.Dot(Face));
            if (TwiceArea<=1.e-8) {++Flat; continue;}
            if (Face.Dot(Read(A.Normal))<=0. || Face.Dot(Read(B.Normal))<=0. ||
                Face.Dot(Read(C.Normal))<=0.) ++Inverted;
            if (Part.Material!=3 && Part.Material!=4) continue;
            const double Y=(P.Y+Q.Y+R.Y)/3.,Z=(P.Z+Q.Z+R.Z)/3.;
            const int Side=Y>0. ? 1 : 0;
            if (Part.Material==3)
            {
                assert(Panel==5+Side);
                Front[Side].Add(Y,Z,TwiceArea*.5);
            }
            else if (Panel==0) Tail[Side].Add(Y,Z,TwiceArea*.5);
            else
            {
                assert(Panel==14);
                Brake.Add(Y,Z,TwiceArea*.5);
            }
        }
        if (Flat || Inverted)
            std::cerr<<"torp_"<<Panel<<" MI_"<<Part.Material<<" degenerate "<<Flat
                     <<" inverted "<<Inverted<<'\n';
        Defects+=Flat+Inverted;
    }

    void Check() const
    {
        std::cout<<"2114 "<<Triangles<<" triangles, "<<Length.Size()<<" x "<<Body.Size()
                 <<" x "<<Height.High<<" cm, mirrors "<<Mirrors.Size()<<" cm"<<std::endl;
        assert(Near(Length.Low,-197.2) && Near(Length.High,215.) && Near(Length.Size(),412.2));
        assert(Near(Body.Low,-82.5) && Near(Body.High,82.5) && Near(Body.Size(),165.));
        assert(Near(Mirrors.Low,-98.5) && Near(Mirrors.High,98.5) && Near(Mirrors.Size(),197.));
        assert(Near(Height.High,140.2));
        assert(Near(Length.High,Layout.Parked.X) && Near(Body.High,Layout.Parked.Y));
        assert(Near(Height.High,2.*Layout.Parked.Z));
        assert(Near(Length.Size(),2.*(Layout.Extent.X+3.)));
        assert(Near(Body.Size(),2.*(Layout.Extent.Y+2.)));
        assert(Near(Length.High+3.,Layout.Light.X) && Near(Length.Low-3.,Layout.Tail.X));
        for (int Side:{0,1})
        {
            const double S=Side ? 1. : -1.;
            const auto F=PosadkaLineup::Hub(Side,Id),R=PosadkaLineup::Hub(Side+2,Id);
            assert(Near(F.X,129.) && Near(R.X,-117.) && Near(F.X-R.X,246.));
            assert(Near(F.X-R.X,100.*PosadkaLineup::Cars[Id].Spec.Base));
            assert(Near(F.Y,S*70.) && Near(R.Y,S*68.5) && Near(F.Z,28.08) && Near(R.Z,28.08));
            Front[Side].Check(S*46.08,62.66);
            Tail[Side].Check(S*50.35,70.36);
            Front[Side].Check(S*Layout.Light.Y,Layout.Light.Z);
            Tail[Side].Check(S*Layout.Tail.Y,Layout.Tail.Z);
        }
        // Стоп-сигнал спойлера учитывается отдельно от двух задних блоков.
        Brake.Check(0.,104.52);
        assert(Near(Stop.Low,-12.73) && Near(Stop.High,12.73));
        assert(Defects==0);
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==2);
    Model Car;
    for (int Panel=0;Panel<15;++Panel)
    {
        const auto File=std::filesystem::path(argv[1])/("torp_"+std::to_string(Panel)+".p35");
        std::ifstream In(File,std::ios::binary);
        assert(In);
        std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
        std::vector<FSection> Parts;
        assert(!Parse(Bytes,Parts));
        for (const auto& Part:Parts) Car.Section(Panel,Part);
    }
    Car.Check();
}
