// Запускается через Tests/check_cut_budget.sh. Старое пространство имён
// для прямого сравнения создаётся во временном каталоге стенда.
#include "CutStock.h"
#include "CutBefore.h"
#include <bit>
#include <iostream>
#include <limits>

using namespace CutTest;

namespace
{
namespace Old=PosadkaTyres::Before;
using Q=PosadkaDamage::Point;
int Cases=0,Success=0;
std::size_t Vertices=0;
void Equal(bool Same,const char* Field)
{
    if (!Same) throw std::runtime_error(Field);
}
bool Same(double X,double Y)
{
    return std::bit_cast<std::uint64_t>(X)==std::bit_cast<std::uint64_t>(Y);
}
bool Same(Q A,Q B)
{
    return Same(A.X,B.X) && Same(A.Y,B.Y) && Same(A.Z,B.Z);
}
void Check(const Cut::Mesh& Input,double Side,double Flange,double Angle,double Amount,bool Stock,bool Print=false)
{
    Old::Mesh O;
    O.Nodes.reserve(Input.Nodes.size()+11000);
    O.Indices=Input.Indices;
    Cut::Mesh N;
    N.Nodes.reserve(Input.Nodes.size()+Cut::ExtraNodes);
    N.Nodes.assign(Input.Nodes.begin(),Input.Nodes.end());
    N.Indices=Input.Indices;
    for (const auto& V:Input.Nodes) O.Nodes.push_back({V.P,V.N,V.T,V.U,V.V,V.Sign,V.Color});
    const bool A=Old::Open(O,Side,Flange,Angle,Amount,Stock,Print);
    const bool B=Cut::Open(N,Side,Flange,Angle,Amount,Stock,Print);
    Equal(A==B,"status");
    Equal(N.Indices==O.Indices,"indices");
    Equal(N.Nodes.size()==O.Nodes.size(),"count");
    if (!A) Equal(N.Indices==Input.Indices && N.Nodes.size()==Input.Nodes.size(),"inactive");
    for (std::size_t I=0;I<N.Nodes.size();++I)
    {
        const auto& U=O.Nodes[I];
        const auto& V=N.Nodes[I];
        Equal(Same(U.P,V.P),"P"); Equal(Same(U.N,V.N),"N"); Equal(Same(U.T,V.T),"T");
        Equal(Same(U.U,V.U) && Same(U.V,V.V),"UV");
        Equal(Same(U.Sign,V.Sign) && U.Color==V.Color,"sign or color");
        if (!A)
        {
            const auto& W=Input.Nodes[I];
            Equal(Same(W.P,V.P) && Same(W.N,V.N) && Same(W.T,V.T) && Same(W.U,V.U) &&
                  Same(W.V,V.V) && Same(W.Sign,V.Sign) && W.Color==V.Color,"inactive vertex");
        }
    }
    Vertices+=N.Nodes.size();++Cases;Success+=int(A);
}
void Synthetic()
{
    std::size_t Samples=0,Zero=0;
    for (double Side:{-1.,1.})
    for (double F:{19.,20.5,22.1,24.})
    for (double A:{0.,1.2,-std::numbers::pi/2})
    for (double D:{0.,std::numeric_limits<double>::min(),1.e-9,.0002,.01,.37,.71,1.})
    {
        Old::Slit P(Side,F,A,D,true,false);
        Cut::Slit R(Side,F,A,D,true,false);
        for (double X:{0.,R.Half,std::nextafter(R.Half,0.),std::nextafter(R.Half,3.),R.Half+.00001,
                       R.Half+.15,R.Half+.25,R.Half+.251})
        for (double Dir:{-1.,1.})
        for (double Y:{4.9999,5.,5.00001,6.,7.2})
        for (int I=-60;I<=60;++I)
        {
            const double Z=I*(R.Wide+.6)/60.;
            const double U=P.Lift({0u,X*Dir,Z,Y}),V=R.Lift({0u,X*Dir,Z,Y});
            Equal(U==V,"Lift");
            if (X>=R.Half) Equal(U==0.,"Half");
            Zero+=std::size_t(!Same(U,V));++Samples;
        }
        Cut::Mesh M;
        constexpr unsigned W=16;
        for (unsigned I=0;I<=W;++I)
        for (unsigned J=0;J<=W;++J)
        {
            const double X=(int(I)-8)*.31,Z=(int(J)-8)*.26;
            Cut::Vertex V;
            V.P=R.Radial*(R.Centre+X)+R.Along*(Z-.52*X)+Q{0.,Side*(7.2+.06*Z),0.};
            V.N={0.,Side,0.};V.T=R.Along;V.Sign=-Side;V.U=I*.0625;V.V=J*.0625;V.Color={5,3,4,255};
            M.Nodes.push_back(V);
            if (I && J)
            {
                const unsigned K=I*(W+1)+J;
                M.Indices.insert(M.Indices.end(),{K-W-2,K-W-1,K,K-W-2,K,K-1});
            }
        }
        Check(M,Side,F,A,D,true);
        Check(M,Side,F,A,D,false);
        Check(M,Side,F,A,D,false,true);
    }
    std::cout<<"Lift numeric "<<Samples<<" differences 0, signed zeros "<<Zero<<'\n';
}
}
int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    for (const auto& P:fs::directory_iterator(Argv[1]))
    {
        if (P.path().extension()!=".p35") continue;
        const Tyre T(P.path());
        const double Side=P.path().stem().string().ends_with("r") ? 1. : -1.;
        for (int I=-12;I<12;++I) Check(T.Data,Side,T.Flange,I*std::numbers::pi/12.,1.,true);
        Check(T.Data,Side,T.Flange,.70,.37,true);
        Check(T.Data,Side,T.Flange,-1.57,.71,true);
    }
    Equal(Cases==416 && Success==416,"coverage");
    std::cout<<"stock "<<Cases<<" equal vertices "<<Vertices<<'\n';
    Cases=Success=0;Vertices=0;
    Synthetic();
    std::cout<<"synthetic "<<Cases<<" active "<<Success<<" equal vertices "<<Vertices<<'\n';
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
