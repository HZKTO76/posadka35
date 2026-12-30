// №39. Проверки рабочей поверхности, окна и границ «Речного дома».
#include "../Source/Posadka35/PosadkaAppraisalSet.h"
#include "../Source/Posadka35/PosadkaAppraisalStage.h"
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

void Clear(Point A,Point B,Point C)
{
    const auto X0=std::min({A.X,B.X,C.X}),X1=std::max({A.X,B.X,C.X});
    const auto Y0=std::min({A.Y,B.Y,C.Y}),Y1=std::max({A.Y,B.Y,C.Y});
    const auto Z0=std::min({A.Z,B.Z,C.Z}),Z1=std::max({A.Z,B.Z,C.Z});
    if (Z1>100. && Z0<230. && Y0<=66. && Y1>=-66.) assert(X0>49. || X1<-345.);
    if (Z1>0. && Z0<240. && X0<-23. && X1>=-345.) assert(Y1<-250. || Y0>250.);
}

void Check(const Mesh& M)
{
    constexpr auto Name="appraisal";
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.,GroundArea=0.;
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
    int Invalid=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),B=At(M,I+1),C=At(M,I+2);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        if (A.Z==0. && B.Z==0. && C.Z==0. && N.Z<0.) GroundArea-=.5*N.Z;
        Clear(A,B,C);
        double Total=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Total+=Dot(N,{X,Y,Z});
        }
        if (Total>=0. || Dot(N,N)<1.e-15)
        {
            if (++Invalid<=9)
                std::fprintf(stderr,"%s at %.3f %.3f %.3f, triangle %zu, dot %.6g, area^2 %.9g\n",
                             Name,A.X,A.Y,A.Z,I/3,Total,Dot(N,N));
        }
    }
    if (Invalid) std::fprintf(stderr,"%s invalid triangles %d\n",Name,Invalid);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                Name,M.Vertices.size(),M.Indices.size()/3,M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index),
                X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    std::fflush(stdout);
    assert(!Invalid && Metal>.78 && Rough>.54);
    assert(M.Indices.size()<=3*150000 && M.Vertices.size()<=110000);
    assert(X0<=-445. && X1>=63. && Y0<=-336. && Y1>=336. && Z0==0. && Z1>=292.);
    assert(std::abs(GroundArea-508.*672.)<.001);
}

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

void View(const Mesh& M)
{
    for (double X:{-23.,-9.,15.,36.,49.}) for (double Y:{-66.,-5.,0.,35.,66.})
        assert(std::abs(First(M,{X,Y,201.},{X,Y,100.})-1.)<1.e-5);
    for (double S:{-1.,1.})
    {
        assert(std::abs(First(M,{-46.,36.*S,203.},{-46.,36.*S,0.})-1.)<1.e-6);
        for (double X:{-340.,-99.,-46.,0.})
            assert(std::abs(First(M,{X,36.*S,153.},{51.,0.,150.})-1.)<1.e-5);
    }
    // Прозвонить отдельно рифлёное стекло, приёмную щель и лампу.
    const Point Front{-115.,0.,148.};
    const auto Glow=First(M,{6.,83.,107.},{6.,83.,131.});
    assert(std::abs(Glow-1.)<1.e-5);
    for (double S:{-1.,1.})
    {
        const auto Window=First(M,Front,{59.,31.*S,165.});
        assert(Window>.997 && Window<1.001);
    }
    const auto Slide=First(M,Front,{51.8,0.,111.});
    assert(std::abs(Slide-1.)<1.e-5);
    // Проверяем все постановочные камеры. Цели съёмки, включая
    // заднюю стену, видны через декорацию до добавления актёров.
    namespace X=PosadkaAppraisal;
    unsigned Cuts=0;
    for (int Phase=int(X::Phase::Shop);Phase<=int(X::Phase::Review);++Phase)
    for (int Pick:{1,2,3}) for (double T:{0.,1.59,3.})
    {
        X::Take V;
        V.Now=X::Phase(Phase);V.Pick=Pick;V.T=T;
        const auto C=X::Camera(V);
        assert(C.Cut>=144 && C.Cut<=162);
        const unsigned Bit=1u<<(C.Cut-144);
        if ((Cuts&Bit) && (T<3. || Pick>1)) continue;
        Cuts|=Bit;
        const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z},Target{C.Target.X,C.Target.Y,C.Target.Z};
        assert(First(M,Eye,Target)>.999);
        if (C.Cut==151 || C.Cut==158)
            assert(std::abs(First(M,Eye,{51.,0.,150.})-1.)<1.e-5);
        const auto F=Unit(Minus(Target,Eye)),R=Unit(Cross({0.,0.,1.},F)),U=Cross(F,R);
        const double W=std::tan(C.Fov*Pi/360.);
        for (double Offset:{-W,0.,W}) for (double H:{-W/2.39,0.,W/2.39})
        {
            const auto D=Plus(F,Plus(Scale(R,Offset),Scale(U,H)));
            const double Dist=1000.*First(M,Eye,Plus(Eye,Scale(D,1000.)));
            assert(Dist>10. && Dist<1000.);
        }
    }
    assert(Cuts==0x7ffffu);
}
}

int main()
{
    const auto S=PosadkaAppraisal::Set::Stage();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    Check(S);
    View(S);
}
