#include "ReelReview.h"
// №80. Проверка сеток и точек контакта двух героев на исходных P35H.
#include "../Source/Posadka35/PosadkaReelCraft.h"
#include "../Source/Posadka35/PosadkaReelStage.h"
#include "StarletCast.h"
#include <cassert>
#include <cstdio>
#include <vector>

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
        if (!std::isfinite(X+Y+Z+A+B+C) || std::abs(A*A+B*B+C*C-1.)>=1.e-4) std::fprintf(stderr,"bad %s xyz(%g %g %g) n(%g %g %g)\n",Name,X,Y,Z,A,B,C);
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
        if (!(D<0. && Dot(N,N)>1.e-15)) std::fprintf(stderr,"bad %s xyz(%g %g %g) d(%g) area(%g)\n",Name,A.X,A.Y,A.Z,D,Dot(N,N));
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);

    std::fprintf(stderr,"%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Границы кадра 2.39:1 в долях половины ширины и высоты.
double Frame(const PosadkaFirst::Shot& C,Point P)
{
    const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z};
    const auto Forward=Unit(Minus({C.Target.X,C.Target.Y,C.Target.Z},Eye));
    const auto Right=Unit({-Forward.Y,Forward.X,0.});
    const auto Up=Cross(Forward,Right);
    const auto D=Minus(P,Eye);
    const double Depth=Dot(D,Forward);
    assert(Depth>10.);
    return std::max(std::abs(Dot(D,Right)),2.39*std::abs(Dot(D,Up)))/(Depth*std::tan(C.Fov*Pi/360.));
}


namespace X=PosadkaReel;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

struct Span
{
    double Low=1.e4,High=-1.e4;
    void Probe(double Value)
    {
        assert(std::isfinite(Value));
        Low=std::min(Low,Value);
        High=std::max(High,Value);
    }
    bool Within(double Min,double Max) const{return Low<=High && Low>=Min && High<=Max;}
};

Point World(const PosadkaFirst::Mark& A,Vec V)
{
    const auto H=V.UE(100);
    const double Z=A.Yaw*Pi/180.;
    return {A.X+H.X*std::cos(Z)-H.Y*std::sin(Z),A.Y+H.X*std::sin(Z)+H.Y*std::cos(Z),A.Z+H.Z};
}

double Angle(Vec A,Vec B)
{
    return std::acos(std::clamp(double(A.Unit().Dot(B.Unit())),-1.,1.))*180./Pi;
}

// Поперечные сечения корпуса вдоль его собственной оси X. В таблице
// хранятся индексы кандидатов, точка пересечения вычисляется на самом
// треугольнике. Учитываются наклейки, кнопки и выступ объектива.
struct Profile
{
    struct Facet{Point P,U,V;double Det;};
    std::vector<Facet> Faces;
    std::array<std::vector<std::size_t>,64*32> Grid;
    static int Row(double Y){return std::clamp(int((Y+8.)*4.),0,63);}
    static int Col(double Z){return std::clamp(int((Z+4.)*4.),0,31);}
    explicit Profile(int Prop)
    {
        const auto M=X::Part({},Prop);
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto P=At(M,I),B=At(M,I+1),C=At(M,I+2);
            const auto U=Minus(B,P),V=Minus(C,P);
            const double Det=U.Y*V.Z-U.Z*V.Y;
            if (std::abs(Det)<1.e-9) continue;
            const auto Ix=Faces.size();
            Faces.push_back({P,U,V,Det});
            const auto [Y0,Y1]=std::minmax({P.Y,B.Y,C.Y});
            const auto [Z0,Z1]=std::minmax({P.Z,B.Z,C.Z});
            for (int Y=Row(Y0);Y<=Row(Y1);++Y)
                for (int Z=Col(Z0);Z<=Col(Z1);++Z) Grid[Y*32+Z].push_back(Ix);
        }
    }
    double Distance(double LocalX,double Y,double Z) const
    {
        if (std::abs(LocalX)>2. || std::abs(Y)>=8. || std::abs(Z)>=4.) return 1.e4;
        double Best=1.e4;
        for (const auto I:Grid[Row(Y)*32+Col(Z)])
        {
            const auto& [P,U,V,Det]=Faces[I];
            const double A=((Y-P.Y)*V.Z-(Z-P.Z)*V.Y)/Det;
            const double B=((Z-P.Z)*U.Y-(Y-P.Y)*U.Z)/Det;
            if (A<0. || B<0. || A+B>1.) continue;
            const double Hit=P.X+A*U.X+B*V.X;
            Best=std::min(Best,LocalX>0. ? LocalX-Hit:Hit-LocalX);
        }
        return Best;
    }
};

struct Fingers
{
    std::vector<PosadkaRig::Vertex> Rest;
    Fingers(const PosadkaRig::Model& Model,float Sign)
    {
        for (const auto& P:Model.Parts[PosadkaRig::Body].Rest)
            if (P.P.Y<.837f && P.P.Y>.56f && Sign*P.P.X>.08f)
                Rest.push_back(P);
        assert(!Rest.empty());
    }
    double Gap(const X::Take& V,const float* Bones,bool Friend,int Prop) const
    {
        const auto A=X::Where(V,Friend);
        const auto P=X::Place(V,Prop);
        const double D=X::Pitch(V,Prop)*Pi/180.,S=std::sin(D),C=std::cos(D);
        static const Profile Cell(X::Phone),Drive(X::Drive);
        double Best=1.e4;
        for (const auto& J:Rest)
        {
            const auto U=World(A,PosadkaRig::Bone(Bones,J).Point(J.P));
            const auto R=Minus(U,{P.X,P.Y,P.Z});
            const double X0=C*R.X+S*R.Z,Y=R.Y,Z=-S*R.X+C*R.Z;
            if (Prop==X::Tray)
            {
                // Радиус стальной трубки 2,7 мм, концы загнуты к лотку.
                const auto H=std::hypot(X0-9.41,Y-std::clamp(Y,-2.14,2.14),Z-.83);
                Best=std::min(Best,H-.27);
            }
            else Best=std::min(Best,(Prop==X::Phone ? Cell:Drive).Distance(X0,Y,Z));
        }
        return Best;
    }
};
void RigChecks(const StarletReview::Cast& R)
{
    const Fingers Skin[2][2]={{{R.Writer,-1.f},{R.Writer,1.f}},{{R.Pilot,-1.f},{R.Pilot,1.f}}};
    std::puts("hz,plan,frames,eyes_limit,ticket_limit,drive_limit,screen_limit,elbow_flex_min,elbow_flex_max,wrist_max,press_wrist_max,handle_min_mm,handle_max_mm,phone_min_mm,phone_max_mm,drive_min_mm,drive_max_mm,probes");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=ReelReview::Plans;++Plan)
    {
        auto N=ReelReview::Start(Plan);
        Span Eye,Elbow,Wrist,Press,Grip,Disk,Button,Ticket,Drive,Screen;
        int Probes=0;
        unsigned Seen=0;
        for (int I=0;I<Hz*ReelReview::Length;++I)
        {
            const auto& V=N.Reel;
            const auto Cam=X::Camera(V);
            const int Cut=Cam.Cut-731;
            assert(Cut>=0 && Cut<17);
            Seen|=1u<<Cut;
            if (Cam.Cut==733)
            {
                const auto P=X::Place(V,X::Ticket);
                for (double X0:{V.Stub ? -7.:-4.39,7.}) for (double Y:{-3.,3.}) for (double Z:{-.03,.10})
                    Ticket.Probe(Frame(Cam,{P.X+X0,P.Y+Y,P.Z+Z}));
            }
            if (Cam.Cut==736)
            {
                const auto P=X::Place(V,X::Drive);
                const double A=X::Pitch(V,X::Drive)*Pi/180.;
                for (double X0:{-.501,.491}) for (double Y:{-5.,5.}) for (double Z:{-3.493,3.493})
                    Drive.Probe(Frame(Cam,{P.X+X0*std::cos(A)-Z*std::sin(A),P.Y+Y,P.Z+X0*std::sin(A)+Z*std::cos(A)}));
            }
            if (Cam.Cut>=739 && Cam.Cut<=742)
            {
                for (double Y:{-275.,275.}) for (double Z:{82.5,307.5})
                    Screen.Probe(Frame(Cam,{444.24,Y,Z}));
            }
            for (bool Friend:{false,true})
            {
                const auto& Rig=Friend ? R.Pilot:R.Writer;
                const auto Mark=X::Where(V,Friend);
                const auto Cue=X::Face(V,Friend);
                StarletReview::Bones B{};
                const float Lids=Cue.Lids(X::Pose(V,Friend,R.Gait,Rig,B.data()));
                assert(Lids>=0.f && Lids<=1.f && Cue.Jaw>=0.f && Cue.Jaw<=1.f);
                for (float F:B) assert(std::isfinite(F));
                if (Cue.Jaw>.01f) assert(X::Speaking(V,Friend));
                assert(Cue.Smile==0.f && Cue.Downturn>=0.f && Cue.Downturn<=1.f);
                const int K=Cam.Cut;
                if (K==735 || K==737 || K==746 || (Friend && (K==732 || K==743 || (K==745 && X::Upstairs(V)))) ||
                    (!Friend && (K==738 || K==744)))
                    for (const auto P:Rig.Centers)
                        Eye.Probe(Frame(Cam,World(Mark,Get(B.data(),4).Point(P))));
                for (int J=0;J<2;++J)
                {
                    const int Arm=J ? 5:9;
                    const float Side=J ? .1803f:-.1803f;
                    const auto Q=Get(B.data(),2).Point({Side,1.383f,-.005f});
                    const auto E=Get(B.data(),Arm+1).Point({Side,1.093f,-.005f});
                    const auto W=Get(B.data(),Arm+2).Point({Side,.838f,-.005f});
                    const auto H=Get(B.data(),Arm+2).Point({Side,.723f,-.005f});
                    const auto Upper=E+Q*(-1),Lower=W+E*(-1);
                    assert(std::abs(Upper.Size2()-.29f*.29f)<.0001f && std::abs(Lower.Size2()-.255f*.255f)<.0001f);
                    Elbow.Probe(Angle(Upper,Lower));
                    const double Deflection=Angle(H+W*(-1),Lower);
                    Wrist.Probe(Deflection);
                    const bool Pull=!Friend && !J && V.Now==X::Phase::Search && V.T>.99 && V.T<1.81;
                    if (Pull) Press.Probe(Deflection);
                    const auto& Hand=Skin[Friend][J];
                    if (!Friend && X::Filming(V))
                    {
                        Grip.Probe(Hand.Gap(V,B.data(),Friend,X::Phone));
                        ++Probes;
                    }
                    if (X::Raised(V) && Friend==(V.Part()==1) && J==int(Friend))
                    {
                        Disk.Probe(Hand.Gap(V,B.data(),Friend,X::Drive));
                        ++Probes;
                    }
                    if (Pull)
                    {
                        Button.Probe(Hand.Gap(V,B.data(),Friend,X::Tray));
                        ++Probes;
                    }
                }
            }
            ReelReview::Next(N,Plan,I*120/Hz,Hz);
        }
        std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n",
            Hz,Plan,Hz*ReelReview::Length,Eye.High,Ticket.High,Drive.High,Screen.High,Elbow.Low,Elbow.High,
            Wrist.High,Press.High,10.*Button.Low,10.*Button.High,10.*Grip.Low,10.*Grip.High,
            10.*Disk.Low,10.*Disk.High,Probes);
        std::fflush(stdout);
        assert(Seen==(1u<<17)-1 && N.Reel.Ready());
        assert(Eye.Within(0.,.86) && Ticket.Within(0.,.8) && Drive.Within(0.,.94) && Screen.Within(0.,.95));
        assert(Elbow.Within(15.,145.) && Wrist.Within(0.,90.) && Press.Within(0.,45.));
        // До 0,2 мм на вдавливание корпуса диска в подушечку пальца.
        // Остальные контакты проверяются без допуска на проникновение.
        assert(Button.Within(0.,.075) && Grip.Within(0.,.05) && Disk.Within(-.02,.05));
        assert(Probes>28*Hz);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=3) return 2;
    std::size_t Bytes=0;
    constexpr const char* Names[]={"hall","chairs","booth","premiere","notice","frame","ticket","stub","tray","envelope","slip","drive","phone"};
    static_assert(std::size(Names)==X::Total);
    std::fputs("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic\n",stderr);
    for (int I=0;I<X::Total;++I) Bytes+=Check(X::Part({},I),Names[I]);
    assert(Bytes<20*1024*1024);
    if (argc==3) RigChecks(StarletReview::Cast(argv[1],argv[2]));
}
