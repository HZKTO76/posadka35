// №93. StayPose <PosadkaData> <UtugBake> > stay-pose.csv.
#include "PosadkaStayPose.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaStay;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};

double Distance(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}
struct Space
{
    PosadkaFirst::Mark M;
    double C,S;
    explicit Space(PosadkaFirst::Mark At):M(At),C(std::cos(At.Yaw*Pi/180.)),S(std::sin(At.Yaw*Pi/180.)){}
    Point World(Vec P) const
    {
        return {M.X+100.*(C*P.Z+S*P.X),M.Y+100.*(S*P.Z-C*P.X),M.Z+100.*P.Y};
    }
};
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};

double Degrees(Vec A,Vec B)
{
    return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*180./Pi;
}

// Два стула из PosadkaBog::Room с разным разворотом и глубиной.
// Корпуса раздельно охватывают ножки с сиденьем и спинку.
struct Stool
{
    double X,Y,C,S;
    Stool(double A,double B,double Yaw):X(A),Y(B),C(std::cos(Yaw*Pi/180.)),S(std::sin(Yaw*Pi/180.)){}
    double Gap(Point P) const
    {
        const double U=C*(P.X-X)+S*(P.Y-Y),V=-S*(P.X-X)+C*(P.Y-Y);
        const double Seat=std::max({std::abs(U)-20.3,std::abs(V)-20.75,P.Z-56.8});
        const double Back=std::max({-23.6-U,U+9.5,std::abs(V)-19.5,46.-P.Z,P.Z-82.5});
        return std::min(Seat,Back);
    }
};

struct Report
{
    const PosadkaGait::Library& Gait;
    const PosadkaRig::Model& Rig;
    const Joint* Bind;
    const bool Copy;
    const int Hz;
    Report(const PosadkaGait::Library& G,const PosadkaRig::Model& R,const Joint* J,bool C,int H):
        Gait(G),Rig(R),Bind(J),Copy(C),Hz(H){}
    const Stool Red{-40.,-51.,-7.},Blue{-59.,51.,21.};
    Span BoneError,Motion,JointSpeed,Boot,Slide,Seat,Table,Keys,Phone,Touch,Up,Clear;
    Span LookPhone,LookChair,LookDoor,Blinks,Pitch;
    std::vector<Point> Points;
    Point Previous[25]{},Foot[2]{};
    void Inspect(int Tick)
    {
        const double T=double(Tick)/Hz;
        const Space M(X::Where(T));
        Bones B{};
        const auto Lids=X::Pose(T,Copy,Gait,Rig,B.data());
        const auto F=X::Face(T,Copy);
        Blinks.Add(F.Lids(Lids));
        if (Copy && T<=2.55)
        {
            Bones Before{};
            assert(Lids==X::Pose(T,false,Gait,Rig,Before.data()));
            assert(Before==B && F==X::Face(T,false));
        }
        for (int K=0;K<25;++K)
        {
            const auto A=Get(B.data(),K);
            const auto Axis=PosadkaReunion::Gesture::Axes::Read(A);
            assert(std::abs(Axis.X.Size2()-1.f)<.00003f && std::abs(Axis.Y.Size2()-1.f)<.00003f &&
                std::abs(Axis.Z.Size2()-1.f)<.00003f &&
                PosadkaReunion::Gesture::Cross(Axis.X,Axis.Y).Dot(Axis.Z)>.99997f);
            const auto P=M.World(A.Point(Bind[K].Rest));
            if (K) BoneError.Add(Distance(P,M.World(Get(B.data(),Bind[K].Parent).Point(Bind[K].Rest))));
            if (Tick) JointSpeed.Add(Hz*Distance(P,Previous[K]));
            Previous[K]=P;
            if (K==15 || K==19)
            {
                auto& Aim=Foot[K==19];
                if (!Tick) Aim=P;
                Slide.Add(std::hypot(P.X-Aim.X,P.Y-Aim.Y));
            }
        }
        const auto H=Get(B.data(),4);
        const auto View=H.Rotate(Get(B.data(),25).Rotate({0,0,1}));
        const auto Mid=H.Point((Rig.Centers[0]+Rig.Centers[1])*.5f);
        const auto Look=[&](Vec P){return Degrees(View,PosadkaFirst::Local(M.M,P)+Mid*(-1));};
        if (T>=.5 && T<=4.42)
        {
            const float Shift=X::Quiet::Forward(T);
            LookPhone.Add(Look({-26.f-1.7f*Shift,24.f+5.6f*Shift,91.05f}));
        }
        if (T>=5.81 && T<=7.26) LookChair.Add(Look({-60.f,-50.f,77.f}));
        if (T>=8.88) LookDoor.Add(Degrees(View,{0,0,-1}));
        if (T>=6.31 && T<=7.23) Pitch.Add(std::asin(H.Rotate({0,0,1}).Y)*180./Pi);
        const auto& Body=Rig.Parts[PosadkaRig::Body];
        if (!Tick) Points.resize(Body.Rest.size());
        Span Sole[2];
        Point Tip{0,0,1.e6};
        for (std::size_t I=0;I<Body.Rest.size();++I)
        {
            const auto& R=Body.Rest[I];
            const auto P=M.World(PosadkaRig::Bone(B.data(),R).Point(R.P));
            if (Tick) Motion.Add(Distance(P,Points[I])*Hz);
            Points[I]=P;
            const int K=R.Joint[0];
            if (K==15 || K==16) Sole[0].Add(P.Z);
            if (K==19 || K==20) Sole[1].Add(P.Z);
            if (P.Z<95.) Seat.Add(std::min(Red.Gap(P),Blue.Gap(P)));
            Table.Add(std::max(-34.4-P.X,P.Z-90.));
            Keys.Add(std::max({-31.-P.X,P.X+16.,std::abs(P.Y+1.)-8.,P.Z-94.}));
            Phone.Add(std::max({std::abs(P.X+26.)-4.1,std::abs(P.Y-24.)-8.,P.Z-91.05}));
            if (K==11 || K==12 || K==22 || K==24)
            {
                // У четырёх пальцев в P35H общая фаланга. В исходной
                // сетке между указательным и средним при Y<0,678 м
                // свободна полоса Z=0,020…0,035 м.
                const bool Index=R.P.Y<.678f && R.P.Z>.027f && K==22;
                if (T>=3.9 && T<=4.025 && !Index) assert(P.Z>92.05);
                if (P.Z<Tip.Z) Tip=P;
                if (T>=4.75 && T<=5.15) Clear.Add(-34.-P.X);
            }
        }
        // Контроль всей площади граней. Для края стола проверяем
        // сечение каждого треугольника, на стекле достаточно нижней
        // оценки высоты в коробке, охватывающей телефон с кнопками.
        for (std::size_t I=0;I<Body.Index.size();I+=3)
        {
            const auto A=Points[Body.Index[I]],D=Points[Body.Index[I+1]],C=Points[Body.Index[I+2]];
            const double X1=std::max({A.X,D.X,C.X});
            if (X1< -34.4) continue;
            const double H0=std::min({A.Z,D.Z,C.Z});
            if (H0>94.) continue;
            const auto Edge=[&](Point U,Point V)
            {
                if ((U.X< -34.4)!=(V.X< -34.4))
                    assert(U.Z+(V.Z-U.Z)*(-34.4-U.X)/(V.X-U.X)>90.);
            };
            Edge(A,D);Edge(D,C);Edge(C,A);
            const double Y0=std::min({A.Y,D.Y,C.Y}),Y1=std::max({A.Y,D.Y,C.Y});
            if (X1>=-30.1 && Y0<=32. && Y1>=16.) assert(H0>91.0499);
            if (X1>=-31. && Y0<=7. && Y1>=-9.) assert(H0>94.);
        }
        for (auto FootHeight:Sole) Boot.Add(FootHeight.Lo);
        if (T>=3.9 && T<=4.025) Touch.Add(Distance(Tip,{-27.7,29.6,91.05}));
        if (T>=4.15 && T<=4.4) Up.Add(Tip.Z-91.05);
    }
};

void Verify(const fs::path& Data,const fs::path& Bake)
{
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    const auto Steps=Data/"runtime/hero.gait";
    Load(Gait,Steps);
    Load(Rig,Bake/"runtime/utug.rig");
    Joint Bind[25]{};
    std::ifstream In(Steps,std::ios::binary);
    assert(In.seekg(32).read(reinterpret_cast<char*>(Bind),sizeof(Bind)));
    std::puts("hz,copy,frames,bone_cm,joint_cm_s,skin_cm_s,ground_cm,sole_cm,drift_xy_cm,seats_cm,table_cm,keys_cm,glass_cm,contact_cm,lift_cm,withdraw_cm,phone_deg,chair_deg,gate_deg,nod_deg,blink");
    for (int Hz:{30,60,120}) for (bool Copy:{false,true})
    {
        Report R(Gait,Rig,Bind,Copy,Hz);
        for (int Tick=0;Tick<=9*Hz;++Tick) R.Inspect(Tick);
        std::printf("%d,%d,%d,%.6f,%.2f,%.2f,%.5f,%.5f,%.6f,%.4f,%.4f,%.4f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f\n",
            Hz,Copy,9*Hz+1,R.BoneError.Hi,R.JointSpeed.Hi,R.Motion.Hi,R.Boot.Lo,R.Boot.Hi,R.Slide.Hi,R.Seat.Lo,
            R.Table.Lo,R.Keys.Lo,R.Phone.Lo,R.Touch.Hi,R.Up.Lo,R.Clear.Lo,R.LookPhone.Hi,R.LookChair.Hi,R.LookDoor.Hi,
            R.Pitch.Hi-R.Pitch.Lo,R.Blinks.Hi);
        assert(R.BoneError.Within(0.,.001) && R.JointSpeed.Within(0.,114.) && R.Motion.Within(0.,130.));
        assert(R.Boot.Within(-.001,.035) && R.Slide.Within(0.,.001));
        assert(R.Seat.Lo>2. && R.Table.Lo>0. && R.Keys.Lo>1. && R.Phone.Lo>-.0001);
        assert(R.Touch.Within(0.,.001) && R.Up.Lo>1.8 && R.Clear.Lo>6.);
        assert(R.LookPhone.Within(0.,2.) && R.LookChair.Within(0.,2.) && R.LookDoor.Within(0.,27.));
        assert(R.Blinks.Within(0.,1.) && R.Blinks.Hi>.98 && R.Blinks.Lo<.4);
        const double Nod=R.Pitch.Hi-R.Pitch.Lo;
        assert(Copy ? Nod>7. && Nod<12. : Nod<1.);
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    Verify(argv[1],argv[2]);
}
