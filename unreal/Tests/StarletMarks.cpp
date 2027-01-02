// №24. Сверка положения обеих надписей «35» на настоящих секциях MI_1.
#include "StarletCast.h"
#include <numbers>

namespace S=PosadkaStarlet;
namespace fs=std::filesystem;

static void Check(int Item,const fs::path& Out)
{
    S::Night N;
    N.Number=24;N.Seen=3;N.First=Item;N.Cut(S::Step::Decide);
    N.Advance(1./60.,{0,true});
    const bool Bird=Item==1;
    const auto Part=Bird ? S::Bird:S::Drive;
    assert(N.Now==S::Step::Compare && N.Item==Item && S::Visible(N,Part));
    const auto Base=S::Position(N,Part);
    const auto Shot=S::Camera(N);
    assert(Shot.Cut==17+Item && Shot.Fov>=10.);
    const auto Mesh=Bird ? S::Find::Statuette():S::Find::Disk();
    constexpr double Rad=std::numbers::pi/180.;
    const double C=std::cos(Base.Yaw*Rad),D=std::sin(Base.Yaw*Rad);
    const double A=std::cos(Base.Pitch*Rad),B=std::sin(Base.Pitch*Rad);
    const auto Eye=Shot.Eye,T=Shot.Target;
    const double Depth=std::hypot(T.X-Eye.X,T.Y-Eye.Y,T.Z-Eye.Z);
    const double Scale=2.*std::tan(Shot.Fov*.5*Rad);
    const double Up=(Eye.Z-T.Z)/Depth,Forward=std::hypot(T.X-Eye.X,T.Y-Eye.Y)/Depth;
    assert(std::abs((T.X-Eye.X)*D-(T.Y-Eye.Y)*C)<1.e-5);
    double L=1.,R=-1.,Bottom=1.,Top=-1.;
    int Count=0;
    // Обе части перекладины пятёрки видны, между ними нет перемычки.
    bool Before=false,After=false;
    const auto Project=[&](const auto& V)
    {
        const auto [X,Y,Z]=V.Position;
        const double H=Bird ? .85:.502;
        const double Vt=(Z-(Bird ? 1.23:8.31))/H;
        const double Ut=(Y-(Bird ? 0.:-1.79))/H;
        if (std::abs(X-(Bird ? -4.69:-.491))>.012 || std::abs(Vt-.435)>.065) return 0;
        const double Offset=Ut-.61*(Vt-.435)-.4225;
        if (std::abs(Offset)>.12) return 0;
        assert(std::abs(Offset)>.035);
        return Offset<0. ? 1:2;
    };
    for (std::size_t I=0;I<Mesh.Indices.size();I+=3)
    {
        int Sides=0;
        for (int J=0;J<3;++J) Sides|=Project(Mesh.Vertices[Mesh.Indices[I+J]]);
        assert(Sides!=3);
        Before|=Sides==1;After|=Sides==2;
    }
    assert(Before && After);
    for (const auto& V:Mesh.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        // Только выступающие штрихи цифр. Не включаем фон таблички, крепёж и «500».
        if (Bird ? (X> -4.692 || std::abs(Y)>.69 || std::abs(Z-1.23)>.47):
                   (X> -.492 || std::abs(Y+1.79)>.39 || std::abs(Z-8.31)>.28)) continue;
        const double Along=A*X-B*Z;
        const double Xw=Base.P.X+C*Along-D*Y-Eye.X,Yw=Base.P.Y+D*Along+C*Y-Eye.Y;
        const double Zw=Base.P.Z+B*X+A*Z-Eye.Z,Horiz=C*Xw+D*Yw;
        const double Dist=Forward*Horiz-Up*Zw;
        assert(Dist>10.);
        const double U=(-D*Xw+C*Yw)/(Scale*Dist),W=(Up*Horiz+Forward*Zw)/(Scale*Dist);
        L=std::min(L,U);R=std::max(R,U);Bottom=std::min(Bottom,W);Top=std::max(Top,W);
        ++Count;
    }
    const auto Name=Bird ? "statue":"disk";
    std::printf("%s strokes=%d center=(%.4f,%.4f) width=%.4f height=%.4f fov=%.3f\n",
        Name,Count,(L+R)/2.,(Top+Bottom)/2.,R-L,Top-Bottom,Shot.Fov);
    std::fflush(stdout);
    assert(Count>100 && std::abs(L+R)<.01 && R-L>.21 && R-L<.24);
    assert(std::abs(Top+Bottom)<.008 && Top-Bottom>.15 && Top-Bottom<.17);
    if (!Out.empty())
    {
        fs::create_directories(Out);
        StarletReview::Prop(Mesh,Out/(std::string(Name)+".p35"));
        std::ofstream F(Out/(std::string(Name)+".txt"));
        F.precision(12);
        for (double V:{Eye.X,Eye.Y,Eye.Z,T.X,T.Y,T.Z,Shot.Fov,
                       Base.P.X,Base.P.Y,Base.P.Z,Base.Yaw,Base.Pitch}) F<<V<<' ';
        F<<'\n';F.close();assert(F);
    }
}

int main(int Argc,char** Argv)
{
    for (int I:{1,2}) Check(I,Argc>1 ? Argv[1]:"");
}
