// №79. «Я за врачом». Марки в сантиметрах, время от начала ответа.
// Одна дорожка продолжается через склейку на руках Антона.
#pragma once
#include "PosadkaHaltRun.h"
#include "PosadkaHaltDoor.h"
#include "PosadkaKeyPose.h"
#include "PosadkaLeg.h"
#include <numbers>

namespace PosadkaHalt::Exit
{
using PosadkaFirst::Mark;
using PosadkaRig::Vec;
inline constexpr Mark Bed{-7,-41,0,10};
inline float Abroad(double T)
{
    return Ease(T,3.43,4.21)*(1.f-Ease(T,12.22+More,12.60+More));
}
inline float Latch(double T)
{
    return Ease(T,7.68,GripMs*.001)*(1.f-Ease(T,ReleaseMs*.001,8.79));
}

// К изголовью выходим боком. На обратном пути проходим с другой
// ноги, поворачиваясь лицом к Антону до последнего шага.
struct Step {float X,Y,Yaw;};
inline constexpr Step Out[]={
    {-7,-41,10},{-21,-51,-50},{-32,-84,-90},{-26,-129,-61},
    {11,-157,-18},{62,-157,14},{110,-136,39},{144,-92,57},
    {173,-43,54},{205,2,46},{237,31,26},{254,40,3},{256,40,0}};
inline constexpr Step Back[]={
    {256,40,0},{269,40,0},{299,41,2},{331,42,0},{352,40,-17},
    {358,36,-62},{357,35,-119},{349,38,-168},{325,44,-184},
    {291,46,-187},{263,40,-170},{248,36,-151},{231,23,-133},{205,0,-132},
    {173,-43,-126},{144,-92,-123},{110,-136,-141},{62,-157,-166},
    {11,-157,-198},{-26,-129,-241},{-32,-84,-270},{-21,-51,-300},
    {-9,-42,-339},{-7,-41,-350}};
static_assert(std::size(Out)==OutCount+1 && std::size(Back)==BackCount+1);

struct Path
{
    bool Return;
    int Count;
    double N;

    explicit Path(double T):Return(T*1000.>=BackMs),Count(Return ? BackCount:OutCount),
        N(std::clamp((T*1000.-(Return ? BackMs:OutMs))/(Return ? BackBeat:OutBeat),0.,double(Count))) {}
    Mark At(double Beat) const
    {
        const auto* Key=Return ? Back:Out;
        const double T=std::clamp(Beat,0.,double(Count));
        const int I=std::min(Count-1,int(T));
        const float K=float(T-I),J=1.f-K;
        // Эрмитовы сегменты с общей касательной, в начале и конце скорость нулевая.
        const auto Value=[&](float Step::*Field)
        {
            const float A=Key[I].*Field,B=Key[I+1].*Field;
            const float V=I==0 ? 0.f:.5f*(B-Key[I-1].*Field);
            const float W=I+1==Count ? 0.f:.5f*(Key[I+2].*Field-A);
            return A+(B-A)*K*K*(3.f-2.f*K)+J*K*(J*V-K*W);
        };
        return {Value(&Step::X),Value(&Step::Y),0.f,Value(&Step::Yaw)};
    }
    float Moving() const {return Ease(N,0.,1.45)*(1.f-Ease(N,Count-1.55,Count));}
    // Направление ботинка, как и опорная точка, остаётся в мире до отрыва.
    Vec Foot(float Side,float& Toe,float& Yaw) const
    {
        constexpr float Rad=std::numbers::pi_v<float>/180.f;
        const int Odd=Side>0.f ? 1:0;
        const int Prev=2*int(std::floor(.5*(N-Odd)))+Odd;
        const float F=Ease(N,Prev+1,Prev+2),Lift=4.f*F*(1.f-F);
        const auto Plant=[&](int I,float& Heading)
        {
            const bool Still=I<=0 || I>=Count-1;
            const auto M=At(I<=0 ? 0.:I>=Count-1 ? double(Count):I+.5);
            Heading=M.Yaw;
            // На тесном развороте лучше переступить чуть шире,
            // чем заносить носок за пятку опорной ноги.
            const float W=Side*(Still ? 13.f:Return && I>=4 && I<=6 ? 12.8f:10.8f);
            return Vec{M.X+W*std::sin(Heading*Rad),M.Y-W*std::cos(Heading*Rad),9.14f};
        };
        float A=0,B=0;
        const auto Start=Plant(Prev,A),End=Plant(Prev+2,B);
        const auto M=At(N);
        Vec World=Start*(1.f-F)+End*F;
        // На вираже прямая хорда проходит над опорным ботинком.
        // В середине переноса проходим по внешней дуге своей стороны.
        if (Lift>0.f)
        {
            const auto Mid=At(Prev+1.5);
            const Vec Left{std::sin(Mid.Yaw*Rad),-std::cos(Mid.Yaw*Rad),0};
            const auto Offset=(Start+End)*.5f+Vec{-Mid.X,-Mid.Y,0};
            World=World+Left*(Lift*(Side*11.4f-Left.Dot(Offset)));
        }
        // Последняя перестановка у койки короче обычного шага.
        // Не вскидываем носок и колено под деревянную царгу.
        const float Rise=Lift*(1.f-.60f*(Return ? Ease(N,Count-2.,Count-1.):0.f));
        World.Z+=Rise*(6.1f+3.8f*Moving());
        Toe=Rise*(.41f-.62f*F);
        Yaw=(A+(B-A)*F-M.Yaw)*Rad;
        // При выносе голени носок тянет взвешенную подошву P35H вверх.
        // Компенсация по продольному выносу не сдвигает опору в плане.
        auto Point=PosadkaFirst::Local(M,World);
        Point.Y-=.0112f*Ease(Point.Z,.01,.405);
        return Point;
    }
};

inline void Legs(const Path& R,float W,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const float Beat=std::sin(float(R.N)*std::numbers::pi_v<float>);
    Vec Hip{-.019f*Beat,.920f-.022f*R.Moving()-.019f*Beat*Beat,0};
    if (R.Return) Hip.Y+=Ease(R.N,R.Count-2.1,R.Count-1.)*(.937f-Hip.Y);
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Foot(S,Toes[J],Yaw[J]);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,.851f*.851f-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=(Hip+Get(Bones,0).Point({0,.94f,0})*(-1))*W;
    for (int I=0;I<25;++I)
    {
        Bones[12*I+3]+=Shift.X;Bones[12*I+7]+=Shift.Y;Bones[12*I+11]+=Shift.Z;
    }
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        const float C=std::cos(Yaw[J]),A=std::sin(Yaw[J]);
        const float P=std::cos(Toes[J]),Q=std::sin(Toes[J]);
        const Axes Boot{{C,0,A},{-A*Q,P,C*Q},{-A*P,-Q,C*P}};
        const int K=13+4*J;
        const Axes Rest[]={Axes::Read(Get(Bones,K)),Axes::Read(Get(Bones,K+1)),Axes::Read(Get(Bones,K+2))};
        PosadkaLeg::Leg(Bones,J,Feet[J],Boot,{.14f*S-.55f*A,0,.45f+.55f*C});
        if (W==1.f) continue;
        auto Parent=Get(Bones,0);
        const float Level[]={.94f,.50f,.08f};
        for (int I=0;I<3;++I)
        {
            const Vec Joint{.095f*S,Level[I],0};
            Parent=Axes::Read(Get(Bones,K+I)).BlendFrom(Rest[I],W).Put(Bones,K+I,Joint,Parent.Point(Joint));
        }
        std::memcpy(Bones+12*(K+3),Bones+12*(K+2),12*sizeof(float));
    }
}
}
