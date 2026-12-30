// №10 «Два пальца». Напарник стоит лицом к водителю. Лево и право
// всегда со стороны водителя: его левее — правая рука напарника (+Y UE).
#pragma once
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaSpotter
{
enum class Sign { Easy, Left, Right, Brake, Clear, Stuck };

struct Cue
{
    Sign Signal=Sign::Easy;
    double T=0.,Held=0.;

    void Advance(Sign Next,double Dt)
    {
        if (!(Dt>0.) || !std::isfinite(T+Dt) || Next<Sign::Easy || Next>Sign::Stuck) return;
        T+=Dt;
        Held=Next==Signal ? Held+Dt:Dt;
        Signal=Next;
        // Два последовательных фильтра с точным решением за Dt. Глаза
        // опережают руки. При смене знака сохраняем и позу, и её скорость.
        const double Step=std::min(80.,11.8*Dt);
        const double Decay=std::exp(-Step);
        for (size_t I=0;I<Motion.size();++I)
        {
            const double Goal=I==size_t(Signal) ? 1.:0.;
            const double Delta=Look[I]-Goal;
            Motion[I]=Goal+Decay*(Motion[I]-Goal+Step*Delta);
            Look[I]=Goal+Decay*Delta;
        }
    }
    float Weight(Sign Value) const {return float(Motion[size_t(Value)]);}
    float Eyes(Sign Value) const {return float(Look[size_t(Value)]);}

private:
    std::array<double,6> Motion{1.},Look{1.};
};

namespace Direct
{
using namespace PosadkaReunion::Gesture;

struct Hand
{
    Vec Wrist;
    float Out,Elevation,Roll,Open;
    Hand operator*(float W) const {return {Wrist*W,Out*W,Elevation*W,Roll*W,Open*W};}
    Hand operator+(const Hand& H) const
    {
        return {Wrist+H.Wrist,Out+H.Out,Elevation+H.Elevation,Roll+H.Roll,Open+H.Open};
    }
};

// В системе груди P35G. Локоть решаем уже после смешивания целей.
// Даже если чередовать стоп и объезд, плечо и предплечье не растягиваются.
inline void Guide(float* Bones,float Side,Hand Goal)
{
    const bool Left=Side>0;
    const int I=Left ? 5:9;
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{.1803f*Side,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    Goal.Wrist.X*=Side;
    const Vec D=Goal.Wrist+Shoulder*(-1),Axis=D.Unit(),Pole{Side*.72f,-1.f,-.48f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float L=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const float Along=(L*L+.29f*.29f-.255f*.255f)/(2*L);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*L+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Set=[&](int J,Vec Bind,const PosadkaRig::Transform& Parent,Axes Target)
    {
        return Target.InChest(Chest).Put(Bones,J,Bind,Parent.Point(Bind));
    };
    // Вперёд по пальцам, к ребру ладони, к большому пальцу. Угол
    // разворота ладони непрерывен и на пути от «стоп» к «сели».
    const float X=Side*std::sin(Goal.Out),Z=std::cos(Goal.Out);
    const Vec Across{Z,0,-X};
    const Vec Fingers=Vec{X,0,Z}*std::cos(Goal.Elevation)+Vec{0,std::sin(Goal.Elevation),0};
    const Vec Vertical=Cross(Fingers,Across);
    const auto Back=Across*std::cos(Goal.Roll)+Vertical*(Side*std::sin(Goal.Roll));
    const auto Palm=Axes::Aim(Fingers,Back);
    const auto A=Set(I,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto B=Set(I+1,Elbow,A,Axes::Aim(Lower,Hinge+Back*.85f));
    const auto Base=Set(I+2,Wrist,B,Palm);
    const auto Curl=[&](float K){return Axes::Aim(Fingers+Back*(K*Side),Back);};
    const auto Knuckle=Set(I+3,{Side*.1783f,.723f,-.0027f},Base,Curl(.46f*Goal.Open-.29f));
    Set(Left ? 21:22,{Side*.1673f,.6914f,-.0081f},Knuckle,Curl(1.01f*Goal.Open-.82f));
    const float C=std::cos(.32f*Goal.Open),S=Side*std::sin(.32f*Goal.Open);
    Set(Left ? 23:24,{Side*.1463f,.7826f,.0413f},Base,{Back*C+Palm.Z*(-S),Palm.Y,Back*S+Palm.Z*C});
}
}

inline float Pose(const Cue& State,bool Utug,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones)
{
    if (!Bones) return 0;
    using namespace Direct;
    const float T=float(State.T);
    const float Safe=State.Weight(Sign::Easy),Stop=State.Weight(Sign::Brake);
    const float Left=State.Weight(Sign::Left),Right=State.Weight(Sign::Right);
    const float Free=State.Weight(Sign::Clear),Low=State.Weight(Sign::Stuck);
    const float Side=Left-Right;
    // Сохраняем фазу при смене знака. Иначе быстрые команды дёргали
    // опущенную руку и перезапускали кивок на каждом повороте руля.
    const float Beat=T*(Utug ? 5.75f:4.85f)+(Utug ? 1.14f:0.f);
    const float Wave=.5f+.5f*std::sin(Beat);
    const float Check=.5f+.5f*std::sin(1.69f*T+.4f);
    const float Glance=.5f+.5f*std::sin(1.69f*T+.86f);
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Lean+=.056f*Side;
    P.Shoulders=.11f*Side-.09f*Free;
    P.Turn=.21f*Side*(.23f+.77f*Check)-P.Shoulders+.092f*Low*std::sin(T*2.f);
    P.Pitch=-.065f-.13f*Check*(Safe+Left+Right)-.29f*Low+.052f*Stop-.112f*Free*Wave;
    Layer.EyeYaw=.16f*(State.Eyes(Sign::Left)-State.Eyes(Sign::Right))*Glance;
    Layer.EyePitch=-.07f-.14f*Glance*(1-State.Eyes(Sign::Brake))-.12f*State.Eyes(Sign::Stuck);
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.064f*Safe+.034f*(Left+Right)+.19f*Low-.056f*Stop);
    for (float S:{-1.f,1.f})
    {
        const float Reach=S<0 ? Left:Right;
        const float Idle=(S<0 ? Right:Left+Free);
        const float Press=.5f+.5f*std::sin(Beat+.17f*S);
        const float Drift=.5f+.5f*std::sin(T*1.97f+S);
        // Тише — давит воздух ладонями. Тормоз — одновременно выставляет
        // ладони вертикально. На свободном съезде подзывает одной рукой.
        const Hand Ease{{.273f,1.171f+.076f*Press,.402f},.04f,.15f*Press-.16f,1.39f,.84f};
        const Hand Rest{{.269f,.993f+.022f*Drift,.228f},.065f,-.38f,.4f,.31f};
        const Hand Steer{{.626f+.036f*Wave,1.382f+.053f*Wave,.191f},1.34f,.08f,.73f,.98f};
        const Hand Halt{{.269f,1.53f+.019f*Drift,.369f},.1f,1.4f,1.45f,1.f};
        const Hand Call{{.368f-.211f*Wave,1.303f+.114f*Wave,.402f-.071f*Wave},
                         .18f-.78f*Wave,.44f+.45f*Wave,-.93f,.77f};
        const Hand Shrug{{.404f+.038f*Drift,1.134f+.067f*Drift,.302f},.414f,.11f,-1.19f,.71f};
        Guide(Bones,S,Ease*Safe+Rest*Idle+Steer*Reach+Halt*Stop+Call*(S<0 ? Free:0.f)+Shrug*Low);
    }
    return Layer.Closed;
}

inline PosadkaFace::Cue Face(const Cue& State,bool Utug)
{
    const float Safe=State.Weight(Sign::Easy),Stop=State.Weight(Sign::Brake);
    const float Steer=State.Weight(Sign::Left)+State.Weight(Sign::Right);
    const float Free=State.Weight(Sign::Clear),Low=State.Weight(Sign::Stuck);
    const float Breath=.5f+.5f*std::sin(float(State.T)*(Utug ? 1.63f:1.42f));
    // Напряжение до остановки, короткий выдох при смене знака.
    const float Surprise=std::max(0.f,State.Eyes(Sign::Brake)-Stop);
    PosadkaFace::Cue C{};
    C.Smile=(Utug ? .57f:.34f)*Free*(.67f+.33f*Breath);
    C.Brow=.37f*Stop+.56f*Surprise-.32f*Steer-.21f*Safe+.29f*Free-.56f*Low;
    C.Squint=.11f*Safe+.17f*Steer+.04f*Stop+.15f*Low+.12f*Free;
    C.Tension=.22f*Safe+.43f*Steer+.62f*Stop+.37f*Low;
    C.Jaw=.47f*Surprise+.09f*Stop+.12f*Breath*Low;
    C.Round=.41f*Surprise+.13f*Low;
    return C;
}
}
