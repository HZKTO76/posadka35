// №88. Система координат сцены закреплена на полу кабины в точке пилота.
// Время в секундах. Полёт между полем и рекой сокращён монтажными склейками.
#pragma once
#include "PosadkaRotorRun.h"
#include "PosadkaRotorFlight.h"
#include "PosadkaRotorCraftPose.h"
#include "PosadkaRoccoDogPose.h"
#include "PosadkaSuiteStage.h"
#include <array>

namespace PosadkaRotor
{
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
using PosadkaFirst::Mark;
namespace Hound=PosadkaRocco::Dog;
enum Piece {Sky=Craft::Total,Pitch,City,Water,Bank,Launch,Buoys,Spray,DogBase,Total=int(DogBase)+int(Hound::Count)};
inline bool Aboard(const Take& V){return V.Now>Phase::Entry;}
inline Mark Where(const Take&,bool Friend){return {0.f,Friend ? 62.f:0.f,0.f,0.f};}
inline double BeatTime(const Take& V){return V.T-Seconds*V.Part();}
inline bool River(const Take& V){return V.Now>=Phase::Hover || (V.Now==Phase::Cruise && V.Part()==3);}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Total) return false;
    if (I>=DogBase) return Aboard(V);
    if (I==Pitch) return V.Now<Phase::Cruise || (V.Now==Phase::Cruise && !V.Part());
    if (I==City) return V.Now==Phase::Cruise && V.Part()<3;
    if (I==Spray) return V.Now>=Phase::Hover;
    if (I>=Water) return River(V);
    return true;
}
inline double Ease(double T){T=std::clamp(T,0.,1.);return T*T*(3.-2.*T);}
inline double DistanceFlown(const Take& V)
{
    if (V.Now<Phase::Cruise) return 0.;
    if (V.Now>Phase::Cruise) return FlightMetres;
    const double T=BeatTime(V)/Seconds;
    switch (V.Part())
    {
        case 0:return 72.*T*T;
        case 1:return 160.+105.*T;
        case 2:return 376.+105.*T;
        default:return FlightMetres-54.*(1.-T)*(1.-T);
    }
}
inline double Elevation(const Take& V)
{
    if (V.Now<Phase::Cruise)
        return FieldZ+(LiftZ-FieldZ)*(V.Now==Phase::Board ? Ease((V.T-6.)/3.):0.);
    return FlightZ(DistanceFlown(V));
}
inline double Drift(const Take& V)
{
    if (V.Now==Phase::Cruise) return 3.6*Ease((V.T-9.)/3.);
    return V.Offset;
}
inline double RotorTurns(const Take& V){return std::fmod(V.Clock,600.)*5.2;}
inline double Heave(const Take& V)
{
    const double Air=V.Now>=Phase::Cruise ? 1.:V.Now==Phase::Board ? Ease((V.T-6.)/3.):0.;
    return Air*(3.2*std::sin(V.Clock*1.7)+2.*std::cos(V.Clock*2.9));
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    if (I<Craft::Total) return Craft::Motion<Prop>(I,RotorTurns(V));
    if (I>=DogBase)
    {
        const auto P=Craft::DogSpot;
        const double Calm=V.Signal==2 ? .39:.17;
        const double Alert=V.Now==Phase::Board ? 1.-Ease(V.T/4.):0.;
        const auto R=Hound::Pose(I-DogBase,V.Clock,0.,0.,Calm+.32*Alert,
            .43+.12*std::sin(V.Clock),-.15+.13*std::cos(V.Clock*.64));
        return {{P.X-R.At.Y,P.Y+R.At.X,P.Z+R.At.Z},90.+R.Yaw,R.Pitch};
    }
    if (I==Sky) return {};
    const double Z=Craft::Ground-100.*Elevation(V)-Heave(V);
    const double X=-100.*DistanceFlown(V),Y=31.-100.*Drift(V);
    if (I==Pitch) return {{X,Y,Z+100.*FieldZ}};
    if (I==City) return {{X,Y,Z}};
    const double Waterline=Z+100.*WaterZ;
    const double Approach=100.*FlightMetres+X;
    if (I==Spray) return {{-68.,31.,Waterline+1.35*std::sin(V.Clock*4.2)}};
    if (I==Launch)
    {
        const double Follow=V.Pick==1 ? Ease((V.Now==Phase::After ? V.T:12.)/12.):0.;
        return {{Approach+1605.-595.*Follow,Y+594.-217.*Follow,Waterline+3.*std::cos(V.Clock*2.)},
                -152.+10.*Follow,1.75*std::sin(V.Clock*2.)};
    }
    return {{Approach,Y,Waterline+(I==Buoys ? 3.*std::sin(V.Clock*1.94):0.)}};
}
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,6>{{
        {{731.,-616.,927.},.65f,.77f,1.f,32800.f,2560.f,false},
        {{-515.,186.,428.},1.f,.46f,.21f,7740.f,1564.f,false},
        {{59.,27.,134.},1.f,.78f,.62f,56.f,184.f,false},
        {{-64.,97.,108.},.68f,.82f,1.f,212.f,205.f,false},
        {{-71.,23.,221.},1.f,.065f,.013f,1024.f,412.f,false},
        {{947.,-195.,-571.},.77f,.91f,1.f,12400.f,2420.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==4) return float(std::pow(std::max(0.,std::cos(V.Clock*5.7)),12.));
    if (I==5) return River(V) ? 1.f:.17f;
    return 1.f;
}
inline Shot Camera(const Take& V)
{
    const double T=BeatTime(V),U=Ease(T/3.),S=V.T;
    const int I=V.Part();
    const auto Pilot=[&](int Cut){return Shot{{55.-5.*U,26.,129.},{14.,0.,126.},69.,Cut};};
    const auto Passenger=[&](int Cut){return Shot{{56.-4.*U,31.,130.},{13.,62.,126.},70.,Cut};};
    const auto Pair=[&](int Cut){return Shot{{64.,31.,128.},{10.,31.,121.},96.,Cut};};
    const auto Follow=[&](int Cut){return Shot{{-961.,-668.,540.},{-83.,30.,-59.},54.,Cut};};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{883.-97.*U,-862.+105.*U,224.-55.*U},{-145.,27.,68.},56.,880};
        if (I==1) return {{-641.,-169.,185.},{-71.,54.,66.},61.,881};
        return Pilot(882);
    case Phase::Board:
        if (!I) return {{-48.,103.,79.},{-94.,72.,62.},78.,883};
        if (I==1) return Pair(884);
        return {{509.+251.*U,976.,118.-187.*U},{-96.,31.,76.},58.,885};
    case Phase::Cruise:
        if (!I) return Follow(886);
        if (I==1) return Passenger(887);
        if (I==2) return Pilot(888);
        return {{-806.,-327.,473.},{136.,32.,-304.},68.,889};
    case Phase::Hover:
        // Камера под носом. Смещение буёв совпадает со сносом на индикаторе.
        return {{210.,31.,-109.},{563.,31.,-1435.},71.,890};
    case Phase::Call:
        if (!I) return {{205.,112.,-366.},{1605.,625.,-1439.},41.,891};
        if (I==1) return Passenger(892);
        return Pilot(893);
    case Phase::Choice:return Pair(894);
    case Phase::After:
        if (!I) return Pilot(895);
        if (I==1) return Passenger(896);
        if (I==2) return Pair(897);
        if (V.Pick==1) return {{302.+142.*U,81.,-502.},{1605.-595.*Ease(V.T/12.),625.-217.*Ease(V.T/12.),-1392.},49.,898};
        return {{-730.-U*157.,-534.,261.},{-10.,15.,-195.},68.,899};
    default:return {{854.+18.*std::sin(.5*S),820.,302.},{-109.,31.,12.},59.,900};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (Friend && !Aboard(V)) return F;
    const float T=float(BeatTime(V)),Clock=float(std::fmod(V.Clock,600.));
    const float Turn=V.Now==Phase::After ? Beat(float(V.T),1.9f,3.3f,7.3f,8.85f):
        V.Now==Phase::Cruise ? Beat(float(V.T),.6f,1.61f,4.6f,6.21f):0.f;
    // Первая фраза Ромы в рации заранее меняет взгляд. На смене плана нет скачка шеи.
    const float Worry=V.Now==Phase::Cruise ? float(Ease((V.T-9.)/1.8)):V.Now>=Phase::Hover ? 1.f:0.f;
    const float Memory=V.Now==Phase::After && V.Pick==1 ? Beat(float(V.T),.2f,1.1f,5.7f,7.9f):0.f;
    F.Glance=(Friend ? -.71f:.55f)*Turn+.043f*std::sin(Clock*1.73f);
    F.Pitch=.039f-.04f*Worry-.13f*Memory+.023f*std::cos(1.42f*Clock);
    F.Squint=.09f+.22f*Worry+.18f*Memory;
    F.Tension=.27f+.42f*Worry+.18f*Memory;
    F.Brow=.12f+.39f*Worry-.37f*Memory;
    F.Downturn=.11f+.52f*Worry;
    if (V.Now==Phase::Board && V.Part()==2) F.Smile=(Friend ? .28f:.13f)*Beat(T,.27f,.7f,1.4f,2.56f);
    if (V.Now==Phase::Cruise && V.Part()==1) F.Smile=(Friend ? .14f:.23f)*Beat(T,.1f,.51f,1.54f,2.67f);
    if (V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Say().Text,T-.06f,2.8f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,600.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    // Царёв держит обе ручки. Основной поворот к другу идёт от шеи.
    P.Focus=1.f;P.Turn=.76f*F.Glance;
    P.Shoulders=(Friend ? .115f:.037f)*F.Glance;P.Pitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaSuite::Sit(Bones,Friend);
    PosadkaFirst::Bow(Bones,(Friend ? .053f:.161f)-(Friend ? .079f:.027f)*F.Pitch+.005f*std::sin(Clock*3.1f));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    using namespace PosadkaReunion::Gesture;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    for (bool Left:{true,false})
    {
        const float Side=Left ? 1.f:-1.f;
        const auto A=Left ? Craft::Collective:Craft::Cyclic;
        const float Adjust=Friend && Left && V.Now==Phase::After ?
            PosadkaFace::Beat(float(V.T),2.6f,3.71f,4.39f,5.76f):0.f;
        // Цель задаёт середину пясти. Отводим запястье на половину её длины.
        const Vec Centre=Friend ? Vec{Side*.178f,.69f+.135f*Adjust,.36f-.024f*Adjust}:
            Vec{float(-A.Y*.01)+(Left ? 0.043937f:-0.048314f),
                float(A.Z*.01)+(Left ? 0.037068f:0.000042f),
                float(A.X*.01)+(Left ? -0.013825f:0.009154f)};
        const Vec Fingers=Friend ? Vec{-.17f*Side,-.38f+.69f*Adjust,.95f}:
            Vec{(Left ? 0.656160f:0.221160f),(Left ? -0.179380f:-0.054850f),1.f};
        const Vec Back=Friend ? Vec{Side*.59f,.85f,.18f}:
            Left ? Vec{1.58635f,1.f,0.44067f}:Vec{1.f,0.54451f,-0.27882f};
        const auto Wrist=Centre+Fingers.Unit()*(-.0575f);
        PosadkaReunion::Gesture::Reach(Bones,Side,Local(Wrist+Chest.Point({})*(-1)),Local(Fingers),
                                        Local(Back),1.f,Friend ? -1.39f:(Left ? -1.284540f:-1.800000f));
        if (!Friend)
        {
            // Два сгиба на четыре пальца в P35H. Углы отсчитываем от пясти.
            // Слева охватываем горизонтальный рычаг, справа вертикальную ручку.
            const int BoneId=Left ? 7:11;
            const auto Palm=Get(Bones,BoneId);
            const auto Basis=Axes::Read(Palm);
            const auto Arc=[&](float Angle)
            {
                const float C=std::cos(Angle),S=Side*std::sin(Angle);
                return Axes{Basis.X*C+Basis.Y*(-S),Basis.Y*C+Basis.X*S,Basis.Z};
            };
            const Vec Knuckle{Side*.1783f,.723f,-.0027f},End{Side*.1673f,.6914f,-.0081f};
            const auto First=Arc(Left ? .18561f:.42f).Put(Bones,BoneId+1,Knuckle,Palm.Point(Knuckle));
            Arc(Left ? 2.42f:1.9547f).Put(Bones,Left ? 21:22,End,First.Point(End));
        }
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.41f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.38f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
