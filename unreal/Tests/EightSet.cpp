// №57. Восемь сигналов, отклик, повторы и привязка к дисплеям.
#include "../Source/Posadka35/PosadkaEightSet.h"
#include <cassert>
#include <cstdio>
#include "EightReview.h"

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaEight;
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
void Lights(const X::Take& V)
{
    int Total=0;
    for (int I=6;I<14;++I) Total+=Set::Visible(V,I);
    assert(Total==V.Total());
    int Cursor=0;
    for (int I=14;I<20;I+=2)
    {
        assert(Set::Visible(V,I)==Set::Visible(V,I+1));
        if (!Set::Visible(V,I)) continue;
        ++Cursor;
        const double J=(I==14 ? Total:V.Last)-3.5;
        assert(std::abs(J)<=3.5);
        if (I==14) assert(V.Focus());
        if (I==16) assert(V.Good && V.Since<.23);
        if (I==18) assert(!V.Good && V.Last>=0);
        assert(std::abs(Set::Place(V,I).Y-J*1.37)<1.e-5);
        assert(std::abs(Set::Place(V,I+1).Y-J*3.23)<1.e-5);
    }
    assert(Cursor<=1);
    if (V.Focus() || V.Broken || V.Since<.22) assert(Cursor==1);
}

void CheckKeys()
{
    for (int I=0;I<8;++I)
    {
        const auto M=Set::Piece(6+I);
        int Found[3]{};
        const double Beat=I-3.5;
        for (const auto& V:M.Vertices)
        {
            const auto [A,B,C]=V.Position;
            if (C<110.f)
            {
                assert(std::abs(B-(-8.+3.23*Beat))<1.3);
                assert(C>103.10f && C<103.2f);
                ++Found[2];
            }
            else
            {
                const bool Friend=A>0.;
                const auto P=Set::Phone(Friend);
                assert(std::abs(B-P.Y-Beat*1.37)<.53);
                const double R=Set::Pitch*std::numbers::pi/180.;
                const double D=std::cos(R)*(A-P.X)+std::sin(R)*(C-P.Z);
                assert(D<-.424 && D>-.451);
                ++Found[int(Friend)];
            }
        }
        assert(Found[0]==Found[1] && Found[1]>0 && Found[2]>0);
    }
}

void Play(int Plan,int Hz)
{
    auto N=EightReview::Start(Plan);
    const auto& V=N.Eight;
    int Serial=0,Good=0,Bad=0;
    for (int Tick=0;Tick<EightReview::Length*120;Tick+=120/Hz)
    {
        EightReview::Next(N,Plan,Tick,Hz);
        Lights(V);
        if (Serial!=V.Serial)
        {
            ++Serial;
            assert(Serial==V.Serial);
            assert(Set::Visible(V,V.Good ? 16:18));
            if (V.Good) ++Good;
            else ++Bad;
        }
    }
    assert(V.Ready() && V.Total()==8);
    assert(Bad==(Plan>=3) && Good==8+Bad*2);
    std::printf("%d,%d,%d,%d,%d,%d\n",Plan,Hz,Serial,Good,Bad,V.Total());
}

void Untimed(int Hz)
{
    X::Take V;
    V.Now=X::Phase::Count;
    V.Misses=2;
    for (int I=0;I<8;++I)
    {
        for (int T=0;T<Hz*2;++T)
        {
            V.Advance(1./Hz,0,false);
            Lights(V);
        }
        assert(V.Total()==I && Set::Visible(V,14));
        V.Advance(1./Hz,0,true);
        assert(V.Total()==I+1 && Set::Visible(V,16));
    }
    assert(V.Now==X::Phase::Reply);
}
}
int main()
{
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_rough,max_metal");
    for (int I=0;I<Set::Count;++I) Check(Set::Piece(I),std::to_string(I).c_str(),I);
    assert(Bounds[2].Z1<294. && Bounds[2].X0>0. && Bounds[2].X1<Set::Utug.X);
    assert(Bounds[3].Z1<103.2 && Bounds[3].Z1>103.1);
    for (int I:{4,5})
    {
        const auto B=Bounds[I];
        assert(B.X0>-1.8 && B.X1<1.8 && B.Z0>-3.7 && B.Z1<3.7);
        assert(std::abs(B.Y1-7.5)<.01 && std::abs(B.Y0+7.5)<.01);
    }
    assert(Set::Piece(-1).Vertices.empty() && Set::Piece(Set::Count).Vertices.empty());
    CheckKeys();
    std::puts("plan,hz,events,hits,misses,lit");
    for (int Hz:{30,60,120})
    {
        for (int I=1;I<=4;++I) Play(I,Hz);
        Untimed(Hz);
    }
}
