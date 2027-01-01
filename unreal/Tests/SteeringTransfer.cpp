// SteeringTransfer runtime/hero.gait
// Медленный проход по углу колонки. Здесь шаг фиксирован по углу, а не по времени.
#include "PosadkaGait.h"
#include "PosadkaTransfer.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
using PosadkaRig::Vec;
using PosadkaLever::Get;
using PosadkaLever::Grip;
constexpr double Degrees=180./std::numbers::pi;
constexpr double RadiusMM=10.*Grip::Radius;
constexpr int Limit=740;

float Distance(Vec A,Vec B) {return std::sqrt((A+B*(-1.f)).Size2());}

struct Frame
{
    float Bones[27*12]{};
    double Column=0,Angle[2]{};
    float Slide[2]{};

    void Read(const Grip& Rim,float Turn)
    {
        Column=Turn;
        for (int I=0;I<2;++I)
        {
            const auto& H=Rim.Hands[I];
            assert(std::abs(H.Out.Size2()-1.f)<.0001f && H.Slide>=0 && H.Slide<=1);
            Angle[I]=std::atan2(double(H.Out.Dot(Grip::Up)),double(H.Out.Y));
            Slide[I]=H.Slide;
        }
        for (float Value:Bones) assert(std::isfinite(Value));
    }

    void Check(const Frame& Base) const
    {
        for (int J:{0,1,2,3,4,15,16,19,20,25,26})
            assert(!std::memcmp(Bones+12*J,Base.Bones+12*J,12*sizeof(float)));
        for (int I=0;I<2;++I)
        {
            const int Arm=I ? 9:5;
            const float Side=I ? -1.f:1.f;
            const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
            const auto A=Get(Bones,Arm),B=Get(Bones,Arm+1),C=Get(Bones,Arm+2);
            assert(Distance(A.Point(Shoulder),Get(Base.Bones,Arm).Point(Shoulder))<.0001f);
            assert(Distance(A.Point(Elbow),B.Point(Elbow))<.0001f);
            assert(Distance(B.Point(Wrist),C.Point(Wrist))<.0001f);
            assert(std::abs(Distance(A.Point(Shoulder),B.Point(Elbow))-.29f)<.0001f);
            assert(std::abs(Distance(B.Point(Elbow),C.Point(Wrist))-.255f)<.0001f);
        }
    }
};

struct Sweep
{
    double Path=0,Held=0,Slip=0,PeakSlip=0,Rotation=0,Travel[2]{};
    float Elbow=0,Wrist=0,Joint=0;
    int Passes=0,LastOpen=-1;

    void Step(const Frame& A,const Frame& B)
    {
        const double Turn=B.Column-A.Column;
        Path+=std::abs(Turn);
        double Best=10.;
        for (int I=0;I<2;++I)
        {
            // Угол в системе обода. Колонка вращается вокруг отрицательной оси.
            // Распаковываем каждый шаг через ±π, не сокращая обратный путь.
            const double Delta=std::remainder(B.Angle[I]-A.Angle[I],2.*std::numbers::pi);
            Travel[I]+=std::abs(Delta);
            if (B.Slide[I]>.05f && LastOpen!=I)
            {
                LastOpen=I;
                ++Passes;
            }
            // Для исходной P35G обе руки закрыты. При равном хвате берём лучшую.
            if (std::max(A.Slide[I],B.Slide[I])<.005f) Best=std::min(Best,std::abs(Delta+Turn));

            const int Arm=I ? 9:5;
            const float S=I ? -1.f:1.f;
            const auto Move=[&](int J,Vec Bind)
            {
                const float D=1000.f*Distance(Get(A.Bones,J).Point(Bind),Get(B.Bones,J).Point(Bind));
                Joint=std::max(Joint,D);
                return D;
            };
            Elbow=std::max(Elbow,Move(Arm+1,{S*.1803f,1.093f,-.005f}));
            Wrist=std::max(Wrist,Move(Arm+2,{S*.1803f,.838f,-.005f}));
            Move(Arm+3,{S*.1783f,.723f,-.0027f});
            Move(21+I,{S*.1673f,.6914f,-.0081f});
            Move(23+I,{S*.1463f,.7826f,.0413f});
            Move(I ? 18:14,{S*.095f,.5f,0});
        }
        assert(Best<10.); // На каждом шаге есть хотя бы одна закрытая ладонь.
        if (Best<=.05*std::abs(Turn)) Held+=std::abs(Turn);
        Slip+=Best;
        PeakSlip=std::max(PeakSlip,Best);
        // Угол между ориентациями всех костей по норме Фробениуса разности
        // матриц вращения. Для малых углов точнее acos от следа.
        for (int J=0;J<25;++J)
        {
            double Sum=0;
            for (int K=0;K<12;++K)
                if (K%4!=3)
                {
                    const double D=A.Bones[12*J+K]-B.Bones[12*J+K];
                    Sum+=D*D;
                }
            Rotation=std::max(Rotation,2.*std::asin(std::min(1.,std::sqrt(Sum/8.)))*Degrees);
        }
    }

    void CheckQuarter() const
    {
        // Каждый участок между нейтралью и упором проверяем независимо.
        // Шаг руля 0.0032 рад, или 0.5824 мм дуги. Учитываем проскальзывание
        // даже на шагах, где сдвиг превышает 5% длины дуги.
        assert(Passes==3);
        assert(Held>.99*Path && Slip*RadiusMM<1.25 && PeakSlip*RadiusMM<.05);
        assert(Elbow<1.3f && Wrist<1.8f && Joint<1.8f && Rotation<.45);
        for (double Arc:Travel) assert(Arc>.8*Path && Arc<1.2*Path);
    }

    void Report(bool Utug,const char* Version) const
    {
        std::printf("%s,%s,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.4f,%.4f\n",
            Utug ? "utug":"hero",Version,Path*Degrees,Travel[0]*Degrees,Travel[1]*Degrees,
            Elbow,Wrist,Joint,Rotation,100.*Held/Path,Slip*RadiusMM,PeakSlip*RadiusMM);
    }
};
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream F(argv[1],std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
    PosadkaGait::Library Gait;
    if (!Gait.Load(Bytes.data(),Bytes.size())) return 2;
    std::puts("actor,version,rim_deg,left_deg,right_deg,max_elbow_mm,max_wrist_mm,max_joint_mm,max_rotation_deg,held_pct,slip_mm,max_slip_mm");
    for (bool Utug:{false,true})
    {
        Frame Prev,Last;
        Sweep Old,New,Quarter;
        for (int K=0;K<=4*Limit;++K)
        {
            const float Actual=(Limit-std::abs(K-2*Limit))/1000.f;
            Frame Base,Now;
            Gait.Sample(0,0,0,0,0,0,std::clamp(Actual/.62f,-1.f,1.f),Base.Bones);
            Now=Base;
            const Grip Rim(Base.Bones,3.2f*Actual);
            const PosadkaLever::Reach Pull(Base.Bones,Utug,0.f);
            Base.Read(Rim,3.2f*Actual);
            const PosadkaTransfer::Pose Change(Now.Bones,Utug,3.2f*Actual);
            Now.Read(Change.Rim,3.2f*Actual);
            Now.Check(Base);
            if (K)
            {
                Old.Step(Prev,Base);
                New.Step(Last,Now);
                Quarter.Step(Last,Now);
                if (K%Limit==0)
                {
                    Quarter.CheckQuarter();
                    Quarter={};
                }
            }
            Prev=Base;
            Last=Now;
        }
        Old.Report(Utug,"P35G");
        New.Report(Utug,"transfer");
        assert(New.Held>Old.Held && New.Slip<.01*Old.Slip);
        for (int I=0;I<2;++I) assert(New.Travel[I]>3.*Old.Travel[I]);
    }
}
