// №65. Геометрия UE в сантиметрах до загрузки в движок. Проверяем и съёмные детали.
#include "../Source/Posadka35/PosadkaHeirSet.h"
#include "../Source/Posadka35/PosadkaHeirStage.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
        X0=std::min(X0,double(X));X1=std::max(X1,double(X));
        Y0=std::min(Y0,double(Y));Y1=std::max(Y1,double(Y));
        Z0=std::min(Z0,double(Z));Z1=std::max(Z1,double(Z));
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),N=Cross(Minus(At(M,I+1),A),Minus(At(M,I+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            D+=Dot(N,{X,Y,Z});
        }
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);

    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Отношение дистанции первого пересечения к длине отрезка, с обеих сторон.
double First(const Mesh& M,Point Eye,Point Target)
{
    const auto Ray=Minus(Target,Eye);
    double Best=1.e4;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto To=Minus(Eye,A),P=Cross(Ray,V),Q=Cross(To,U);
        const double Det=Dot(U,P);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(To,P)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::min(Best,D);
    }
    return Best;
}

namespace X=PosadkaHeir;
Point Convert(X::Site P){return {P.X,P.Y,P.Z};}
using Set=std::array<Mesh,X::Total>;

void Bank(const Set& M)
{
    namespace D=X::Set::Detail;
    // Контрольные величины из Tests/HeirRoad.py, city_65 и heir-stops.csv.
    const double C=std::cos(X::DeckAngle),S=std::sin(X::DeckAngle);
    assert(X::Meet.X==-1064. && X::Meet.Y==-399.);
    assert(std::abs(X::WaterZ/100.+.560576+2.)<1.e-6);
    assert(std::abs(C*D::PitchX-295.)<.01 && std::abs(S*D::PitchX-65.8)<.01);
    assert(std::abs(D::Ground(-X::Bank*C,X::Bank*S)-X::WaterZ)<.001);
    assert(std::abs(C*X::Roma.X-S*X::Roma.Y-50.)<.01 && std::abs(S*X::Roma.X+C*X::Roma.Y)<.01);
    for (auto Q:{X::Writer,X::Mate,X::Roma})
    {
        const Point Ground{Q.X,Q.Y,0.};
        assert(std::abs(First(M[X::Land],{Q.X,Q.Y,181.},Ground)-1.)<.00001);
        assert(First(M[X::Walkway],{Q.X,Q.Y,181.},Ground)>1.);
    }
    for (int J=0;J<24;++J)
    {
        const double A=D::JointX+(J-19.5)*D::PitchX,Y=D::Edge-150.;
        const Point Target{A,Y,D::Top[J]};
        assert(std::abs(First(M[X::Walkway],{A,Y,291.},Target)-1.)<.00001);
    }
    // От Царёва и Утюга видна рука с диктофоном. По обратной оси
    // лицо не перекрыто косынкой, стойкой или подвесным светильником.
    for (auto Q:{X::Writer,X::Mate})
    {
        const Point Eye{Q.X+11.,Q.Y,161.};
        for (auto Item:{X::Walkway,X::Post,X::Trees})
        {
            assert(First(M[Item],Eye,Convert(X::Roma))>1.);
            assert(First(M[Item],Eye,Convert(X::Device({},{0.,0.,7.})))>1.);
        }
    }
}

void Controls(const Set& M)
{
    X::Take V;
    V.Now=X::Phase::Play;
    // Рома поворачивает корпус вместе с рукой. Даже при граничных
    // нажатиях линейка остаётся в окне дисплея, палец не перекрывает её.
    for (double Lock:{2.17,2.4,2.63})
    {
        V.Lock=Lock;
        for (int I=0;I<=24;++I)
        {
            V.T=I*.2;V.Clock=V.T+8.;V.Hit=V.T>=V.Lock;
            const auto C=X::Camera(V);
            const auto Eye=Convert(C.Eye);
            const auto P=Minus(Eye,Convert(X::Place(V,X::Thumb)));
            const double A=X::Pitch(V,X::Thumb)*Pi/180.;
            const Point Local{-P.X*std::cos(A)+P.Z*std::sin(A),-P.Y,P.X*std::sin(A)+P.Z*std::cos(A)};
            assert(X::Seek(V)>=0. && X::Seek(V)<=1.);
            const double D=1.22*(1.-X::Stroke(V));
            for (double Y:{-1.39,0.,1.39}) for (double Z:{7.02,8.38})
                assert(First(M[X::Thumb],Local,{-.978+D,Y,Z})>1.);
        }
        V.T=.65;V.Hit=false;
        const double Seek=X::Seek(V);
        V.T=4.25;V.Hit=true;
        assert(std::abs(Seek-X::Seek(V))<1.e-6);
    }
    // Ближайшая к клавише перемотки точка подушечки на ходе нажатия.
    double Near=1.;
    for (const auto& Vertex:M[X::Thumb].Vertices)
    {
        const auto [X0,Y0,Z0]=Vertex.Position;
        if (std::abs(Z0-3.97)>.32 || std::abs(Y0+.925)>.41) continue;
        Near=std::min(Near,-.997-X0);
    }
    assert(Near>=0. && Near<.1);
}
}

int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    constexpr const char* Names[]={"land","walkway","current","horizon","trees","post","recorder",
        "thumb","cursor","rewind","phone","incoming","sound","keep","match"};
    static_assert(std::size(Names)==X::Total);
    Set M;
    std::size_t Bytes=0;
    for (int I=0;I<X::Total;++I)
    {
        M[I]=X::Set::Piece({},I);
        Bytes+=Check(M[I],Names[I]);
    }
    assert(Bytes<=12*1024*1024);
    Bank(M);
    Controls(M);
}
