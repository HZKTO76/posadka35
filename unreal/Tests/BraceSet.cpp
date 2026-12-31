// №56. Рольставня, удержание, помощь и ручной подъём.
#include "../Source/Posadka35/PosadkaBraceSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaBrace;
namespace Set=X::Set;
struct Extent {double X0,X1,Y0,Y1,Z0,Z1;};
Extent Bounds[Set::Count];

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name,int Index)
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
    Bounds[Index]={X0,X1,Y0,Y1,Z0,Z1};
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}
// Нижняя рейка с тремя ручками. Внешний радиус и просвет пальцам.
void CheckGrip(const Mesh& M,double X,double Y)
{
    int Near=0,Far=0;
    for (const auto& V:M.Vertices)
    {
        const auto [A,B,C]=V.Position;
        if (std::abs(std::hypot(A-X,C+1.)-1.45)>.00001) continue;
        if (std::abs(B-Y+9.57)<.001) ++Near;
        if (std::abs(B-Y-9.57)<.001) ++Far;
    }
    assert(Near>=20 && Far>=20);
}

void Play(int Plan,int Hz,const Mesh& Arm)
{
    X::Take V;
    V.Cut(X::Phase::Fall);
    V.Buddy=Plan==2;
    int Parts=0,Frames=0;
    double Lowest=228.,Top=0.;
    for (int I=0;I<=10*Hz;++I)
    {
        const double H=V.Height();
        assert(H>=46.-1.e-6 && H<=228.);
        Lowest=std::min(Lowest,H);
        const auto Rail=Set::Place(V,3);
        assert(Rail.Z==H && Rail.X==0. && Rail.Y==0.);
        double Z=H+7.5;
        int N=0;
        for (int J=4;J<=13;++J)
        {
            const auto P=Set::Place(V,J);
            const auto E=Bounds[J];
            assert(P.Z+E.Z1<294. && P.Z+E.Z0>0.);
            if (!Set::Visible(V,J)) continue;
            ++N;
            assert(std::abs(P.Z+E.Z0-Z)<.0001);
            Z+=24.;
            Top=std::max(Top,P.Z+E.Z1);
        }
        assert(Z>=249.);
        Parts=std::max(N,Parts);
        if (Set::Visible(V,14))
        {
            ++Frames;
            assert(Plan==2);
            const auto P=Set::Place(V,14);
            assert(P.Z+Bounds[14].Z0>0. && P.X+Bounds[14].X0>41.);
            if (V.Now==X::Phase::Fall)
            {
                double Distance=1.e4;
                for (const auto& Q:Arm.Vertices)
                {
                    const auto [A,B,C]=Q.Position;
                    if (std::abs(P.Y+B+57.)<=9.57)
                        Distance=std::min(Distance,std::hypot(P.X+A-46.,P.Z+C-H+1.));
                }
                if (Distance<1.42) std::fprintf(stderr,"Hand %.3f: %.3f\\n",V.T,Distance);
                assert(Distance>1.42);
                if (V.T>2.83) assert(Distance<1.52);
            }
            if (V.Now!=X::Phase::Fall || V.T>2.83)
                assert(P.X==46. && P.Y==-57. && P.Z==H-1.);
        }
        V.Advance(1./Hz,0,Plan==1 && I==Hz,true);
    }
    assert(V.Now==X::Phase::Choose);
    assert(Frames==(Plan==2 ? Hz*79/10:0));
    assert(std::abs(Lowest-(Plan==1 ? 185.:Plan==2 ? 170.:46.))<1.e-5);
    assert(V.Height()==(Plan==2 ? 170.:185.));
    assert(Parts==(Plan==1 ? 3:Plan==2 ? 4:9));
    std::printf("%d,%d,%.3f,%.3f,%d,%.3f,%d\n",Plan,Hz,Lowest,V.Height(),Parts,Top,Frames);
}
}
int main()
{
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_rough,max_metal");
    for (int I=0;I<Set::Count;++I)
    {
        const auto M=Set::Piece(I);
        Check(M,std::to_string(I).c_str(),I);
        if (I==3)
        {
            CheckGrip(M,28.,71.);CheckGrip(M,28.,111.);CheckGrip(M,46.,-57.);
        }
        if (I>=4 && I<14)
        {
            const auto E=Bounds[I];
            assert(E.X0>35.5 && E.X1<38.5 && E.Y0<-120. && E.Y1>160.);
            assert(std::abs(E.Z1-28.576)<.0001);
        }
    }
    assert(Bounds[2].Z1<=294. && Bounds[3].Z0>-3.);
    assert(Set::Piece(-1).Vertices.empty() && Set::Piece(Set::Count).Vertices.empty());
    std::puts("plan,hz,lowest,final,slat_groups,highest,helper_frames");
    const auto Arm=Set::Piece(14);
    for (int I=1;I<=3;++I) for (int Hz:{30,60,120}) Play(I,Hz,Arm);
}
