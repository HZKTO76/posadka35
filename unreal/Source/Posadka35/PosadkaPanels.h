// Навесные детали. Оси решётки Three, метры и секунды.
// Узлы крепления следуют за силовым каркасом. После разрыва последней
// связи центр масс и вращение интегрируются в мире, независимо от шасси.
#pragma once
#include "PosadkaSoft.h"
#include "PosadkaDebris.h"
#include "PosadkaClosure.h"
#include "PosadkaClips.h"
#include "PosadkaPanelContact.h"
#include "PosadkaPanelHull.h"
#include "PosadkaSheet.h"
#include "PosadkaStrut.h"
#include "PosadkaLampPose.h"
#include "PosadkaHoodFace.h"
#include <array>
#include <memory>
#include <mutex>

namespace PosadkaPanels
{
using PosadkaSoft::Vec;
inline Vec Turn(Vec V,double A) { return Rotate(V,{0,1,0},A); }
struct Pose
{
    Vec Origin{},Right{1,0,0},Up{0,1,0},Forward{0,0,1};
    int Mode=0;
    Vec Apply(Vec P) const { return Right*P.X+Up*P.Y+Forward*P.Z; }
    void Spin(Vec Axis,double A)
    {
        Right=Rotate(Right,Axis,A);
        Up=Rotate(Up,Axis,A);
        Forward=Cross(Right,Up);
        Forward=Forward*(1./Norm(Forward));
        Right=Right*(1./Norm(Right));
        Up=Cross(Forward,Right);
    }
};
struct Frame
{
    double X,Y,Z,Yaw,Vx,Vy;
    // Последняя видимая поза кузова в системе, выровненной по курсу.
    // Крен, ход подвески и опрокидывание не обнуляются при разрыве.
    Pose Bank{};
    double Vz=0.,YawRate=0.,RollRate=0.;
    Vec Place() const { return {-Y,Z,X}; }
};
struct Shape
{
    double Nose, Hinge, Height, Lip, Width;
    double LensX, LensY, Grille; // центр фары и полуширина решётки
    // Вылет бамперов и заднего листа может отличаться от кромки капота.
    double FrontBumper=Nose,RearBumper=Nose,DeckEdge=Nose;
    double LensAlong=Nose-.055,GrilleAlong=Nose-.033,GrilleHeight=LensY;
    double LampHalf=LensX-Grille+.01; // у 2170 ближний свет смещён к крылу
};
// Профили 7, 8 и 13 соответствуют трёхдверным кузовам. Неподвижные
// задние боковины получают деформацию решётки без дверных петель.
constexpr int Profile(int Variant,int Base)
{
    return Variant==17 || Variant==18 ? 7 : Variant==12 ? 8 : Variant==8 ? 13 :
        Variant==9 ? 9 : Variant==7 ? 10 : Variant==5 ? 11 : Variant==20 ? 12 :
        Variant==21 ? 14 : Variant==22 ? 15 : Variant==23 ? 16 : Variant==13 ? 17 :
        Variant==16 ? 18 : Variant==14 ? 19 : Variant==10 ? 20 : Variant==11 ? 21 :
        Variant==1 ? 22 : Base;
}
constexpr Shape Shapes[]={
    {2.08,.82,.97,.796,.710, .586,.675,.358},
    {2.06,.82,.97,.786,.693, .531,.647,.379},
    {2.044,.87,.971,.778,.722,.478,.6878,.335}, // 2109
    {2.07,1.,.95,.676,.709,  .435,.609,.237},
    {2.078,1.0017,.9694,.6655,.727,.673,.6385,.4073, 2.166,2.184,2.1384,1.98,2.095,.614,.148}, // 2170
    {2.12,1.04,1.02,.756,.726,.468,.659,.284},
    {2.16,1.,.98,.706,.727,  .468,.628,.284},
    {1.78,.77,1.08,1.,.69,   .570,.810,.430},
    {2.044,.87,.971,.778,.722,.478,.6878,.335}, // 2108
    {2.03,1.02,1.08,1.,.69,  .570,.810,.430},
    {2.04,1.001,.973,.716,.69,.5417,.6523,.3164, 2.135,2.150,2.1014}, // 2111
    {1.9618,.994,.9695,.6609,.707,.5111,.6356,.393, 2.02,2.02,1.9956,1.875,1.955,.610}, // 1118
    // M150. Полоса Intake проходит под круглыми фарами. Её ширина
    // независима от полуразмера самих блоков.
    {1.71,.85,.95,.73,.59,   .500,.740,.4716,1.71,1.71,1.71,1.655,1.62055,.62725,.500-.320+.01},
    {2.,.98,.94,.636,.705,   .454,.562,.280},
    {1.9672,.82033,.9803,.784,.69347,.53512,.670,.37005, 2.072,2.044,1.94117,1.97216,1.97324,.66961,.1698}, // 2103
    {1.54,.72,.89,.695,.547, .445,.625,.322, 1.67,1.67,1.6475,1.561,1.58,.588,.126}, // Tico SX
    {1.970,.755,.94,.72,.738, .4438,.6068,.322, 2.037,2.024,1.970,1.914,1.972,.620,.147}, // Lanos T100
    {2.042,.89,.975,.765,.719,.4945,.6927,.335}, // 21099
    {2.04,1.001,.973,.716,.69,.5417,.6523,.3164, 2.135,2.035,1.9895}, // 2112
    {2.04,1.001,.973,.716,.69,.5417,.6523,.3164, 2.135,2.130,2.0845}, // 2110
    {2.07,.82,.9706,.768,.693,.5083,.669,.375, 2.1355,2.0995,2.0182,2.0517,2.0596,.671,.172}, // 2105
    {2.07,.82,.9706,.782,.693,.5083,.669,.375, 2.131,2.0949,2.0182,2.0548,2.1003,.6825,.172}, // 2107
    {2.0482,.82033,.9803,.784,.69347,.5368,.670,.3726, 2.1418,2.1226,2.0182,2.0342,2.0481,.6692,.164} // 2106
};

// Швы штамповки: борт, передняя/средняя/задняя стойки, пояс, крыша,
// ось багажника (Z,Y), нижняя кромка. В тех же осях, что gapsOf и hull.
struct Aperture
{
    double Side,Front,Middle,Back,Belt,Roof,Deck,Top,Bottom;
    double DeckPin=.71*(Side-.115); // расстояние от центра кузова до петли
    double DeckHalf=Side-.115; // полуширина подвижного листа между стойками
    double DeckInset=.027; // глубина крепления замка с учётом ниши номера
};
constexpr Aperture Cut[]={
    {.830,.860,-.240,-1.026,.950,1.415,-1.800,1.415,.520}, // 2104, задний край у линии пояса
    {.810,.860,-.240,-.778,.950,1.405,-1.290,.960,.565},
    {.813,.801,-.212,-1.018,.920,1.355,-1.016,1.355,.496},
    {.830,.923,-.300,-.803,.930,1.365,-1.250,1.340,.535,.350}, // 2114, петли у верхней кромки стекла
    {.840,.898,-.174,-1.076,.969,1.380,-1.4316,1.032,.5446,.41,.5897}, // 2170
    {.850,.928,-.180,-.808,1.00,1.465,-1.450,1.060,.582},
    {.850,.933,-.200,-.813,.960,1.405,-1.430,1.010,.582},
    {.810,.680,-.420,-.900,1.080,1.595,-1.500,1.595,.642},
    {.813,.801,-.441,-.823,.920,1.355,-1.016,1.355,.496},
    {.810,.93,-.04,-1.,1.08,1.595,-1.75,1.595,.642},
    {.840,.8982,-.1594,-1.0865,.953,1.387,-1.71,1.39,.462,.410,.5541,.0774}, // 2111
    {.838,.820,-.174,-1.097,.949,1.45,-1.5085,1.0816,.6097,.460,.556,.067}, // 1118
    {.74,.73,-.35,-1.02,.895,1.45,-1.32,1.45,.54},
    {.825,.918,-.485,-.798,.920,1.355,-1.251,.957,.535},
    {.810,.860,-.240,-1.025,.950,1.405,-1.290,.983,.560,.475,.68725}, // 2103
    {.690,.640,-.340,-1.015,.88,1.32,-1.42,1.36,.5454,.37,.5492}, // Tico SX
    {.8255,.660,-.390,-.95,.92,1.376,-1.33,1.365,.5956,.42,.663}, // Lanos T100
    {.809,.805,-.174,-1.015,.945,1.377,-1.425,1.003,.516},
    {.840,.898,-.174,-1.076,.969,1.387,-1.234,1.3865,.555,.325}, // 2112, петли под задним краем крыши
    {.840,.898,-.174,-1.076,.969,1.380,-1.4316,1.032,.555}, // 2110, петли у нижней кромки стекла
    {.810,.860,-.240,-1.024,.950,1.405,-1.290,.983,.565,.475,.68725}, // 2105
    {.810,.860,-.240,-1.024,.950,1.405,-1.290,.983,.565,.475,.68725}, // 2107
    {.810,.860,-.240,-1.025,.950,1.405,-1.290,.983,.560,.475,.68725}  // 2106
};
static_assert(std::size(Cut)==std::size(Shapes));
static_assert([]{
    for (const auto& S:Shapes)
        if (!(0.<S.Grille && S.Grille<S.LensX && S.LensX<S.Width && 0.<S.LensY && S.LensY<S.Height))
            return false;
    return true;
}());

// Пружина с вязким демпфером. Пластическая вытяжка уменьшает запас хода
// при следующем ударе. Нагрузка приходит через ближайший узел каркаса.
struct Mount
{
    Vec At{},Before{};
    int Index=-1;
    double Speed=0,Travel=0,Set=0,Force=0,Limit=0;
    bool Broken=false;
    void Load(Vec P,double Impulse,double Strength)
    {
        At=P; Limit=Strength;
        if (!Broken) Speed+=Impulse;
    }
    void Step(const PosadkaSoft::Body& Shell,double Dt,double Lever)
    {
        if (Broken) return;
        const auto& Rest=Shell.Rest();
        if (Index<0)
        {
            double Min=1e9;
            for (int I=0;I<int(Rest.size());++I)
            {
                const double Dist=(Rest[I]-At).Squared();
                if (Dist<Min) { Min=Dist; Index=I; }
            }
        }
        const Vec Move=Shell.Positions()[Index]-Rest[Index];
        const double Pull=Norm(Move-Before);
        Before=Move;
        // Перемещение опоры возбуждает пружину вдобавок к инерции панели.
        const double Strain=Travel-Set;
        Force=3600.*Strain+26.*Speed;
        Speed+=(Lever-Force)*Dt;
        Travel+=Speed*Dt+.26*Pull;
        if (Strain>.45*Limit) Set=std::min(.75*Limit,Set+15.*Dt*(Strain-.45*Limit));
        if (Travel>Limit) Broken=true;
    }
};

struct Panel
{
    Mount Joint[4]{};
    Sheet Metal;
    Pose Axis,Lamp;
    Vec LampGuide{};
    double LampInset=0.,LampRatio=1.;
    Vec Center{},Half{},Pivot{},Position{},Velocity{},Omega{},Kick{},HingeArm{};
    double Pitch=0,AnchorPitch=0,Rate=0,Twist=0,Quiet=0,Floor=0,Stiffness=0;
    bool Moving=false,ShortCowl=false;
    Vec Contact{},Skid{},SeatShift{};
    std::array<Vec,120> Support{};
    int Contacts=0;
    double Grind=0;
    Vec Low{},High{},Launch{},MassOffset{};
    Patch Nearby;
    void Bounds()
    {
        Nearby.Remaining=0.;
        if (!Contacts) { Low=Half*(-1.); High=Half; return; }
        Low=High=Support[0];
        for (int J=1;J<Contacts;++J)
        {
            const auto Q=Support[J];
            Low={std::min(Low.X,Q.X),std::min(Low.Y,Q.Y),std::min(Low.Z,Q.Z)};
            High={std::max(High.X,Q.X),std::max(High.Y,Q.Y),std::max(High.Z,Q.Z)};
        }
    }
    void Fit(std::span<const Vec> Skin,const PosadkaDamage::Field* Grid)
    {
        // Фара жёсткая. Для листа запоминаем именно те смещения, которые
        // получит его материал, включая форму уцелевших кромок и загибы.
        std::vector<Vec> Surface;
        Surface.reserve(Skin.size());
        for (auto V:Skin)
        {
            if (Grid)
            {
                const auto D=Grid->At({V.Z*100.,-V.X*100.,V.Y*100.});
                V=V+Vec{-D.Y,D.Z,D.X}*.01;
            }
            Surface.push_back(V-Center);
        }
        const auto Hull=Outline(Surface);
        Contacts=int(std::min(Support.size(),Hull.size()));
        std::copy_n(Hull.begin(),Contacts,Support.begin());
        Bounds();
        // Центр светового пучка не совпадает с центром массы корпуса.
        // Сдвиг опоры компенсируем в позе, чтобы линза не прыгнула.
        if (!Grid && Contacts)
        {
            MassOffset=(Low+High)*.5;
            Position=Position+Axis.Apply(MassOffset);
            for (int J=0;J<Contacts;++J) Support[J]=Support[J]-MassOffset;
            Half=(High-Low)*.5;
            Bounds();
        }
    }
    int Mask() const
    {
        int Bits=0;
        for (int I=0;I<4;++I) if (Joint[I].Broken) Bits|=1<<I;
        return Bits;
    }
    static constexpr double DoorSide(int Id) { return Id%2 ? -1.:1.; }
    // Две разнесённые петли, ответная планка замка. Радиус контакта
    // определяет, какая часть проёма нагружена, в том числе у стыка дверей.
    bool HitClosure(int Model,int Id,Vec P,Vec N,double Speed,double Width,double HalfHeight=0.)
    {
        const auto& H=Cut[Model];
        const double Side=DoorSide(Id);
        const bool Boot=Id==12,Rear=Id>=10;
        const double Z0=Boot ? H.Deck : Rear ? H.Middle:H.Front;
        const double Z1=Boot ? -Shapes[Model].DeckEdge : Rear ? H.Back:H.Middle;
        const double Y0=Boot ? H.Bottom:.205, Y1=Boot ? H.Top:H.Roof;
        if (Speed<2. || !std::isfinite(HalfHeight) || HalfHeight<0.) return false;
        const Vec C{Boot ? 0.:Side*(H.Side-.042),(Y0+Y1)*.5,(Z0+Z1)*.5};
        const Vec R{Boot ? H.DeckHalf:.071,(Y1-Y0)*.5,(Z0-Z1)*.5};
        const Vec Reaction=N;
        const bool Open=Axis.Mode==1;
        const bool Band=!Boot && !Open && HalfHeight>0.;
        double Facing=Boot ? N.Z:-N.X*Side;
        double Overlap=1.;
        if (Open)
        {
            LeafContact Strike;
            if (!Strike.Locate(Local(Id),P,N,Width,Boot,C,R,H.Belt)) return false;
            P=Strike.At;
            N=Strike.Normal;
            Width=Strike.Width;
            Facing=Strike.Facing;
        }
        else
        {
            if (Facing<.17 || (Boot ? std::abs(P.Z-Z1):std::abs(P.X-H.Side*Side))>.42) return false;
            // При неизвестной высоте оставляем прежний допуск на центр
            // удара. У ограниченного контакта учитываем край полосы.
            const double Outside=std::max(Y0-P.Y,P.Y-Y1);
            Overlap=Band ? std::clamp((HalfHeight-Outside)/std::min(.08,2.*HalfHeight),0.,1.) :
                std::clamp(((Boot ? .28:.145)-Outside)/.08,0.,1.);
            const double Dist=std::max(0.,Boot ? std::abs(P.X)-R.X:std::max(Z1-P.Z,P.Z-Z0));
            Overlap*=std::clamp((Width+.16-Dist)/(.16+std::min(.22,Width)),0.,1.);
        }
        const double Along=Boot ? P.X:P.Z;
        const double Closing=(Speed-1.65)*std::abs(Facing)*Overlap;
        if (Closing<=.4) return false;
        Center=C;
        Half=R;
        Pivot=Boot ? Vec{0,Y1,Z0}:Vec{Center.X,H.Belt-.34,Z0-.023};
        const Vec Latch{Center.X,Boot ? H.Bottom+.07:H.Belt-.19,Z1+(Boot ? H.DeckInset : .027)};
        const Vec Pin=Boot ? Vec{H.DeckPin,0,0}:Vec{0,.196,0};
        const auto Local=[&](Vec Anchor)
        {
            const double D=std::max(0.,std::abs((Boot?Anchor.X:Anchor.Z)-Along)-Width);
            const double Share=.49+.51/(1.+8.*D*D);
            if (!Band) return Share;
            // Половина разноса петель задаёт длину передачи прямого
            // импульса вдоль рамки. Смещение самих опор считает Mount.
            const double Gap=std::max(0.,std::abs(Anchor.Y-P.Y)-HalfHeight)/Pin.Y;
            return Share/(1.+Gap*Gap);
        };
        // На петлях больше сечение, чем на язычке. При ударе в замок
        // сминается задний край и разгружается петлевая сторона.
        Joint[0].Load(Latch,Closing*.46*Local(Latch),Boot?.061:.052);
        const double Lower=Local(Pivot-Pin),Upper=Local(Pivot+Pin);
        const double Pull=Closing*(Boot?.307:.285);
        Joint[1].Load(Pivot-Pin,Pull*Lower,Boot?.092:.091);
        Joint[2].Load(Pivot+Pin,Pull*Upper,Boot?.092:.108);
        const double Arm=std::clamp((Z0-P.Z)/(Z0-Z1),.17,1.);
        Stiffness=Closing;
        // Пока цел замок, срабатывает отскок смятого края. После
        // открытия удар снаружи захлопывает дверь, изнутри распахивает.
        const bool Swinging=Open && Joint[0].Broken;
        const double Lever=Boot ? .39:.28*Arm;
        Rate+=Closing*Lever*(Swinging && Facing>0. ? -1.:1.);
        // После открытия момент на ограничителе распределяется в тех же
        // долях, что удар по петлям. Сторона машины задаёт знак поворота.
        Twist=Boot ? std::clamp(P.X,-.8,.8) : (Upper-Lower)/(Upper+Lower);
        Kick=Boot ? Vec{P.X*Closing*.14,.12*Closing,-.09*Closing} :
                    Vec{Side*.09*Closing,.042*Closing,.14*N.Z*Closing};
        if (Swinging)
        {
            Kick=Reaction*(.12*Closing);
            Metal.Press(P,N,Closing,Width);
        }
        Metal.Build(Id,Center,Half,Pivot,H.Belt);
        Moving=true;
        return true;
    }
    // Выступ задел уже поднятый лист. Плечо и скорость берём в точке
    // касания, а не на высоте бампера. Положительный Pitch вращает вокруг -X.
    double HitRaised(Vec P,Vec N,double Closing)
    {
        const auto R=Local(0);
        const Vec Arm=P-R.Origin-R.Apply(Pivot+HingeArm);
        const double Lever=Cross(Arm,R.Right).Dot(N);
        const double Approach=Closing-Rate*Lever;
        if (!(Approach>0.)) return 0.;
        // Удельный момент инерции листа длиной L относительно петель L²/3.
        // Податливое крепление воспринимает поступательную часть импульса.
        const double Inertia=4.*Half.Z*Half.Z/3.;
        const double Impulse=Approach*Inertia/(Inertia+Lever*Lever);
        Rate+=Impulse*Lever/Inertia;
        const double Span=Joint[2].At.X-Joint[1].At.X;
        const double Share=std::clamp(.5+Arm.Dot(R.Right)/Span,0.,1.);
        if (!Joint[1].Broken) Joint[1].Speed+=.10*Impulse*(Joint[2].Broken ? 1.:1.-Share);
        if (!Joint[2].Broken) Joint[2].Speed+=.10*Impulse*(Joint[1].Broken ? 1.:Share);
        Kick=Kick+N*Impulse;
        Moving=true;
        return Approach;
    }
    void Hit(int Model,int Id,Vec P,Vec N,double Speed,double Width)
    {
        if (Axis.Mode>=2) return;
        if (Id>=8) { HitClosure(Model,Id,P,N,Speed,Width); return; }
        const Shape& S=Shapes[Model];
        const double End=Id==2 ? -1. : 1.;
        const double Facing=std::max(0.,-End*N.Z);
        const double ReachZ=Id==2 ? S.RearBumper : Id==1 ? S.FrontBumper : S.Nose;
        const double Offset=std::max(0.,ReachZ-End*P.Z-.25);
        const double Corner=std::clamp(1.-Offset/(Width+.36),0.,1.);
        if (End*P.Z<.65 || Corner==0.) return;
        const double Line=std::max(.0,Speed-1.7)*Corner*(Facing+.72*std::abs(N.X));
        if (Line<=0.) return;
        const double Broad=std::clamp(Width-.14,0.,1.);
        auto Local=[&](double X)
        {
            const double D=std::max(0.,std::abs(P.X-X)-Width);
            return .23+.77/(1.+5.*D*D);
        };
        if (Id>=3)
        {
            // Рассеиватель, решётка и стальная боковина не делят точки
            // сварки. Ближняя фара принимает узкий удар первой.
            const bool Wing=Id>=6,Light=Id<5;
            const int Side=(Id==3||Id==6) ? 1:-1;
            const double Reach=Wing ? S.Width+.055:S.LensX;
            if (Id==5)
            {
                Center={0,S.GrilleHeight,S.GrilleAlong};
                Half=Model==12 ? Vec{S.Grille,.06205,.04853} : Vec{S.Grille,.087,.045};
            }
            else if (Light)
            {
                Center={Side*Reach,S.LensY,S.LensAlong};
                Half={S.LampHalf,.087,.057};
                // Передние уши задают разрыв, а задняя посадка —
                // жёсткий поворот фары при смятии передка.
                if (Model==12 || Model==16)
                {
                    // Ось чашки Matiz и скос перехода с маски на крыло Lanos.
                    LampInset=Model==12 ? S.LensAlong-1.5368 : .08;
                    LampGuide=Model==12 ? Vec{Side*.23,.63,.76} : Vec{Side/1.53,0.,1.};
                }
                else if (Model==4 || Model==10 || Model==18 || Model==19)
                {
                    // У 2110/11/12 задняя стенка блока на 60 мм глубже
                    // стекла (TenFront::Lamp::Housing). Наклон секции
                    // сохраняем, но скос поворотника не задаёт боковой ход.
                    LampInset=Model==4 ? .08 : .06;
                    // Передаточные отношения рычагов оценочные. Ход
                    // ограничен креплением независимо от типа блока.
                    LampRatio=Model==4 ? 1.7 : 1.85;
                    LampGuide=Model==4 ? Vec{Side*.30,.25,1.} : Vec{0.,.30,1.};
                }
                else if (Model==14) LampGuide={Side*.25,.10,1.};
                else if (Model==11)
                {
                    // Задняя стенка блока в 64 мм от стекла (KalinaLights).
                    // Расчётная опора на кронштейне ещё на 16 мм глубже.
                    // Верхняя кромка скользит вперёд и вниз под фланцем крыла.
                    LampInset=.08;
                    LampRatio=1.85;
                    LampGuide={-Side*.10,-.25,1.};
                }
                else if (Model!=3 && Model!=7 && Model!=9)
                {
                    LampInset=Model==15 ? .08 : .05;
                    LampRatio=Model==17 ? 1.7 : 1.;
                    LampGuide={0.,0.,1.};
                }
                if (LampGuide.Z>0.) LampGuide=LampGuide*(1./Norm(LampGuide));
            }
            else
            {
                Center={Side*Reach,(S.Height+.18)*.5,(S.Nose+S.Hinge)*.5};
                Half={.077,(S.Height-.18)*.5,(S.Nose-S.Hinge)*.5};
            }
            for (int J=0;J<4;++J)
            {
                const double Y=J&2 ? .77:-.77;
                const double X=J&1 ? .81:-.81;
                const Vec Bolt=Center+(Wing ? Vec{0,Y*Half.Y,X*Half.Z} : Vec{X*Half.X,Y*Half.Y,0});
                const double Radial=Local(Bolt.X);
                const double Range=std::clamp(1.08-std::abs(Bolt.Z-P.Z)*.53,.35,1.);
                const double Weight=std::clamp(1.-.61*std::abs(P.Y-Bolt.Y),.5,1.);
                Joint[J].Load(Bolt,Line*Radial*Range*Weight*(Light?.51:Wing?.365:.58),
                    Wing ? (X<0?.089:.055) : Light?.067:.058);
            }
            const double Out=Id==5 ? -P.X*.6 : Side*(Wing?.126:.09);
            Kick={Line*(Out+.13*N.X),Line*(Light?.102:.061),Line*(Wing?.043:Id==5?.169:.125)};
            Twist=Id==5?P.X*.73:Side*.72;
            Metal.Build(Id,Center,Half,Pivot,S.Lip);
            Moving=true;
            return;
        }
        if (!Id)
        {
            Pivot={0,S.Height,S.Hinge};
            // Площадки болтов и поперечная ось рычага не совпадают.
            // Плечи в метрах по задней кромке листа и накладке под стеклом.
            // У 2103 и 2106 ось проходит через пальцы без выноса.
            // У остальных рычаг при открытии выводит заднюю отбортовку
            // над щитом передка ещё до отрыва последнего крепления.
            ShortCowl=Model==12 || Model==15;
            HingeArm=(Model==14 || Model==22) ? Vec{} :
                Model==3 ? Vec{0.,0.,-.05} :
                Model==4 ? Vec{0.,0.,-.20} :
                Model==7 ? Vec{0.,-.02,-.09} : Model==9 ? Vec{0.,-.02,-.12} :
                Model==15 ? Vec{0.,.035,-.16} : Model==12 ? Vec{0.,.04,-.18} : Vec{0.,.04,-.12};
            Center={0,(S.Height+S.Lip)*.5,(S.Hinge+S.Nose)*.5};
            Half={S.Width,.055,(S.Nose-S.Hinge)*.5};
            Joint[0].Load({0,S.Lip,S.Nose},Line*.52*Local(0.),.055);
            for(int I=1;I<3;++I)
            {
                const double X=(I==1?-1.:1.)*.77*S.Width;
                Joint[I].Load({X,S.Height,S.Hinge},Line*(.10+.09*Broad)*Local(X),.082);
            }
            // Момент от эксцентричного удара скручивает петли в разные стороны.
            Rate+=Line*Local(0.)*.62;
            if (Axis.Mode==1) Reanchor(Id,Mask());
            Twist=std::clamp(P.X,-.8,.8)*(1.-Broad);
            Stiffness=Line*(.9+.32*Broad);
        }
        else
        {
            const bool Narrow=(Model==1 && Id==1) || Model==14 || Model==20 || Model==21 || Model==22;
            Center={0,Narrow?.45:.35,End*(ReachZ-.105)};
            Half={S.Width+.15,Narrow?.073:.17,.184};
            for (int I=0;I<4;++I)
            {
                const double X=(I%2 ? 1.:-1.)*(I<2?.48:.81);
                const double Share=.19+.26*Local(X);
                Joint[I].Load({X,Center.Y,End*(ReachZ-(I<2?.055:.30))},Line*Share,I<2?.079:.062);
            }
            Twist=std::clamp(P.X,-.8,.8)*(1.-Broad);
            Stiffness=Line;
        }
        Metal.Build(Id,Center,Half,Pivot,S.Lip);
        Kick={(Id?-.27:.19)*Twist*Line+.14*Line*N.X,(Id?.048:.104)*Line,End*(Id?.161:.091)*Line};
        // Удар в угол нагружает одну боковую направляющую сильнее.
        // Когда рвётся последняя опора, отогнутый конец распрямляется
        // вдоль кузова. Учитываем только асимметричную долю нагрузки.
        if (Id==1) Kick.Z+=.056*Line*std::min(1.,2.*std::abs(Twist));
        Moving=true;
    }
    Pose Swing(int Id,int Bits) const
    {
        Pose R;
        R.Mode=Axis.Mode;
        const double Angle=Pitch-AnchorPitch;
        if (Id>=8)
        {
            const bool Boot=Id==12;
            const int Off=((Bits>>1)&1)-((Bits>>2)&1);
            const Vec Pin=Off ? Joint[Off>0?2:1].At:Pivot;
            if (Boot) R.Spin({1,0,0},Angle);
            else R.Spin({0,1,0},-DoorSide(Id)*Angle);
            if (Off) R.Spin({0,0,1},.32*Angle*Off*(Boot?1.:DoorSide(Id)));
            R.Origin=Pin-R.Apply(Pin);
        }
        else if (!Id)
        {
            R.Spin({1,0,0},-Angle);
            const int Diff=((Bits>>2)&1)-((Bits>>1)&1);
            R.Spin({0,0,1},Angle*(.13*Diff+.12*Twist));
            Vec Pin=Pivot+HingeArm; Pin.X=-Diff*.54;
            // При прямом креплении 2103 и 2106 ненагруженные пальцы
            // неподвижны. Когда опоры вытягиваются, гнётся и кронштейн.
            if (HingeArm.Z==0.)
            {
                const double Lift=.5*(std::max(Joint[1].Travel,Joint[1].Set)+std::max(Joint[2].Travel,Joint[2].Set));
                Pin=Pin+Vec{0.,.04,-.12}*(Lift/std::hypot(Lift,.018));
            }
            R.Origin=Pin-R.Apply(Pin);
        }
        else
        {
            int Held=0;
            Vec Pin;
            for(int J=0;J<4;++J) if(!(Bits&(1<<J))) { Pin=Pin+Joint[J].At; ++Held; }
            if(Held) Pin=Pin*(1./Held); else Pin=(Id==3 || Id==4) ? Pivot:Center;
            double Sag=Angle;
            if (Id>=6)
            {
                // От передней пары остались пустые отверстия, задняя
                // пара у стойки ещё держит лист. Свободный поворот — лишь
                // вокруг вертикали. Поперечный ограничен податливостью
                // кронштейнов, включая общее оседание. Для каждого болта
                // смещение ограничено сверху суммой дуги и переноса.
                if (Bits==0b1010)
                {
                    const double Arm=.5*Norm(Joint[2].At-Joint[0].At);
                    const double Limit=std::min(Joint[0].Limit,Joint[2].Limit)/(.55*Arm+.054);
                    const double Excess=std::abs(Angle)-.25*Limit;
                    if (Excess>0.)
                        Sag=std::copysign(.25*Limit+Excess/(1.+Excess/(.05*Limit)),Angle);
                }
                R.Spin({0,1,0},Twist*Angle*1.14);
                R.Spin({1,0,0},.55*Sag);
            }
            else
            {
                R.Spin({0,0,1},Angle*std::clamp(Pin.X*2.,-1.,1.));
                R.Spin({1,0,0},(Id==2?-1.:1.)*.68*Angle);
            }
            R.Origin=Pin-R.Apply(Pin)+Vec{0,-.054*Sag,0};
        }
        PosadkaLampPose::Compose(R,Axis);
        return R;
    }
    void Reanchor(int Id,int Previous)
    {
        Axis=Swing(Id,Previous);
        AnchorPitch=Pitch;
    }
    Pose Local(int Id) const
    {
        if (!Axis.Mode) return (Id==3 || Id==4) ? Lamp:Axis;
        Pose R=Swing(Id,Mask());
        if (!Id || Id>=8) R.Origin=R.Origin+SeatShift;
        // У короткого передка нижняя полка щита уходит под мотор.
        // Петли опираются на верхнюю полку. Компенсируем оседание
        // нижних узлов один раз за позу, вне повторной смены оси.
        if (!Id && ShortCowl)
        {
            const Vec Drift=(Joint[1].Before+Joint[2].Before)*.5;
            // При смятии полки продольный ход после первых 20 мм
            // поворачивает рычаг вверх с отношением плеч 1:2.
            R.Origin.Y+=std::clamp(std::max(-Drift.Y,-.5*Drift.Z-.01),0.,.16);
        }
        if (Id==3 || Id==4) PosadkaLampPose::Compose(R,Lamp);
        return R;
    }
    void Release(int Id,const Frame& F)
    {
        Pose L=Local(Id);
        PosadkaLampPose::Compose(L,F.Bank);
        const auto Direction=[&](Vec V){return Turn(F.Bank.Apply(V),-F.Yaw);};
        Axis=L;
        Axis.Mode=2;
        Axis.Spin({0,1,0},-F.Yaw);
        Position=F.Place()+Turn(L.Origin+L.Apply(Center),-F.Yaw);
        Velocity=Vec{-F.Vy,F.Vz,F.Vx}+Direction(Kick);
        Omega=Direction(Id ? Vec{Id==1?3.7:-3.7,3.8*Twist,2.2*Twist} :
            Vec{-.54*Rate,2.8*Twist,3.6*Twist});
        if (Id>=8)
        {
            const Vec W=Id==12 ? Vec{Rate,Twist,0}:Vec{0,-DoorSide(Id)*Rate,0};
            Omega=Direction(W);
            Velocity=Velocity+Cross(Omega,Turn(L.Apply(Center-Pivot),-F.Yaw));
        }
        const Vec Spin=Direction({0,0,F.RollRate})+Vec{0,-F.YawRate,0};
        Velocity=Velocity+Cross(Spin,Position-F.Place()-Turn(F.Bank.Origin,-F.Yaw));
        Omega=Omega+Spin;
        Floor=F.Z;
        Launch=F.Place()+Turn(F.Bank.Origin,-F.Yaw)+Direction({0,.55,0});
        Bounds();
    }
    Vec ArmAt(int I) const
    {
        return Axis.Apply(Contacts ? Support[I] :
            Vec{I&1?Half.X:-Half.X,I&2?Half.Y:-Half.Y,I&4?Half.Z:-Half.Z});
    }
    // Импульс меняет и поступательное, и вращательное движение.
    // Трение считаем после нормальной реакции и ограничиваем импульсом
    // до остановки, чтобы точка не начинала скользить в обратную сторону.
    static constexpr double Clearance=.012,PinchGap=.0002;
    // На полноразмерном листе компенсируем разреженность точек.
    // Для внешней оболочки маленькой детали запас уже входит в её форму.
    double ContactGap=Clearance;
    // У короткой преграды плоскость контакта заканчивается у кромки.
    // Фильтр действует только на ту же грань, не на асфальт под ней.
    struct Edge
    {
        Plane Face,Limit;
        bool Applies(const Plane& Other) const
        {
            return std::abs(Other.Normal.Dot(Face.Normal))>.995 &&
                   std::abs((Other.At-Face.At).Dot(Face.Normal))<.01;
        }
        bool Outside(Vec V) const { return (V-Limit.At).Dot(Limit.Normal)<0.; }
    };
    double Resolve(const Plane& Surface,const Edge* Border=nullptr)
    {
        const Vec N=Surface.Normal;
        const bool Clipped=Border && Border->Applies(Surface);
        const double Distance=(Position-Surface.At).Dot(N)-ContactGap;
        double Depth=0.;
        const double Inv=3./std::max(.0004,Half.Squared());
        for (int J=0;J<(Contacts?Contacts:8);++J)
        {
            const Vec Arm=ArmAt(J);
            const double Gap=-Distance-Arm.Dot(N);
            if (Gap<0. || (Clipped && Border->Outside(Position+Arm))) continue;
            Depth=std::max(Depth,Gap);
            const double Into=(Velocity+Cross(Omega,Arm)).Dot(N);
            if (Into>=0.) continue;
            const Vec Lever=Cross(Arm,N);
            const double Push=-(Into<-.9?1.26:1.)*Into/(1.+Inv*Lever.Squared());
            Velocity=Velocity+N*Push;
            Omega=Omega+Lever*(Push*Inv);
            const Vec After=Velocity+Cross(Omega,Arm);
            const Vec Slip=After-N*After.Dot(N);
            const double Speed=Norm(Slip);
            if (Speed<1e-9) continue;
            const double Work=Speed*Push;
            if (Work>Grind)
            {
                Grind=Work;
                Contact=Position+Arm+N*Gap;
                Skid=Slip;
            }
            const Vec Tangent=Slip*(1./Speed);
            const Vec Roll=Cross(Arm,Tangent);
            const double Brake=std::min(.57*Push,Speed/(1.+Inv*Roll.Squared()));
            Velocity=Velocity-Tangent*Brake;
            Omega=Omega-Roll*(Brake*Inv);
        }
        Position=Position+N*Depth;
        return Depth;
    }
    bool Launched=false,Grounded=false;
    unsigned RestingOn=0;
    void Wake()
    {
        Moving=true;
        Axis.Mode=2;
        Quiet=0.;
        RestingOn=0;
        Nearby.Remaining=0.;
        Velocity=Omega={};
    }
    void Fly(double Dt,const Scene* World=nullptr,bool Coupled=false,const Edge* Border=nullptr)
    {
        if (World)
        {
            if (Nearby.First && !Contacts) Bounds();
            const Vec Hub=Position+Axis.Apply((Low+High)*.5);
            const Vec Expected=Nearby.Origin+Nearby.Motion*(1./30.-Nearby.Remaining);
            if (Nearby.Remaining<1.e-8 || (Hub-Expected).Squared()>.08*.08)
                Nearby.Sample(*World,Launch,Position,Velocity,Omega,Axis,Low,High);
            Nearby.Remaining-=Dt;
        }
        Velocity.Y-=9.81*Dt;
        Velocity=Velocity*(1.-.19*Dt);
        Omega=Omega*(1.-.27*Dt);
        Position=Position+Velocity*Dt;
        const double RateNow=Norm(Omega);
        if (RateNow>1e-8) Axis.Spin(Omega*(1./RateNow),RateNow*Dt);
        Launched=true;
        Grounded=Constrain(World!=nullptr,Border);
        if (!Coupled) Settle(Dt,Grounded);
    }
    bool Constrain(bool Street,const Edge* Border=nullptr)
    {
        if (!Street) return Resolve({{0,Floor,0},{0,1,0}})>0.;
        bool Touched=false;
        for (int J=0;J<Nearby.Count;++J)
        {
            const auto& Face=Nearby.Faces[J];
            if (Resolve(Face,Border)>0. && Face.Normal.Y>.60) Touched=true;
        }
        return Touched;
    }
    // При зажиме между стеной и бампером поправка глубины может
    // поднять край над дорогой на долю мм. Учитываем только точки,
    // которые на следующем подшаге снова войдут в контакт с дорогой.
    bool PressingRoad(double Dt) const
    {
        if (Nearby.Count<2) return false;
        const auto& Face=Nearby.Faces[0];
        if (Face.Normal.Y<=.60) return false;
        const double Distance=(Position-Face.At).Dot(Face.Normal)-ContactGap;
        for (int J=0;J<(Contacts?Contacts:8);++J)
        {
            const Vec Arm=ArmAt(J);
            const double Gap=Distance+Arm.Dot(Face.Normal);
            if (Gap>PinchGap) continue;
            const double Into=(Velocity+Cross(Omega,Arm)).Dot(Face.Normal);
            if (Into<0. && Gap+Into*Dt<=0.) return true;
        }
        return false;
    }
    void Settle(double Dt,bool Supported)
    {
        if (Supported) Omega=Omega*(1.-std::min(1.,Dt*6.));
        // Порог относится к скорости кромки, в том числе на маленькой фаре.
        const double Radius2=std::max(.01,Half.Squared());
        Quiet=Supported && Velocity.Squared()+Omega.Squared()*Radius2<.012 ? Quiet+Dt:0.;
        // Вне загруженной карты отделившийся предмет не должен бесконечно
        // будить машину. У стены без опоры внизу обычный сон запрещён.
        if (Quiet>.18 || Position.Y<Floor-40.) { Axis.Mode=3; Moving=false; }
    }
    void Step(int Id,double Dt,const PosadkaSoft::Body& Shell,const Frame& F,const Scene* World=nullptr)
    {
        if (!Moving) return;
        if (Axis.Mode==2) { Fly(Dt,World && !World->Flat()?World:nullptr,World!=nullptr); return; }
        if (Id==3 || Id==4)
        {
            PosadkaLampPose::Fit(Lamp,Center-Vec{0.,0.,LampInset},Half,Shell);
            // Податливость ушей позволяет жёсткому блоку скользить
            // по наклонному гнезду до разрыва. После 5 мм свободного
            // хода проектируем смятие на направляющую без растяжения.
            if (LampGuide.Z>0.)
            {
                const Vec Shift=Lamp.Origin+Lamp.Apply(Center)-Center;
                const double Slide=std::clamp((-Shift.Z-.005)*LampGuide.Z*LampRatio,0.,Joint[0].Limit);
                Lamp.Origin=Lamp.Origin+LampGuide*Slide;
            }
            // Запоминаем ось подвеса перед разрывом последней опоры.
            Vec Pin{};
            int Pins=0;
            for (const auto& M:Joint) if (!M.Broken) { Pin=Pin+M.At; ++Pins; }
            if (Pins) Pivot=Pin*(1./Pins);
        }
        const int Count=Id && Id<8 ? 4:3;
        const int Previous=Mask();
        int Held=Count;
        for(int I=0;I<Count;++I)
        {
            auto& M=Joint[I];
            const double Torque=(!Id || Id>=8) && I && Pitch>.44 ?
                std::max(0.,(Pitch-.44)*Stiffness*32.*(1.+(I==1?-1.:1.)*Twist)) : 0.;
            M.Step(Shell,Dt,Torque);
            if (M.Broken) --Held;
        }
        if (Held==Count)
        {
            if (!Shell.Active()) { Moving=false; Rate=0.; }
            return;
        }
        // Новая ось проходит через уцелевшие опоры в текущей позе.
        // Уже пройденный угол вокруг неё заново не поворачиваем.
        if (Axis.Mode==1 && Previous!=Mask()) Reanchor(Id,Previous);
        Axis.Mode=1;
        if (!Id && Joint[0].Broken)
        {
            Rate-=(1.7*Rate+9.*std::cos(Pitch)+95.*std::max(0.,Pitch-1.05))*Dt;
            Pitch+=Rate*Dt;
            if (Pitch<.14 && Rate<0) { Pitch=.14; Rate=0; }
        }
        if (Id>=8)
        {
            // Возврат ограничителя, вес крышки и упор в конце хода.
            if (Joint[0].Broken)
            {
                const bool Boot=Id==12;
                const double Stop=Boot?1.23:1.12;
                const double Torque=Boot ? -8.7*std::cos(Pitch):-1.6*Pitch;
                Rate+=(Torque-3.1*Rate-230.*std::max(0.,Pitch-Stop))*Dt;
                Pitch+=Rate*Dt;
                if (Pitch<.05 && Rate<0.) { Pitch=.05; Rate=0.; }
            }
            if (!Held) Release(Id,F);
            else if (!Shell.Active() && (!Joint[0].Broken || (std::abs(Rate)<.015 && Pitch<.07))) Moving=false;
            return;
        }
        if (Id)
        {
            Rate+=(11.-42.*Pitch-5.*Rate)*Dt;
            Pitch+=Rate*Dt;
        }
        if (!Held) Release(Id,F);
        else if (!Shell.Active() && std::abs(Rate)<.02 && (Id || Pitch<=.14 || !Joint[0].Broken)) Moving=false;
    }
};

struct Spark
{
    double X=0,Y=0,Z=0,Vx=0,Vy=0,Vz=0,Life=0,Heat=0;
    bool AtWheel=false;
    double RoadZ=0.;
    bool AtBody=false;
    double SlopeX=0.,SlopeY=0.;
};
class Rack
{
public:
    static constexpr int Count=13;
private:
    // Сетка каждой детали содержит узлы и связи. Семь машин в Bodies
    // иначе занимали бы весь стек игрового потока на Windows.
    std::vector<Panel> Parts=std::vector<Panel>(Count);
    PosadkaDamage::Field Snap[Count];
    // Створки, разгруженные в один момент, делят исходную форму каркаса.
    // Собственные колебания листов ещё продолжаются после разрыва.
    struct Snapshot
    {
        PosadkaDamage::Field Image;
        std::once_flag Ready;
        const PosadkaDamage::Field& Read(const PosadkaDamage::Field* Rendered=nullptr)
        {
            // Несколько створок и копии машины могут делить один снимок.
            std::call_once(Ready,[&]{ if (Image.Texels.empty()) Image.Materialize(Rendered); });
            return Image;
        }
    };
    struct Detached
    {
        std::shared_ptr<Snapshot> Source;
        std::vector<Vec> Skin;
        double Remaining=0.;
    } Free[Count];
    double Age=0;
    unsigned Seed=35,Cursor=0;
    unsigned SlideSeed=35,SlideCursor=0;
    double SlideLife=0.;
    int ModelId=0;
    double Debris=0.,Pending=0.;
    Vec Source{},Direction{},Rubbing{};
    double NextSpark=0.;
    // Свободные кузовные детали одной машины. Массы в кг — оценка
    // для навесного оборудования легкового автомобиля, без массы рамы.
    static constexpr double Kg[Count]={14.,6.5,6.5,2.1,2.1,1.2,4.5,4.5,26.,26.,23.,23.,22.};
    using Hull=PosadkaContact::Hull;
    std::vector<Hull> Bodies;
    Frame Previous{};
    std::array<LeafTrail,5> Trails{};
    HoodSlide HoodContact;
    // Пока идёт первый удар, кузов ещё прожимает металл. Для нового
    // удара нужен последний такт до него, включая старые потёртости.
    // Один набор позиций на машину, без копии поля на каждом шаге.
    struct LeafFrame
    {
        unsigned Clear=0;
        bool Ready=false,Raised=false,Sampled=false;
        std::vector<Vec> HoodSkin;
        PosadkaDamage::Field Projector;
        std::vector<Vec> Points;
        PosadkaDamage::Point Pads[4][2]{};
    } LastSeat;
    bool PrepareSeat(const PosadkaSoft::Body& Shell)
    {
        if (LastSeat.Ready) return true;
        if (!LastSeat.Projector.InitSites(Shell.Rest())) return false;
        LastSeat.Projector.CopyScratches(Wear);
        LastSeat.Ready=true;
        return true;
    }
    // После промаха новый ход щита передка переносит лист целиком.
    // Отсчёт от сохранённой формы оставляет исходную посадку рычагов.
    void FollowHinges(const PosadkaSoft::Body& Shell)
    {
        auto& Lid=Parts[0];
        Point Sites[2],Body[2];
        for (int J=0;J<2;++J)
        {
            const auto V=Lid.Joint[J+1].At;
            Sites[J]={100.*V.Z,-100.*V.X,100.*V.Y};
        }
        if (!LastSeat.Projector.SampleStruts(Shell.Positions(),Sites,Body)) return;
        const auto& Saved=Free[0].Source->Read();
        int Pins=0;
        Vec Shift{};
        for (int J=0;J<2;++J)
        {
            if (Lid.Joint[J+1].Broken) continue;
            const auto D=Body[J]-Saved.At(Sites[J]);
            Shift=Shift+Vec{-D.Y,D.Z,D.X};
            ++Pins;
        }
        if (Pins) Lid.SeatShift=Shift*(.01/Pins);
    }
    void Remember(const PosadkaSoft::Body& Shell,const Scene* World)
    {
        LastSeat.Clear=0;
        LastSeat.Raised=false;
        for (int I=8;I<Count;++I)
        {
            auto& Part=Parts[I];
            if (Part.Axis.Mode!=1 || !Part.Joint[0].Broken) continue;
            auto& Field=LastSeat.Projector;
            if (!PrepareSeat(Shell)) return;
            const auto R=Part.Swing(I,Part.Mask());
            // Крышка вращается вокруг закреплённой поперечной оси
            // у стекла или крыши. Боковые двери следуют за стойкой.
            if (I!=12)
            {
                // Обе площадки задают перенос листа целиком. Компенсируем
                // поворот вокруг исходных осей при смещении стоек. Не тянем
                // свободную кромку вглубь вслед за сминающимся проёмом.
                Point Sites[2],Body[2];
                for (int J=0;J<2;++J)
                {
                    const auto V=Part.Joint[J+1].At;
                    Sites[J]={100.*V.Z,-100.*V.X,100.*V.Y};
                }
                if (!Field.SampleStruts(Shell.Positions(),Sites,Body)) return;
                int Pins=0;
                Vec Shift{};
                const auto Local=[](Point P){return Vec{-P.Y,P.Z,P.X}*.01;};
                for (int J=0;J<2;++J)
                {
                    if (Part.Joint[J+1].Broken) continue;
                    // До контакта запоминаем только две точки листа.
                    // Поворот петель не запрашивает всю текстуру.
                    auto& Pad=LastSeat.Pads[I-8][J];
                    if (!Free[I].Source) Pad=Body[J];
                    Shift=Shift+Local(Sites[J]+Body[J])-R.Origin-R.Apply(Local(Sites[J]+Pad));
                    ++Pins;
                }
                if (Pins) Part.SeatShift=Shift*(1./Pins);
            }
            if (Free[I].Source) continue;
            const Vec Latch=Part.Joint[0].At;
            const Vec Travel=R.Origin+R.Apply(Latch)-Latch;
            // Язычок вышел за толщину листа с отбортовкой.
            if (Travel.Squared()>.15*.15) LastSeat.Clear|=1u<<I;
        }
        const auto& Lid=Parts[0];
        if (Lid.Axis.Mode==1 && Lid.Joint[0].Broken)
        {
            if (Free[0].Source) FollowHinges(Shell);
            const auto R=Lid.Local(0);
            const auto Latch=Lid.Joint[0].At;
            if ((R.Origin+R.Apply(Latch)-Latch).Y>.15)
            {
                if (World && !LastSeat.Sampled)
                {
                    LastSeat.HoodSkin=World->Skin(0);
                    LastSeat.Sampled=true;
                }
                LastSeat.Raised=!LastSeat.HoodSkin.empty() && PrepareSeat(Shell);
            }
        }
        if (LastSeat.Clear || (LastSeat.Raised && !Free[0].Source)) LastSeat.Points=Shell.Positions();
    }
    // Проверяем, отделён ли поднятый лист от преграды по высоте или
    // по нормали к измеренной грани. Учитываем вмятины и ход петель.
    // Без выборки из пакета уверенно исключить контакт нельзя.
    bool BelowHood(double Top,const PosadkaDamage::Field* Rendered,const HoodFace* Face,Vec Inward,double Speed)
    {
        if (!LastSeat.Raised || Parts[0].Axis.Mode!=1) return false;
        auto Saved=Free[0].Source;
        if (!Saved)
        {
            Saved=std::make_shared<Snapshot>();
            if (!Saved->Image.CaptureSites(LastSeat.Projector,LastSeat.Points)) return false;
        }
        const auto R=Parts[0].Local(0);
        HoodFootprint Patch;
        const auto Test=[&](const auto& At)
        {
            bool Above=true;
            bool Ahead=Face && Face->Covered && std::abs(Face->Normal.Squared()-1.)<.001;
            bool Diagonal=Ahead;
            for (const auto V:LastSeat.HoodSkin)
            {
                const auto D=At({100.*V.Z,-100.*V.X,100.*V.Y});
                const Vec P=R.Origin+R.Apply(V+Vec{-D.Y,D.Z,D.X}*.01);
                // Запас больше диагонали ячейки SampleSkin (22 мм) с округлением.
                Above=Above && P.Y>Top+.05;
                // Нижняя кромка у петель может быть ниже ограждения, но
                // находиться позади носа. Проверяем весь лист по одной оси,
                // оставляя ещё 3 см податливости у фронта. Разные вершины
                // по разные стороны угла не доказывают зазор треугольника.
                if (Ahead || Diagonal)
                {
                    const double Gap=(P-Face->At).Dot(Face->Normal);
                    Ahead=Ahead && Gap>.08;
                    // У верхнего ребра проверяем наклонную плоскость
                    // с суммой обоих запасов и минимумом 5 см до грани.
                    Diagonal=Diagonal && Gap>.05 && Gap+P.Y-Top>.13;
                }
                if (!Above && !Ahead && !Diagonal) return false;
                if (Above && Face) Patch.Consider(*Face,P);
            }
            return true;
        };
        if (!ProbeHood(Saved->Read(Rendered),Test)) return false;
        // Передок больше не давит на лист через воздух. Усилия от рамы
        // по-прежнему передаются через живые петли в Mount::Step.
        Free[0].Source=Saved;
        // Балка проходит снизу. Стойка той же грани может выступать
        // выше в другом сечении. Отдельный импульс получает только лист.
        Vec Touch;
        if (Face && Face->Covered && Patch.Find(*Face,Touch))
        {
            const double Closing=Speed*Inward.Dot(Face->Normal);
            const double Approach=Parts[0].HitRaised(Touch,Face->Normal,Closing);
            HoodContact.Start(Face->Confirmed,std::min(Closing,Approach));
        }
        return true;
    }
    void Isolate(unsigned Mask)
    {
        Mask&=LastSeat.Clear;
        if (!Mask) return;
        auto Saved=std::make_shared<Snapshot>();
        if (!Saved->Image.CaptureSites(LastSeat.Projector,LastSeat.Points)) return;
        for (int I=8;I<Count;++I)
            if (Mask&(1u<<I)) Free[I].Source=Saved;
        LastSeat.Clear&=~Mask;
    }
    void FollowHood(const Frame& F,const Scene* World,double Dt)
    {
        if (!HoodContact.Active()) return;
        if (!World || !LastSeat.Raised || Parts[0].Axis.Mode!=1 || !Free[0].Source)
        {
            HoodContact.Leave();
            return;
        }
        auto R=Parts[0].Local(0);
        PosadkaLampPose::Compose(R,F.Bank);
        R.Origin=F.Place()+Turn(R.Origin,-F.Yaw);
        R.Spin({0,1,0},-F.Yaw);
        HoodContact.Follow(*World,Dt,R,[&](const auto& Visit)
        {
            return ProbeHood(Free[0].Source->Read(),[&](const auto& At)
            {
                for (const auto V:LastSeat.HoodSkin)
                {
                    const auto D=At({100.*V.Z,-100.*V.X,100.*V.Y});
                    Visit(V,V+Vec{-D.Y,D.Z,D.X}*.01);
                }
                return true;
            });
        });
    }
    void SweepLeaves(const Scene& World,const Frame& F,double Dt)
    {
        const auto Back=[&](Vec N)
        {
            const Vec V=Turn(N,F.Yaw);
            return Vec{V.Dot(F.Bank.Right),V.Dot(F.Bank.Up),V.Dot(F.Bank.Forward)};
        };
        for (int I=8;I<Count;++I)
        {
            auto& Part=Parts[I];
            auto& Trail=Trails[I-8];
            if (Part.Axis.Mode!=1 || !Part.Moving || !Part.Joint[0].Broken)
            {
                Trail.Ready=false;
                continue;
            }
            const auto& H=Cut[ModelId];
            const Pose R=Part.Local(I);
            const auto BodyPoint=[&](Vec V){ return R.Origin+R.Apply(V); };
            const auto Place=[&](Vec V){return F.Place()+Turn(F.Bank.Origin+F.Bank.Apply(BodyPoint(V)),-F.Yaw);};
            const auto Strike=[&](Vec V,Vec N,double Speed)
            {
                if (!Part.HitClosure(ModelId,I,BodyPoint(V),N,Speed,.045)) return false;
                Isolate(1u<<I);
                return true;
            };
            const Vec C=Part.Center,B=Part.Half;
            const double Edge=C.Z-B.Z+.032;
            if (I==12)
            {
                const double Low=H.Bottom+.05,Side=B.X-.046;
                const double Bend=H.Top<=H.Belt+.25 ? H.Top-.06:H.Belt;
                const Vec Points[]={{Side,Low,Edge},{-Side,Low,Edge},{0.,Low,Edge},
                                    {0.,(Bend+H.Top)*.5,C.Z}};
                Trail.Sweep(World,Dt,Points,Place,Back,Strike);
            }
            else
            {
                const Vec Points[]={{C.X,.27,Edge},{C.X,.57,Edge},{C.X,H.Belt-.03,Edge},
                                    {C.X,.57,C.Z}};
                Trail.Sweep(World,Dt,Points,Place,Back,Strike);
            }
        }
    }
    // Сравниваем с последней обработанной позой, чтобы заметить и
    // медленный откат. Скорость при телепорте из координат не выводим.
    bool Moved(const Frame& F) const
    {
        return (F.Place()-Previous.Place()).Squared()>.000025 ||
            std::abs(F.Yaw-Previous.Yaw)>.003 ||
            (F.Bank.Origin-Previous.Bank.Origin).Squared()>.000025 ||
            (F.Bank.Up-Previous.Bank.Up).Squared()>.000009 ||
            (F.Bank.Forward-Previous.Bank.Forward).Squared()>.000009;
    }

    static void Chassis(Hull& H,const PosadkaSoft::Body& Shell,const Frame& F)
    {
        const auto& Points=Shell.Positions();
        H.Position=F.Place()+Turn(F.Bank.Origin,-F.Yaw);
        H.Velocity={-F.Vy,F.Vz,F.Vx};
        H.Omega=Turn(F.Bank.Forward*F.RollRate,-F.Yaw)+Vec{0,-F.YawRate,0};
        H.InverseMass=H.InverseInertia=0.;
        H.Count=0;
        H.Interior={};
        Pose Basis=F.Bank;
        Basis.Spin({0,1,0},-F.Yaw);
        // Края силовых сечений, включая середину смятой передней
        // и задней поперечин. Штамповки и бамперы в эту опору не входят.
        for (int Z:{0,1,4,6,8,11,13,15,18,19})
            for (int Y:{0,2,4})
                for (int X:{0,3,6})
                {
                    const Vec P=Points[(Z*5+Y)*7+X];
                    H.Add(Basis.Apply(P));
                }
    }
    void Interact(const PosadkaSoft::Body& Shell,const Frame& F,double Dt,bool Street,bool CheckRest)
    {
        int Index[Count],Used=0;
        bool ActivePart=false;
        for (int I=0;I<Count;++I)
        {
            const auto& Part=Parts[I];
            if (Part.Axis.Mode<2 || !Part.Launched || Part.Position.Y<Part.Floor-40.) continue;
            Index[Used++]=I;
            ActivePart|=Part.Moving;
        }
        if (!Used || (!ActivePart && !CheckRest)) return;
        if (Bodies.empty()) Bodies.resize(Count+1);
        auto& Base=Bodies[Count];
        Chassis(Base,Shell,F);
        const auto Mass=[&](int I)
        {
            auto& H=Bodies[I];
            const auto& P=Parts[I];
            H.InverseMass=P.Moving ? 1./Kg[I]:0.;
            H.InverseInertia=3.*H.InverseMass/std::max(.0004,P.Half.Squared());
        };
        for (int J=0;J<Used;++J)
        {
            const int I=Index[J];
            auto& P=Parts[I];
            auto& H=Bodies[I];
            H.Count=0;
            H.Interior={};
            H.Supports=0;
            H.Position=P.Position;
            H.Velocity=P.Moving ? P.Velocity:Vec{};
            H.Omega=P.Moving ? P.Omega:Vec{};
            Mass(I);
            for (int K=0;K<(P.Contacts ? P.Contacts:8);++K) H.Add(P.ArmAt(K));
        }
        unsigned Moving=CheckRest ? 1u<<Count:0;
        const auto Wake=[&](int I)
        {
            if (I==Count || Parts[I].Moving) return;
            Parts[I].Wake();
            Moving|=1u<<I;
            Mass(I);
        };
        const auto Pair=[&](int I,int Other)
        {
            auto& A=Bodies[I];
            auto& B=Bodies[Other];
            PosadkaContact::Touch Hit;
            if (!PosadkaContact::Contact(A,B,Hit)) return;
            const Vec Relative=A.Speed(Hit.At-A.Position)-B.Speed(Hit.At-B.Position);
            if (Relative.Dot(Hit.Normal)>.32 || Hit.Depth>.006)
            {
                Wake(I);
                Wake(Other);
            }
            if (Hit.Normal.Y<-.13) A.Supports|=1u<<Other;
            if (Hit.Normal.Y> .13) B.Supports|=1u<<I;
            PosadkaContact::Resolve(A,B,Hit,Dt);
        };
        for (int J=0;J<Used;++J)
        {
            const int I=Index[J];
            if (Parts[I].Moving || CheckRest) Pair(I,Count);
            for (int K=0;K<J;++K)
                if (Parts[I].Moving || Parts[Index[K]].Moving) Pair(I,Index[K]);
            if (Parts[I].Moving) Moving|=1u<<I;
        }
        // Если уехала машина или выбита нижняя деталь, просыпается
        // вся зависящая от этой опоры стопка, включая верхние листы.
        unsigned Before;
        do
        {
            Before=Moving;
            for (int J=0;J<Used;++J)
                if (Parts[Index[J]].RestingOn&Moving) Wake(Index[J]);
        } while (Moving!=Before);
        for (int J=0;J<Used;++J)
        {
            const int I=Index[J];
            auto& P=Parts[I];
            if (!P.Moving) continue;
            const auto& H=Bodies[I];
            // Поджатый к дороге лист может получать от соседней детали
            // поправку положения без импульса. Учитываем сопротивление
            // при таком контакте, исключая микроперемещения до 0,2 мм.
            const bool Pressed=(P.Position-H.Position).Squared()>Panel::PinchGap*Panel::PinchGap;
            P.Position=H.Position;
            P.Velocity=H.Velocity;
            P.Omega=H.Omega;
            P.Grounded=P.Constrain(Street) || P.Grounded || (Street && Pressed && P.PressingRoad(Dt));
            // Внизу нужен контакт с дорогой, кузовом или уже лежащей
            // деталью. Две летящие рядом панели не могут уснуть в воздухе.
            const unsigned Stable=H.Supports&~Moving;
            if ((Stable || (P.Grounded && Pressed)) && P.Velocity.Squared()+P.Omega.Squared()*P.Half.Squared()<.09)
            {
                // Сопротивление качению у края и микроскольжение в зажиме.
                const double Brake=1.-std::min(1.,Dt*72.);
                P.Velocity=P.Velocity*Brake;
                P.Omega=P.Omega*Brake;
            }
            P.Settle(Dt,P.Grounded || Stable);
            if (!P.Moving && !P.Grounded) P.RestingOn=Stable;
        }
    }
    static void Scatter(Spark& S,Vec Location,Vec V,double Work,bool AtWheel,unsigned& State,bool Sliding=false)
    {
        const auto Random=[&State]()
        {
            State=State*1664525u+1013904223u;
            return (State>>8)*(1./16777216.);
        };
        const double Speed=1.+Random()*std::min(6.,Work*.56);
        // Для нового источника явно задаём порядок выборок и на MSVC.
        // Старые эффекты сохраняют порядок своего компилятора.
        Vec D;
        if (Sliding)
        {
            const Vec ScatterDir{Random()-.5,.69*Random(),Random()-.5};
            D=V*(.23+.59*Random())+ScatterDir*Speed;
        }
        else D=V*(.23+.59*Random())+Vec{Random()-.5,.69*Random(),Random()-.5}*Speed;
        S={Location.Z,-Location.X,Location.Y,D.Z,-D.X,D.Y,.075+.24*Random(),.61+.39*Random(),AtWheel,Location.Y};
    }
    void Emit(Vec Location,Vec V,double Work,bool AtWheel=false)
    {
        const int BurstCount=std::clamp(int(Work*1.6),1,26);
        for (int K=0;K<BurstCount;++K)
        {
            auto& S=Sparks[Cursor++%Sparks.size()];
            Scatter(S,Location,V,Work,AtWheel,Seed);
            Debris=std::max(Debris,S.Life);
        }
    }
    void StepParticles(double Dt,double BaseZ)
    {
        SlideLife=std::max(0.,SlideLife-Dt);
        for(auto& S:Sparks) if(S.Life>0.)
        {
            S.Life-=Dt;
            S.Heat*=std::max(0.,1.-2.5*Dt);
            S.Vz-=12.*Dt;
            S.X+=Dt*S.Vx; S.Y+=Dt*S.Vy; S.Z+=Dt*S.Vz;
            if (S.AtBody) S.RoadZ+=Dt*(S.SlopeX*S.Vx+S.SlopeY*S.Vy);
            const double Floor=(S.AtWheel || S.AtBody) ? S.RoadZ : BaseZ+.012;
            if (S.Z<Floor)
            {
                S.Z=Floor;
                if (S.AtBody)
                {
                    const double Approach=S.Vz-S.SlopeX*S.Vx-S.SlopeY*S.Vy;
                    // Потери на слабых повторных касаниях зависят от
                    // скорости сближения, а не от числа подшагов.
                    const double Norm2=1.+S.SlopeX*S.SlopeX+S.SlopeY*S.SlopeY;
                    S.Heat*=1.-.42*std::min(1.,Approach*Approach/Norm2);
                    const double Bounce=-1.32*std::min(0.,Approach)/Norm2;
                    S.Vx-=S.SlopeX*Bounce;
                    S.Vy-=S.SlopeY*Bounce;
                    S.Vz+=Bounce;
                }
                else { S.Vz*= -.32; S.Heat*=.58; }
            }
        }
    }
public:
    std::array<Spark,32> Sparks{};
    // Координаты из дорожного луча, оси UE, метры. Кузов на просевшей
    // стойке не задаёт высоту отскока для отлетевших крупиц металла.
    void ScrapeRim(double X,double Y,double RoadZ,double Vx,double Vy,double Level)
    {
        if (Level>0.) Emit({-Y,RoadZ+.012,X},{-.45*Vy,.32,.45*Vx},Level,true);
    }
    // Скользящая кромка кузова. Запоминаем локальную плоскость в момент
    // контакта, иначе перевёрнутый кузов увлекает частицы под асфальт.
    void ScrapeBody(double X,double Y,double Z,double Vx,double Vy,double Vz,
                    double Nx,double Ny,double Nz,double Level,
                    double EdgeX=0.,double EdgeY=0.,double EdgeZ=0.)
    {
        if (!(Level>0. && Nz>.60)) return;
        // Отдельная последовательность не сдвигает искры дисков и обломков.
        // Пропускаем их живые слоты. При переполнении гасим лишнюю порцию.
        int Left=std::clamp(int(Level*1.6),1,8);
        for (unsigned K=0;K<Sparks.size() && Left>0;++K)
        {
            auto& S=Sparks[SlideCursor++%Sparks.size()];
            if (S.Life>0.) continue;
            Scatter(S,{-Y,Z,X},{-.48*Vy-.55*Ny,.48*Vz+.55*Nz,.48*Vx+.55*Nx},Level,false,SlideSeed,true);
            // Между сводом и полотном крупица уходит вдоль металла
            // к открытому краю. Перенаправляем часть нормальной скорости,
            // не прибавляя энергии и не выбрасывая искры в салон.
            if (EdgeX!=0. || EdgeY!=0. || EdgeZ!=0.)
            {
                const double Speed=std::hypot(S.Vx,S.Vy,S.Vz);
                const double Up=Nx*S.Vx+Ny*S.Vy+Nz*S.Vz;
                const double Bias=.72*Speed;
                const double Dx=S.Vx-Up*Nx+EdgeX*Bias;
                const double Dy=S.Vy-Up*Ny+EdgeY*Bias;
                const double Dz=S.Vz-Up*Nz+EdgeZ*Bias;
                const double Along=Speed/std::max(.001,std::hypot(Dx,Dy,Dz));
                S.Vx=Dx*Along;
                S.Vy=Dy*Along;
                S.Vz=Dz*Along;
            }
            S.AtBody=true;
            S.SlopeX=-Nx/Nz;
            S.SlopeY=-Ny/Nz;
            SlideLife=std::max(SlideLife,S.Life);
            --Left;
        }
    }
    // Когда панели спят, искры не должны будить решатель и его историю контактов.
    void StepBodySparks(double Dt)
    {
        if (SlideLife>0.) StepParticles(Dt,0.);
    }
    void ClearBodySparks()
    {
        for (auto& S:Sparks) if (S.AtBody) S={};
        SlideCursor=0;
        SlideSeed=35;
        SlideLife=0.;
    }
    ClipFlight Fragments;
    PosadkaDamage::Field Wear;
    void Reset()
    {
        for(auto& Part:Parts) Part={};
        for(auto& Field:Snap) Field.Texels.clear();
        for(auto& Item:Free) Item={};
        Bodies.clear();
        Wear.ClearScratches();
        Fragments.Reset();
        Sparks={}; Pending=Debris=0.; Seed=SlideSeed=35; Cursor=SlideCursor=0; SlideLife=0.;
        Age=0.;
        Trails={};
        HoodContact={};
        LastSeat={};
    }
    unsigned RestingOn(int I) const { return Parts[I].RestingOn; }
    bool HasDebris() const { return !Bodies.empty(); }
    bool Active() const
    {
        if(Pending>0 || Debris>0 || Fragments.Active()) return true;
        for(const auto& P:Parts) if(P.Moving) return true;
        return false;
    }
    int SheetBreaks(int I) const { return Parts[I].Metal.Broken(); }
    int Broken(int I) const { return Parts[I].Mask(); }
    bool HatchOnHinges() const
    {
        const auto& Gate=Parts[12];
        return Gate.Axis.Mode<2 && (!Gate.Joint[1].Broken || !Gate.Joint[2].Broken);
    }
    bool RaisedHood() const { return LastSeat.Raised; }
    void Hit(int Model,Vec At,Vec Inward,double Speed,double Radius,double Slip=0.,double HalfHeight=0.,
             const PosadkaDamage::Field* Rendered=nullptr,const HoodFace* Face=nullptr)
    {
        if (Model<0 || Model>=int(std::size(Shapes)) || Speed<=1.7 ||
            !std::isfinite(HalfHeight) || HalfHeight<0.) return;
        HoodContact.Leave();
        const bool Below=HalfHeight>0. && BelowHood(At.Y+HalfHeight,Rendered,Face,Inward,std::min(Speed,40.));
        Isolate(LastSeat.Clear);
        Wear.Scratch(At,Inward,Slip,Speed,Radius);
        if (LastSeat.Ready) LastSeat.Projector.CopyScratches(Wear);
        for(int I=0;I<Count;++I)
        {
            if ((Model==7 || Model==8 || Model==13) && (I==10 || I==11)) continue;
            if (!I && Below) continue;
            if (I<8) Parts[I].Hit(Model,I,At,Inward,std::min(Speed,40.),Radius);
            else if (Parts[I].Axis.Mode<2 &&
                     Parts[I].HitClosure(Model,I,At,Inward,std::min(Speed,40.),Radius,HalfHeight))
                Trails[I-8].Ready=false; // не нагружать дважды на одном шаге
        }
        ModelId=Model;
        // Выше облицовки трётся лист, на торце нужен пробой до усилителя.
        const double Crush=std::max(0.,Speed-11.)*std::abs(Inward.Z);
        const bool Steel=At.Y<.78 && (std::abs(At.Z)<1.56 || Crush>0.);
        if (Steel && (std::abs(Slip)>3. || Crush>2.))
        {
            Pending=std::min(19.,Crush*1.8+std::abs(Slip)*.56);
            Source=At-Inward*.04;
            Rubbing=Vec{Inward.Z,0,-Inward.X}*Slip;
            Direction=Inward*(-Crush*.32)+Rubbing*.63;
            NextSpark=.021;
        }
        Age=0.;
    }
    void Step(double Dt,const PosadkaSoft::Body& Shell,const Frame& F,const Scene* World=nullptr)
    {
        StepObserved(Dt,Shell,F,World,[](int,int){});
    }
    template<class Sample>
    void StepObserved(double Dt,const PosadkaSoft::Body& Shell,const Frame& F,const Scene* World,Sample&& Observe)
    {
        if (!(Dt>0.) || Shell.Rest().empty()) return;
        const bool CheckRest=World && HasDebris() && Moved(F);
        if (!Active())
        {
            if (!CheckRest) { StepBodySparks(Dt); return; }
            // После отъезда от кучи не пересобираем оболочки на каждом
            // шаге. Предел покрывает полудиагональ машины и всей панели.
            bool Near=false;
            for (const auto& P:Parts)
                if (P.Axis.Mode==3 && ((P.RestingOn&(1u<<Count)) || (F.Place()-P.Position).Squared()<25.))
                    { Near=true; break; }
            if (!Near) { Previous=F; StepBodySparks(Dt); return; }
        }
        if (World && (!HasDebris() || CheckRest)) Previous=F;
        if (World && !World->Flat() && Dt<=1./30.) SweepLeaves(*World,F,Dt);
        else for (auto& Trail:Trails) Trail.Ready=false;
        Age+=Dt;
        // При скольжении очаг переходит по борту вслед за препятствием.
        while(Pending>0 && Age>=NextSpark)
        {
            const bool Scraping=Rubbing.Squared()>9.;
            const Vec Velocity=Vec{-F.Vy,0,F.Vx}+Turn(Direction,-F.Yaw);
            Emit(F.Place()+Turn(Source+Rubbing*(NextSpark-.021),-F.Yaw),Velocity,Pending);
            NextSpark+=.029;
            if(!Scraping || NextSpark>.145 || Norm(Rubbing)*(NextSpark-.021)>1.92) Pending=0.;
            else Pending=std::min(Pending*.86,4.);
        }
        Debris=std::max(0.,Debris-Dt);
        StepParticles(Dt,F.Z);
        std::shared_ptr<Snapshot> Capture;
        const int N=std::max(1,int(std::ceil(std::min(Dt,.5)*480.)));
        const double StepTime=std::min(Dt,.5)/N;
        for (int K=0;K<N;++K)
        {
            for (int I=0;I<Count;++I)
            {
                auto& Part=Parts[I];
                if (!Part.Moving) continue;
                const bool Attached=Part.Axis.Mode<2;
                // После выхода замка лист продолжает колебаться, но уже
                // не прижат всей плоскостью к решётке закрытого проёма.
                auto& Loose=Free[I];
                // После затухания первого удара лист оседает сам.
                // Объёмный снимок нужен только при следующем контакте.
                const bool Clear=(LastSeat.Clear&(1u<<I)) && !Shell.Active();
                if (Snap[I].Texels.empty()) Part.Metal.Step(Shell,StepTime,!Attached || Loose.Source || Clear);
                const bool Brittle=Attached && I>=3 && I<=5;
                const int Before=Brittle ? Part.Mask() : 0;
                Part.Step(I,StepTime,Shell,F,World);
                if (Brittle && Before!=Part.Mask())
                {
                    // Контакт в момент разрыва на подшаге решателя.
                    const auto Place=[&](Vec V){return Turn(F.Bank.Apply(V),-F.Yaw);};
                    const Vec Spin=Place({0,0,F.RollRate})+Vec{0,-F.YawRate,0};
                    for (int J=0;J<4;++J)
                    {
                        const auto& M=Part.Joint[J];
                        if (!M.Broken || (Before&(1<<J))) continue;
                        const auto Arm=Place(M.At+M.Before);
                        const Vec Origin=F.Place()+Turn(F.Bank.Origin,-F.Yaw)+Arm;
                        const Vec Velocity=Vec{-F.Vy,F.Vz,F.Vx}+Cross(Spin,Arm)+Place(Part.Kick)*.45;
                        Fragments.Break(I,J,Origin,Place({0,0,1}),Place({0,1,0}),Velocity,M.Speed,F.Z);
                    }
                }
                if (!Attached || Part.Axis.Mode<2) continue;
                if (Loose.Source) Loose.Remaining=.115-Age;
                if (!World) continue;
                auto Skin=World->Skin(I);
                if (Skin.empty()) continue;
                if (!HasLive(I)) Part.Fit(Skin,nullptr);
                else
                {
                    Loose.Skin=std::move(Skin);
                    if (!Loose.Source && !CaptureField(I,Shell,Capture)) return;
                    PosadkaDamage::Field First;
                    if (BuildLive(I,Loose.Source->Read(),First)) Part.Fit(Loose.Skin,&First);
                }
            }
            Fragments.Step(StepTime,World);
            if (World) Interact(Shell,F,StepTime,!World->Flat(),CheckRest && !K);
            Observe(K,N);
        }
        Remember(Shell,World);
        FollowHood(F,World,Dt);
        for (int I=0;I<Count;++I)
        {
            auto& Part=Parts[I];
            if(Part.Grind>1.2 && (I==0 || I>=6 || ((I==1||I==2) && ModelId==1)) && Norm(Part.Skid)>2.3)
                Emit(Part.Contact,Part.Skid*.51,std::min(7.,Part.Grind));
            Part.Grind=0.;
            if (Part.Axis.Mode<2 || !HasLive(I)) continue;
            auto& Loose=Free[I];
            if (!Loose.Source)
            {
                if (!CaptureField(I,Shell,Capture)) return;
            }
            else if (Loose.Source!=Capture) Loose.Remaining-=Dt;
            if (Loose.Remaining>0. || !BuildLive(I,Loose.Source->Read(),Snap[I])) continue;
            if (!Loose.Skin.empty()) Part.Fit(Loose.Skin,&Snap[I]);
            else
            {
                // Старый пакет без выборки или автономный стенд.
                Part.Contacts=Part.Metal.Size();
                for (int J=0;J<Part.Contacts;++J)
                {
                    const auto V=Part.Metal.Rest(J);
                    const auto D=Snap[I].At({V.Z*100.,-V.X*100.,V.Y*100.});
                    Part.Support[J]=V+Vec{-D.Y,D.Z,D.X}*.01-Part.Center;
                }
                Part.Bounds();
            }
            Loose={};
        }
    }
    bool HasLive(int I) const
    {
        return I>=0 && I<Count && Parts[I].Metal.Size()>0 && Snap[I].Texels.empty();
    }
    // Общий каркас может уснуть до последнего колебания самого листа.
    unsigned LiveRevision(int I) const
    {
        if (!HasLive(I)) return 0;
        const unsigned Own=Parts[I].Metal.Version();
        if (!I) return Own+HoodContact.Version();
        if (I!=6 && I!=7) return Own;
        // Оба крыла зависят от срыва облицовки и перехода от
        // одностороннего удара к общему смятию передка.
        const unsigned Opposite=Parts[13-I].Axis.Mode ? 1u : 0u;
        return Own+Parts[1].Metal.Version()+Opposite;
    }
    // До поворота на петлях. Вход и результат в локальных сантиметрах UE.
    PosadkaDamage::Point Live(int I,const PosadkaDamage::Field& Shared,PosadkaDamage::Point P) const
    {
        if (!HasLive(I)) return Shared.At(P);
        const auto& Base=Free[I].Source ? Free[I].Source->Read(&Shared):Shared;
        if (I==0 && Parts[0].Axis.Mode) return Hood(P,Base.At(P),Section(Base,P),HoodTravel(Base));
        return Surface(I,Supports(I,Base),P,Base.At(P));
    }
    // Временный буфер принадлежит только видимой машине. Снимок оторванной
    // панели остаётся у Rack при смене автомобиля.
    bool BuildLive(int I,const PosadkaDamage::Field& Shared,PosadkaDamage::Field& Out) const
    {
        if (!HasLive(I) || &Shared==&Out) return false;
        const auto& Base=Free[I].Source ? Free[I].Source->Read(&Shared):Shared;
        const auto& Part=Parts[I];
        const auto C=Part.Center,R=Part.Half;
        if (I==0 && Part.Axis.Mode) return BuildHood(Base,Out);
        const auto Fit=Supports(I,Base);
        // Отдельная область для узкого бруса классики и высокой
        // облицовки. Включаем подвороты к арке и верхний край под фарой.
        const bool Loaded=Fit.Wheels[0].Load>0. || Fit.Wheels[1].Load>0.;
        const bool Wing=(I==6 || I==7) && Part.Axis.Mode==1;
        // Высокая балка Нивы уходит мимо нижнего пера при одностороннем
        // срыве. До упора шины сохраняем свободный ход наружного листа.
        const bool FreeTip=Wing && !Loaded && (ModelId==7 || ModelId==9) &&
            Parts[1].Axis.Mode>=2 && Parts[13-I].Axis.Mode==0;
        const Point Cover=I==1 ? Point{100.*R.Z+32.,90.,NarrowBar() ? 18. : 32.} :
            Wing && !FreeTip ? Point{100.*R.Z+13.,25.,100.*R.Y+10.} : Point{};
        // Учитываем закруглённые концы бампера и утопленную часть арки.
        const auto Local=Part.Metal.Prepare(!Part.Axis.Mode);
        Sheet::Offsets CoverOffsets;
        if (Fit.Joined) CoverOffsets=Parts[1].Metal.Prepare(!Parts[1].Axis.Mode);
        return Out.Overlay(Base,{100*C.Z,-100*C.X,100*C.Y},{100*R.Z+32.,100*R.X+18.,100*R.Y+18.},
            [&](Point P,Point D){return Surface(I,Fit,P,D,&Local,Fit.Joined ? &CoverOffsets : nullptr);},
            Cover,I==1,Loaded,Wing ? Fit.Wheels[I-6].Pull : 0.,I==1 && ModelId==3 ? Fit.At : Point{});
    }
private:
    bool CaptureField(int I,const PosadkaSoft::Body& Shell,std::shared_ptr<Snapshot>& Capture)
    {
        if (!Capture)
        {
            Capture=std::make_shared<Snapshot>();
            if (!Capture->Image.Init(Shell.Rest())) return false;
            Capture->Image.CopyScratches(Wear);
            if (!Capture->Image.Update(Shell.Positions())) return false;
        }
        Free[I].Source=Capture;
        Free[I].Remaining=.115-Age;
        return true;
    }
    static PosadkaDamage::Point BendSheet(const Panel& Part,PosadkaDamage::Point P,PosadkaDamage::Point Base,
                                          const Sheet::Offsets* Cached=nullptr,bool Leaf=false)
    {
        const Vec Q={-.01*P.Y,.01*P.Z,.01*P.X};
        double Weight=1.;
        for (const auto& Bolt:Part.Joint)
        {
            if (Bolt.Broken || Bolt.Limit<=0.) continue;
            auto Span=Q-Bolt.At;
            // В точке петли GPU смешивает восемь соседних узлов. Если
            // гасить изгиб только в центре, свободный лист уводит болт.
            if (Leaf && &Bolt!=&Part.Joint[0])
            {
                using Grid=PosadkaDamage::Field;
                Span={std::max(0.,std::abs(Span.X)-2./(Grid::Depth-1)),
                      std::max(0.,std::abs(Span.Y)-1.7/(Grid::Height-1)),
                      std::max(0.,std::abs(Span.Z)-4.5/(Grid::Width-1))};
            }
            const double T=std::clamp(Span.Squared()/(.16*.16),0.,1.);
            Weight=std::min(Weight,T*(2.-T));
        }
        const Vec V=Part.Metal.Correction(Q,!Part.Axis.Mode,Cached)*(100.*Weight);
        auto D=Base+PosadkaDamage::Point{V.Z,-V.X,V.Y};
        D.Z=std::max(D.Z,-std::max(0.,P.Z-6.));
        return D;
    }
    using Point=PosadkaDamage::Point;
    struct Tyre
    {
        Point Rest{},Hub{};
        double Cos=1.,Sin=0.,Radius=0.,Width=0.,Load=0.,LipLoad=0.,Pull=0.,Spread=0.;
        double Flex=0.,Rebound=0.,Leading=0.;
    };
    struct Contact
    {
        Pose Wing{},Cover{},Sheet{};
        Tyre Wheels[2]{};
        bool Joined=false;
        double Flare[2]{},Drop[2]{},WingInset=0.,SeatSpan=24.;
        Point At{},Shift{},Across{};
    };
    // Центр штатной площадки в осях P35M. У внедорожников номер
    // находится выше бруса, на Tico установлен ниже замка капота.
    static Point Plate(int Model)
    {
        switch (Model)
        {
            case 0: return {213.6,0.,43.5};
            case 2: case 8: return {207.37,0.,53.56};
            case 17: return {207.39,0.,51.96};
            case 3: return {215.,0.,41.9};
            case 4: return {216.6,0.,42.65};
            case 6: return {220.6,0.,41.5};
            case 7: return {187.,0.,58.5};
            case 9: return {212.,0.,58.5};
            case 10: case 18: case 19: return {213.5,0.,43.24};
            case 11: return {202.,0.,45.8};
            case 12: return {174.75,0.,42.6};
            case 13: return {204.6,0.,43.};
            case 15: return {167.,0.,35.25};
            case 16: return {203.7,0.,42.6};
            case 14: return {205.6,0.,44.5};
            case 20: return {214.5,0.,35.5};
            case 21: return {214.7,0.,45.36};
            case 22: return {215.,0.,43.5};
            default: return {100.*Shapes[Model].FrontBumper,0.,42.};
        }
    }
    bool NarrowBar() const { return ModelId==14 || (ModelId>=20 && ModelId<=22); }
    Contact Supports(int I,const PosadkaDamage::Field& Shared) const
    {
        Contact Fit;
        if (I==1)
        {
            // Плоская площадка регистрационного знака опирается на две
            // разнесённые точки бампера. Сохраняем расстояние между ними.
            Fit.At=Plate(ModelId);
            const auto Seat=[&](double Y)
            {
                const auto P=Fit.At+Point{0.,Y,0.};
                return BendSheet(Parts[1],P,Shared.At(P));
            };
            const auto L=Seat(-21.),R=Seat(21.);
            Fit.Shift=(R+L)*.5;
            const auto Axis=Point{R.X-L.X,std::max(10.,42.+R.Y-L.Y),R.Z-L.Z};
            Fit.Across=Axis*(1./Axis.Length())-Point{0,1,0};
        }
        if (I==1 && ModelId!=1)
        {
            // Величина смятия относительно опоры у арки, в см. Стороны
            // нагружены независимо, в том числе при ударе в один угол.
            const auto& ShapeAt=Shapes[ModelId];
            const double Front=100.*ShapeAt.FrontBumper;
            // Пока часть кронштейнов держит брус, не разворачиваем
            // концы на полный ход. Выбираем слабину последней опоры.
            double Extension=1.;
            for (const auto& Bolt:Parts[1].Joint)
                if (!Bolt.Broken && Bolt.Limit>0.)
                    Extension=std::min(Extension,Bolt.Travel/Bolt.Limit);
            const double Slack=Fade(1.-Extension,.35);
            // При боковом смещении площадки оставшиеся кронштейны тянут
            // за ней всё больше поперечины. Иначе узкая переходная зона
            // растягивается вместо распределения изгиба по ширине бруса.
            // По мере выбора хода последних креплений этот натяг уходит.
            // У Нивы и классики узкий металлический брус.
            // У узкого бруса изгиб от опор идёт до концевой накладки.
            if (NarrowBar()) Fit.SeatSpan=ModelId==14 ? 32. : 50.;
            else if (ModelId!=7 && ModelId!=9)
                Fit.SeatSpan+=36.*(1.-Slack)*Fade(16.-std::abs(Fit.Shift.Y),12.);
            for (int K=0;K<2;++K)
            {
                const double Side=ShapeAt.Width*(K ? 100.:-100.);
                const auto Face=Shared.At({Front,.50*Side,46.});
                const auto Edge=Shared.At({Front-40.,Side,52.});
                // При косом ударе середина бруса может ещё не двигаться.
                // Сравниваем оба пролёта с концом у арки. Короткий пролёт
                // в 25 см пересчитываем к той же базе 40 см.
                const auto Corner=Shared.At({Front-15.,Side,46.});
                const double Direct=std::max(0.,Edge.X-Face.X);
                const double Wrap=1.6*(Edge.X-Corner.X);
                const double Shortening=Direct+std::max(0.,Wrap-Direct)*Slack;
                if (NarrowBar())
                {
                    // У классики узкий брус и накладки на концах. До выбора
                    // люфта кронштейнов боковое смещение мало. Хром 2103
                    // допускает меньший ход, чем резиновый торец 2106.
                    const double Travel=ModelId==14 ? 1.8 : ModelId==22 ? 7. : 6.;
                    const double TakeUp=ModelId==14 ? 4. : ModelId==22 ? 5. : 7.;
                    const double Load=Shortening*Shortening;
                    // Боковой сдвиг бруса расходует часть хода концевой
                    // накладки. При симметричном сжатии работают обе опоры.
                    const double Share=1.+Slack*Fade(std::abs(Edge.Y-Face.Y),3.);
                    Fit.Flare[K]=Travel*Share*Load/(TakeUp*TakeUp+Load);
                }
                else if (ModelId==7 || ModelId==9)
                {
                    Fit.Flare[K]=std::min(6.5,.27*Shortening);
                }
                else if (ModelId==4)
                {
                    // На 2170 и 2115 верхняя полка остаётся в направляющей
                    // под фарой. При освобождении расходятся только торцы.
                    const double Frontal=std::min(8.,.45*Direct);
                    const double Bend=std::max(Frontal,std::min(14.,.81*1.6*(Edge.X-Corner.X)));
                    Fit.Flare[K]=Frontal+(Bend-Frontal)*Slack;
                }
                else
                {
                    // Верхняя полка формованного кожуха выходит из паза
                    // под решёткой и отворачивается вниз. У арок сгиб
                    // переходит в распрямление завёрнутой боковой стенки.
                    const double Limit=ModelId==2 || ModelId==8 ? 13.5 : 11.5;
                    const double Frontal=std::min(Limit,.82*Direct);
                    const double Bend=std::max(Frontal,std::min(14.,1.48*1.6*(Edge.X-Corner.X)));
                    Fit.Flare[K]=Frontal+(Bend-Frontal)*Slack;
                    if (ModelId==11)
                    {
                        // У 1118 каркас сам распирает короткий угол. Пока
                        // полка разгибается, доля дополнительного хода падает.
                        // Вылет полки 2,25 см по KalinaBumpers::Surface.
                        const double Spread=std::max(0.,(K ? 1.:-1.)*(Corner.Y-Face.Y));
                        Fit.Flare[K]*=2.25/(2.25+Spread);
                    }
                    Fit.Drop[K]=std::min(4.5,.22*Shortening);
                }
            }
        }
        if (I==6 || I==7)
        {
            // При складывании боковой опоры нижнее перо крыла
            // подаётся внутрь. Смещение следует за каркасом и после
            // отделения облицовки, без скачка на разрыве крепления.
            const auto& S=Shapes[ModelId];
            const double Y=100.*S.Width*(I==6?-1.:1.);
            const double Front=100.*S.FrontBumper;
            const auto Face=Shared.At({Front,.5*Y,46.});
            const auto Corner=Shared.At({Front-15.,Y,46.});
            Fit.WingInset=std::clamp(1.1*(Face.X-Corner.X),0.,7.);
            // У Самары длинная полка заходит под высокую облицовку
            // до самого выреза арки. Её подминает и при прямом ударе.
            if (ModelId==2 || ModelId==8 || ModelId==17)
                Fit.WingInset=std::max(Fit.WingInset,std::clamp(-.24*Face.X,0.,6.));
            // У 21214 и 2131 торцевой башмак узкой балки подпирает
            // передний край крыла. Ход кромки ограничен закруглением
            // в 13,5 мм на боковой накладке (P35Niva.h).
            else if (ModelId==7 || ModelId==9)
                Fit.WingInset=std::max(Fit.WingInset,std::clamp(-.20*Face.X,0.,1.35));
            // У 2110 и родственных кузовов паз короче. Нижний край
            // крыла уходит за щиток, оставляя место верхней кромке.
            else if (ModelId==4 || ModelId==10 || ModelId==18 || ModelId==19)
                Fit.WingInset=std::max(Fit.WingInset,std::clamp(-.10*Face.X,0.,3.));
        }
        if ((I==6 || I==7) && Parts[I].Axis.Mode<2 && Parts[1].Axis.Mode<2 && HasLive(1))
        {
            Fit.Joined=true;
            Fit.Wing=Parts[I].Local(I);
            Fit.Cover=Parts[1].Local(1);
        }
        // Поза штатного колеса на плоской опоре. У двух вариантов ДПС
        // и двух коротких Нив геометрия колёс одинакова внутри профиля.
        // Обвес на сорванных креплениях движется независимо от стоек.
        if ((I==1 || I==6 || I==7) && Parts[I].Axis.Mode==1)
        {
            Fit.Sheet=Parts[I].Local(I);
            for (int Id=0;Id<PosadkaLineup::Count;++Id)
            {
                if (Profile(Id,PosadkaLineup::Cars[Id].Base)!=ModelId) continue;
                for (int J=0;J<2;++J)
                {
                    if (I!=1 && I!=6+J) continue;
                    auto& T=Fit.Wheels[J];
                    T.Rest=PosadkaDamage::StockHub(Id,J);
                    const auto A=PosadkaDamage::AtStrut(Shared,J,PosadkaDamage::StrutSite(J,T.Rest));
                    T.Hub=T.Rest+Point{A.Shift.X,A.Shift.Y,0.};
                    // При одностороннем ударе ушедшая внутрь ступица
                    // тянет за собой нижнее перо. При смятии обоих
                    // крыльев их удерживает общая поперечная опора.
                    // Зазор у подкрылка 2 см, у загиба бампера 6 см.
                    const double Stroke=A.Shift.Length();
                    if (I!=1 && !Parts[13-I].Axis.Mode)
                    {
                        T.Pull=std::max(0.,(J ? -1. : 1.)*A.Shift.Y-2.);
                        // Сорванная облицовка больше не держит нижний конец
                        // крыла. Он может обогнуть шину на длину свободной
                        // полки, пока сам лист висит на задних болтах.
                        if (Parts[1].Axis.Mode>=2)
                            T.Pull=std::max(T.Pull,18.2*Fade(5.-Stroke,3.));
                    }
                    // В глубокой арке 2110 свободный конец крыла подминает
                    // внутрь и назад одновременно. При ходе стойки вниз
                    // контакт по ширине доходит до загнутой полки арки.
                    if (ModelId==6 && I!=1 && !Fit.Joined && T.Pull>9.)
                    {
                        const double Inward=J ? -A.Shift.Y : A.Shift.Y;
                        const double Fold=std::min(Inward,-A.Shift.X);
                        T.Spread=8.*Fade(5.-Fold,2.5)*Fade(.24+A.Shift.Z,.24)*Fade(18.2-T.Pull,9.2);
                    }
                    T.Load=I==1 ? Fade(9.-Stroke,3.) : Fade(4.-Stroke,2.);
                    if (ModelId==3)
                    {
                        // Стойка может отскочить раньше, чем расправится
                        // ниша. Учитываем и остаточное смятие перед шиной.
                        const double Crush=-Shared.At(T.Rest+Point{33.,0.,0.}).X;
                        // На полке бампера после отскока остаётся залом пластика.
                        const double Travel=std::max(Stroke,(I==1 ? .40 : .30)*Crush);
                        T.Load=Fade(4.-Travel,2.);
                        if (I==1)
                        {
                            // Боковина бампера заходит под крыло и при его
                            // смятии раньше опирается на плечо шины. При
                            // вывороте .62 рад плечо смещается на 15 см.
                            // Плавный спад на две ширины шины (2 × 16.5 см)
                            // оставляет опору и под повёрнутым колесом.
                            T.Spread=10.;
                        }
                        else
                        {
                            // Короткая полка у проёма выбирает свой зазор
                            // раньше, чем крыло опирается на протектор.
                            T.LipLoad=Fade(2.-Travel,1.);
                            // 2114. Нижнее перо уходит под облицовку. Сначала
                            // работает полка, затем при повороте крыла вокруг
                            // стойки добавляется поперечный ход по радиусу шины.
                            // Первые 2 см выбирают зазор до подкрылка.
                            const double Arc=28.48*std::abs(Fit.Sheet.Forward.X);
                            const double Reach=6.+std::clamp(Arc-2.,0.,5.);
                            T.Pull=std::max(T.Pull,Reach*Fade(10.-Stroke,7.));
                            // Ход полки относительно ступицы. При глубоком
                            // смятии открытый край арки разгибается ещё на
                            // полширины протектора, пока стойка на упоре.
                            // При живом стыке бампер подаёт кромку к шине
                            // на величину хода стойки, пока не выбран паз.
                            const double Span=Fit.Joined ? std::clamp(Stroke,8.,13.) : 8.;
                            T.Flex=8.*Fade(29.-Crush-A.Shift.X,Span);
                            T.Pull+=T.Flex;
                            // При отскоке стойки передний край по-прежнему
                            // опирается на шину. Поворот крыла выбирает
                            // остаток зазора, задняя кромка остаётся свободной.
                            T.Rebound=T.LipLoad*Fade(7.-Crush,4.);
                            T.Leading=T.Rebound*std::min(1.,.4+.1*Arc+T.Load*T.Load);
                        }
                    }
                    T.Cos=std::cos(A.Toe);
                    T.Sin=std::sin(A.Toe);
                    T.Radius=28.48*PosadkaLineup::WheelScale(Id);
                    T.Width=Id ? 8.925*PosadkaLineup::WheelWidthScale(Id) : 10.2;
                }
                break;
            }
        }
        return Fit;
    }
    static double Fade(double Distance,double Span)
    {
        const double T=std::clamp(1.-Distance/Span,0.,1.);
        return T*T*(3.-2.*T);
    }
    Point ClearTyre(int I,const Contact& Fit,Point P,Point D) const
    {
        const auto& T=Fit.Wheels[P.Y>0. ? 1 : 0];
        if ((T.Load<=0. && T.Leading<=0.) || std::abs(P.Y)<36.) return D;
        // Из пространства листа через его живую ось в локальные оси
        // колеса. Изменение схождения разворачивает и нормаль контакта.
        const Point V=P+D;
        const auto& R=Fit.Sheet;
        const Vec Q=R.Origin*100.+R.Apply({-V.Y,V.Z,V.X});
        const auto Delta=Point{Q.Z,-Q.X,Q.Y}-T.Hub;
        const double X=T.Cos*Delta.X+T.Sin*Delta.Y;
        const double Side=T.Cos*Delta.Y-T.Sin*Delta.X;
        const double Z=Delta.Z;
        const double Width=Fade(std::abs(Side)-T.Width-3.,23.+T.Spread);
        if (!Width) return D;
        // Опора облицовки по касательной перед протектором. Запас —
        // часть ячейки поля (14,5 см) на интерполяцию и податливость
        // соседних узлов. Край арки скользит по радиусу, а кончик крыла
        // не тянем вперёд на всё расстояние от ступицы до фары.
        double U=1.,H=0.,Stop=T.Radius+14.-Z*Z/(2.*T.Radius);
        if (I!=1)
        {
            const auto A=P-T.Rest;
            const double Radius=std::sqrt(A.X*A.X+A.Z*A.Z);
            if (Radius<1.) return D;
            U=A.X/Radius;
            H=A.Z/Radius;
            const double Unseated=Fit.Joined ? 0. : Fade(18.2-T.Pull,9.2);
            Stop=std::min(Radius+5.5+4.5*Unseated,T.Radius+13.5+10.5*Unseated);
        }
        // Загнутая боковая полка 2114 перекрывает край арки. Нужна
        // поправка на переход от узлов поля к касательной протектора.
        if (ModelId==3 && I==1) Stop+=4.;
        const double Front=(T.Flex>0. || T.Leading>0.) ? Fade(22.-(P.X-T.Rest.X),19.) : 0.;
        const double Flex=T.Flex*Front;
        const double Depth=Stop+Flex-X*U-Z*H;
        if (Depth<=0.) return D;
        double Load=T.Load;
        if (T.Leading>Load && Front>0.)
        {
            const double Lip=Front*Fade(P.X-185.,20.)*Fade(P.Z-50.,20.)*Fade(8.-Depth,7.);
            Load=std::max(Load,Lip*T.Leading);
        }
        const double Weight=Load*Fade(9.-Depth,7.)*Width*Fade(std::sqrt(X*X+Z*Z)-T.Radius-3.,19.);
        const Vec Push=Vec{-U*T.Sin,H,U*T.Cos}*(Weight*std::min((I==1 ? .88 : 1.)*Depth,34.+Flex));
        return D+Point{Push.Dot(R.Forward),-Push.Dot(R.Right),Push.Dot(R.Up)};
    }
    struct Layer
    {
        double Z=0.;
        Point Move{},Lean{};
    };
    // После открытия замка лист и штампованные профили гнутся вместе.
    // Сечение берём посередине пакета. При сжатии передка независимая
    // выборка по высоте кузова могла протащить усилитель сквозь краску.
    Layer Section(const PosadkaDamage::Field& Base,Point P,const Sheet::Offsets* Cached=nullptr) const
    {
        const auto& S=Shapes[ModelId];
        const auto Height=[&](double X)
        {
            // У M150 короткая дуга кромки над круглыми фарами.
            // Приближение по сечениям Bonnet после формовки, в см.
            if (ModelId==12) return 96.-31.*std::pow(std::clamp((X-87.)/79.,0.,1.),2.5);
            const double T=std::clamp((X*.01-S.Hinge)/(S.Nose-S.Hinge),0.,1.);
            return 100.*(S.Height+(S.Lip-S.Height)*T)+4.;
        };
        const auto Shift=[&](double X,double Y)
        {
            const Point Q{X,Y,Height(X)};
            return BendSheet(Parts[0],Q,Base.At(Q),Cached);
        };
        // Усилитель распределяет сдвиг по соседним ячейкам, не сглаживая
        // высоту гребня. Наклон по секущим поворачивает пакет по толщине.
        constexpr double H=16.;
        const auto L=Shift(P.X-H,P.Y),R=Shift(P.X+H,P.Y);
        const auto A=Shift(P.X,P.Y-H),B=Shift(P.X,P.Y+H);
        auto D=Shift(P.X,P.Y);
        const auto Mean=(L+R+A+B)*.25;
        D.X+=.6*(Mean.X-D.X);
        D.Y+=.6*(Mean.Y-D.Y);
        const Point Axis{L.Z-R.Z,A.Z-B.Z,2.*H};
        auto Lean=Axis*(1./Axis.Length())-Point{0,0,1};
        if (ModelId==12)
        {
            // Завальцовка и выштамповка вокруг каждого гнезда смещаются
            // вместе с ближайшим участком поперечины. В центре остаётся сгиб.
            const double W=Fade(148.-P.X,48.)*Fade(27.-std::abs(P.Y),27.);
            D=D+(Shift(148.,std::copysign(27.,P.Y))-D)*W;
            Lean=Lean*(1.-W);
        }
        return {Height(P.X),D,Lean};
    }
    double HoodTravel(const PosadkaDamage::Field& Base) const
    {
        if (ModelId!=12) return 15.;
        // Если одна сторона передка M150 уходит глубже другой, открытый
        // капот может отстать от подложки. Ход зависит от перекоса двух
        // краёв проёма, а не от заявленной скорости удара.
        const double Skew=(Base.At({164.,42.,67.})-Base.At({164.,-42.,67.})).Length();
        return 15.+std::clamp(Skew-8.,0.,22.);
    }
    Point Hood(Point P,Point Base,const Layer& LayerAt,double Limit,const Sheet::Offsets* Cached=nullptr) const
    {
        const double Z=P.Z-LayerAt.Z;
        const double Weight=Fade(100.*Shapes[ModelId].Hinge+38.-P.X,22.)*Fade(std::abs(Z)-(ModelId==12?24.:12.),12.);
        const auto Offset=HoodContact.Shift({-.01*P.Y,.01*P.Z,.01*P.X});
        const Point Fold{100.*Offset.Z,-100.*Offset.X,100.*Offset.Y};
        const auto D=BendSheet(Parts[0],P,Base,Cached);
        if (!Weight) return D+Fold;
        auto Delta=(LayerAt.Move+LayerAt.Lean*Z-Base);
        Delta=Delta*(Limit/std::max(Limit,Delta.Length()));
        return D+(Base+Delta-D)*Weight+Fold;
    }
    template<class Apply> bool WithHood(const PosadkaDamage::Field& Base,Apply Use) const
    {
        using Field=PosadkaDamage::Field;
        const auto C=Parts[0].Center,R=Parts[0].Half;
        const double Limit=HoodTravel(Base);
        Layer Columns[Field::Width*Field::Depth]{};
        const auto Cached=Parts[0].Metal.Prepare(!Parts[0].Axis.Mode);
        return Use(Point{100*C.Z,-100*C.X,100*C.Y},Point{100*R.Z+32.,100*R.X+18.,100*R.Y+18.},
            [&](Point P,Point D)
            {
                const int X=int((P.X+225.)*(Field::Width-1)/450.+.5);
                const int Y=int((P.Y+100.)*(Field::Depth-1)/200.+.5);
                auto& Col=Columns[Y*Field::Width+X];
                if (!Col.Z) Col=Section(Base,P,&Cached);
                return Hood(P,D,Col,Limit,&Cached);
            });
    }
    bool BuildHood(const PosadkaDamage::Field& Base,PosadkaDamage::Field& Out) const
    {
        return WithHood(Base,[&](Point C,Point R,auto Bend){return Out.Overlay(Base,C,R,Bend);});
    }
    template<class Test> bool ProbeHood(const PosadkaDamage::Field& Base,Test Check) const
    {
        return WithHood(Base,[&](Point C,Point R,auto Bend){return Base.Probe(C,R,Bend,Check);});
    }
    Point Bracket(const Contact& Fit,Point P,Point Base) const
    {
        // На 2114 в плоскость таблички попадают и соседние ячейки
        // трилинейной выборки, до Y=33,33 и Z=56,67 см.
        const double Edge=ModelId==3 ? 34. : 29.;
        const double Height=ModelId==3 ? 15. : 10.;
        const double Weight=Fade(std::abs(P.Y)-Edge,Fit.SeatSpan)*Fade(std::abs(P.Z-Fit.At.Z)-Height,21.)*
            Fade(std::abs(P.X-Fit.At.X)-14.,24.);
        // Короткая полка поворачивается вместе с осью креплений.
        const auto Offset=P-Fit.At;
        const Point Turn{Fit.Across.Z,0.,-Fit.Across.X};
        const auto Delta=Turn.Cross(Offset);
        const auto Rigid=Fit.Shift+Delta+Turn.Cross(Delta)*(1./(2.+Fit.Across.Y));
        return Base+(Rigid-Base)*Weight;
    }
    Point Surface(int I,const Contact& Fit,Point P,Point Base,
                  const Sheet::Offsets* Local=nullptr,const Sheet::Offsets* CoverOffsets=nullptr) const
    {
        auto D=BendSheet(Parts[I],P,Base,Local,I>=8);
        if (I==1)
        {
            D=Bracket(Fit,P,D);
            const auto& ShapeAt=Shapes[ModelId];
            const double Edge=100.*ShapeAt.Width-std::abs(P.Y);
            const double Along=P.X-100.*ShapeAt.FrontBumper;
            const int Side=P.Y>0. ? 1 : 0;
            const double Flare=Fit.Flare[Side];
            if (Fit.Drop[0]>0. || Fit.Drop[1]>0.)
            {
                const double Top=ModelId==3 ? Fade(34.-P.Z,25.) : Fade(52.-P.Z,37.);
                const double Y=std::abs(P.Y);
                // Плавно разворачиваем боковую полку от площадки номера
                // до арки. На наружной кромке ход больше не уменьшается.
                const double Rim=Fade(72.-Y,36.)*Fade(Along+24.,35.);
                // Площадка номера опускается равномерно между двумя
                // опорами, края следуют за ходом своего кронштейна.
                const double Drop=Fit.Drop[Side];
                const double Middle=.5*(Fit.Drop[0]+Fit.Drop[1]);
                const double Face=Fade(Y-(ModelId==3 ? 34. : 32.),30.);
                D.Z-=Top*(Drop+(Middle-Drop)*Face);
                D.Y+=std::copysign(Flare*Rim,P.Y);
            }
            else
            {
                const double Rim=ModelId==22 ? Fade(Edge,10.)*Fade(Along+30.,20.) :
                    ModelId==4 ? Fade(Edge,36.)*Fade(Along+26.,37.) :
                    Fade(Edge,18.)*Fade(Along+26.,22.);
                D.Y+=std::copysign(Flare*Rim,P.Y);
            }
        }
        if (Fit.WingInset>0.)
        {
            const auto& S=Shapes[ModelId];
            // Центр передней балки Нивы находится на высоте 59 см.
            const double Beam=(ModelId==7 || ModelId==9) ? 59. : 48.;
            const double W=Fade(100.*S.FrontBumper-P.X-35.,30.)*
                Fade(P.Z-Beam,19.)*Fade(58.-std::abs(P.Y),28.);
            D.Y-=std::copysign(Fit.WingInset*W,P.Y);
        }
        if (Fit.Joined)
        {
            // Нижняя часть крыла заходит ПОД облицовку. Сравниваем два
            // листа после поворота вокруг оставшихся креплений и разрешаем
            // скольжение вдоль стыка, но не выход подкрылка наружу.
            const auto& S=Shapes[ModelId];
            const double W=Fade(P.Z-(100.*S.LensY-6.),13.)*Fade(100.*S.FrontBumper-P.X-35.,30.);
            if (W>0.)
            {
                const auto Place=[&](const Pose& R,Point V)
                {
                    V=V+P;
                    return R.Origin*100.+R.Apply({-V.Y,V.Z,V.X});
                };
                const Vec Gap=Place(Fit.Cover,BendSheet(Parts[1],P,Base,CoverOffsets))-Place(Fit.Wing,D);
                const Vec N={I==6 ? .6:-.6,0.,.8};
                const double Depth=std::min(0.,Gap.Dot(N)-std::min(1.8,.35*Norm(Gap)));
                const Vec Push=N*(Depth*W);
                D=D+Point{Push.Dot(Fit.Wing.Forward),-Push.Dot(Fit.Wing.Right),Push.Dot(Fit.Wing.Up)};
            }
        }
        if (I==1 || Fit.Joined)
        {
            // При полном смятии свеса площадка не может удерживать
            // произвольную консоль. После 11 см хода податливость креплений
            // растёт непрерывно и площадка начинает повторять подложку.
            const auto Gap=D-Base;
            const double Travel=Gap.Length();
            if (Travel>11.)
            {
                const double Over=Travel-11.;
                // У 2114 знак не повторяет складку. Смятие переходит
                // на материал вокруг рамки за границей её ячеек.
                const double Seat=I==1 && ModelId==3 ?
                    Fade(std::abs(P.Y)-34.,20.)*Fade(std::abs(P.Z-Fit.At.Z)-15.,19.)*
                    Fade(std::abs(P.X-Fit.At.X)-10.,26.) : 0.;
                const double Scale=(11.+4.*Over/std::sqrt(16.+Over*Over))/Travel;
                D=Base+Gap*(Scale+(1.-Scale)*Seat);
            }
            D.Z=std::max(D.Z,-std::max(0.,P.Z-6.));
        }
        if (I!=1 && I!=6 && I!=7) return D;
        auto Move=ClearTyre(I,Fit,P,D);
        if (I==1) return Move;
        const auto& T=Fit.Wheels[I-6];
        if (Fit.Joined && T.Rebound>0.)
        {
            // Пока облицовка держится, отошедшее от стойки перо
            // подворачивается вверх вдоль внутренней полки бампера.
            const double Fold=T.Rebound*(1.-T.Load)*Fade(195.-P.X,18.)*Fade(P.Z-46.,16.);
            Move=Move+Point{0.,std::copysign(4.,P.Y),8.}*Fold;
        }
        const double LipLoad=ModelId==3 ? T.LipLoad : T.Load;
        if (LipLoad>0.)
        {
            // Сжатая полка у стойки ложится поверх передней двери.
            // Сравниваем с ходом каркаса в том же узле после поворота
            // крыла. Уже отогнутую наружу кромку обратно не тянем.
            const double Side=I==6 ? -1. : 1.;
            const auto& Opening=Cut[ModelId];
            const double Along=P.X-100.*Opening.Front;
            // Длины изгиба оценены по вырезам P35M. У 2114 и ДПС
            // упор в стойку действует и при отрыве бампера. У остальных
            // уцелевшая верхняя опора остаётся у пояса. У Tico загиб
            // начинается выше короткого нижнего пера арки.
            const double Lap=ModelId==6 ? Fade(Along-8.,25.) :
                Fade(Along-(ModelId==3 ? 3. : 0.),ModelId==12 ? 10. : 21.);
            double Lower=1.;
            if (ModelId!=6 && ModelId!=3 && !Fit.Joined)
                Lower=Fade(std::max(79.,100.*Opening.Belt-20.)-P.Z,20.);
            else if (ModelId==15)
                Lower=Fade(64.-P.Z,20.);
            const double Span=Lap*Lower*Fade(P.Z-100.*Opening.Belt,22.)*
                Fade(100.*Opening.Side-Side*P.Y-10.,21.);
            if (Span>0.)
            {
                const auto& R=Fit.Sheet;
                const auto V=P+Move;
                const Vec Q=R.Origin*100.+R.Apply({-V.Y,V.Z,V.X});
                const double Push=std::max(0.,P.X+Base.X-Q.Z);
                const double Out=Side*(-Q.X-P.Y-Base.Y);
                // У 2114 свернувшаяся кромка должна огибать и выступ
                // молдинга (высота 38,65–50,76 см). Переход начинается
                // при закрытии шва между молдингами шириной около 5 мм.
                const double Gap=ModelId==3 ?
                    std::min(11.+4.*Fade(std::abs(P.Z-45.)-6.,18.),4.+3.*Push) :
                    std::min(ModelId==6 ? 9. : 10.,2.5*Push);
                const double Join=ModelId==3 ? .5 : 3.;
                const double Lift=LipLoad*Span*std::max(0.,Gap-Out)*Fade(Join-Push,Join);
                const Vec Shift={-Side*Lift,0.,0.};
                Move=Move+Point{Shift.Dot(R.Forward),-Shift.Dot(R.Right),Shift.Dot(R.Up)};
            }
        }
        const auto Gap=Move-Base;
        const double Travel=15.8+T.Pull;
        return Gap.Dot(Gap)>Travel*Travel ? Base+Gap*(Travel/Gap.Length()) : Move;
    }
public:
    // Лист обновляет ревизию на каждом подшаге до остановки или отрыва.
    // Она учитывает и вращение на креплениях при уже неподвижном каркасе.
    unsigned SupportRevision() const
    {
        return (ModelId==0 || ModelId==3) && Parts[1].Axis.Mode<2 ? LiveRevision(1) : 0;
    }
    const PosadkaDamage::Field& Foundation(const PosadkaDamage::Field& Shared,PosadkaDamage::Field& Buffer) const
    {
        if (ModelId==6 || ModelId==3)
        {
            // Колёсная ниша 2114 и двух вариантов ДПС на базе 2110.
            // Шина нагружает нижнюю часть стойки, пока свободный край
            // крыла скользит поверх внешней панели. Положение колеса
            // берём из исходного поля до поправки, как и в AtStrut.
            constexpr double Radius=28.48;
            const double X=100.*Cut[ModelId].Front,Y=100.*Cut[ModelId].Side;
            Point Center[2]{},Axle[2]{};
            double Load[2]{},Spread[2]{},Relief=0.;
            for (int J=0;J<2;++J)
            {
                const auto H=Axle[J]=PosadkaDamage::StockHub(ModelId,J);
                const auto D=PosadkaDamage::AtStrut(Shared,J,PosadkaDamage::StrutSite(J,H));
                Center[J]=H+Point{D.Shift.X,D.Shift.Y,0.};
                // Передняя полка может войти в шину и при малом ходе
                // стойки. Проверяем её сжатие по исходному полю.
                const double Crush=-Shared.At(H+Point{33.,0.,0.}).X;
                Load[J]=Fade(4.-std::max(D.Shift.Length(),.30*Crush),3.);
                if (ModelId==3)
                {
                    // При ходе ступицы назад плечо повёрнутой шины захватывает
                    // ещё до 10 см внутренней части стойки.
                    Spread[J]=10.*Fade(18.+D.Shift.X,12.);
                    // После исчерпания обычного хода коррекции ячеек полка
                    // уходит в колесо. Даём узлам запас на измеренную глубину
                    // смятия перед колесом за вычетом 2 см зазора подкрылка.
                    const auto Front=H+Point{36.,0.,0.};
                    const double Depth=Center[J].X+Radius-(Front.X+Shared.At(Front).X);
                    Relief=std::max(Relief,std::clamp(Depth-2.,0.,32.));
                }
            }
            const bool Loaded=Load[0]>0. || Load[1]>0.;
            PosadkaDamage::Field SheetGrid;
            const bool Shield=ModelId==3 && HasLive(1) && Parts[1].Axis.Mode<2 &&
                BuildLive(1,Shared,SheetGrid);
            if (!Loaded && !Shield) return Shared;
            const auto Cover=Shield ? Parts[1].Local(1) : Pose{};
            // У 2114 штатный знак опирается на бампер. Ось площадки
            // в пространстве кузова меняется даже при одном живом болте.
            Point Facing{};
            if (Shield)
            {
                const auto At=Plate(ModelId);
                const auto Place=[&](Point P)
                {
                    const auto V=P+SheetGrid.At(P);
                    const auto T=Cover.Apply({-V.Y,V.Z,V.X});
                    return Point{T.Z,-T.X,T.Y};
                };
                const Point Across{0.,21.,0.},Up{0.,0.,5.6};
                const auto N=(Place(At+Across)-Place(At-Across)).Cross(Place(At+Up)-Place(At-Up));
                Facing=N*(1./std::max(.001,N.Length()));
            }
            const Point CenterBox=Loaded ? Point{X+32.,0.,58.} : Point{191.,0.,28.};
            const Point Extent=Loaded ? Point{112.,100.,58.} : Point{39.,94.,29.};
            // При обратном ходе стойки проверяем ориентацию ячеек
            // под нижним фартуком, на отбортовке и за кромками дверей.
            // При косом ударе крепление бампера может тянуть фартук,
            // даже если стойки уже разгружены.
            const Point Protect=ModelId==3 && Loaded ? Point{76.,85.,56.} :
                Shield ? Point{34.,78.,40.} : Point{};
            if (!Buffer.Overlay(Shared,CenterBox,Extent,[&](Point P,Point V)
            {
                const int J=P.Y>0. ? 1 : 0;
                const double W=Load[J]*Fade(X-P.X-5.,48.)*Fade(P.X-X-5.,32.)*
                    Fade(P.Z-44.,24.)*Fade(Y-std::abs(P.Y)-10.-Spread[J],25.);
                if (W>0.)
                {
                    const Point Pin{X,J ? Y : -Y,P.Z};
                    const auto Edge=Pin+Shared.At(Pin);
                    const double Height=Edge.Z-Center[J].Z;
                    // Задняя касательная, скруглённая по высоте.
                    // Запас на загиб стойки и интерполяцию 4 см у 2110, 6–8 см у 2114.
                    const double Rear=Center[J].X-Radius+Height*Height/(2.*Radius);
                    const double Margin=ModelId==3 ? 6.+.20*Spread[J] : 4.;
                    V.X-=W*std::clamp(Edge.X-Rear+Margin,0.,10.+Margin);
                }
                // Подкрылок опирается на протектор. У двери продолжаем
                // использовать ход стойки. Спереди сминается свес за
                // касательной, сохраняя 17% длины в предельном сжатии ограничителя.
                const auto A=P-Axle[J];
                const double Support=Load[J]*Fade(-A.X-12.,24.)*Fade(A.Z-34.,55.)*
                    Fade(std::abs(Axle[J].Y)-std::abs(P.Y)-12.,60.);
                if (Support>0.)
                {
                    auto Stop=Center[J]-Axle[J];
                    const double Forward=std::max(0.,A.X-(ModelId==3 ? 32. : 30.));
                    Stop.X-=std::min(.83*Forward,std::max(0.,Stop.X-V.X));
                    Stop.X-=4.*Fade(A.X+21.,22.);
                    // При смещении ступицы 2114 внутрь плечо шины подгибает
                    // переднюю стенку ниши вперёд и к мотору. Зазор подкрылка
                    // 2 см, после него нагрузка растёт с боковым ходом.
                    if (ModelId==3)
                    {
                        const double Pinch=6.*Fade(5.-(J ? -Stop.Y : Stop.Y),3.);
                        const double Shoulder=Pinch*Fade(32.-A.X,22.);
                        Stop.X+=Shoulder;
                        Stop.Y-=(J ? 1. : -1.)*Shoulder;
                    }
                    // Полка уходит под наружный лист. Часть поперечного
                    // и вертикального хода каркаса остаётся в складке.
                    Stop.Y+=.20*(V.Y-Stop.Y)-(J ? 8.:-8.)*Fade(-A.X,24.);
                    Stop.Z=.20*V.Z;
                    V=V+(Stop-V)*Support;
                }
                // Нижний щиток 2114 остаётся за загнутой облицовкой.
                // После её отрыва продолжает работать только упор колеса.
                if (Shield)
                {
                    const double Across=std::abs(P.Y);
                    const double Weight=Fade(37.-Across,20.)*Fade(177.-P.X,24.)*Fade(P.Z-45.,21.);
                    const double Seat=Fade(Across-33.,22.)*Fade(188.-P.X,38.)*Fade(P.Z-53.,19.);
                    if (Weight>0. || Seat>0.)
                    {
                        const auto Q=P+SheetGrid.At(P);
                        const auto T=Cover.Origin*100.+Cover.Apply({-Q.Y,Q.Z,Q.X});
                        const auto Target=Point{T.Z,-T.X,T.Y}-P;
                        const auto Gap=Target-V;
                        const double Angle=.38+.80*Fade(74.-Across,27.);
                        const Point N{std::cos(Angle),std::copysign(std::sin(Angle),P.Y),0.};
                        // При складывании усилителя оставляем место под
                        // толщину загнутого борта. В покое смещения нет.
                        const double Limit=std::min(4.2,Gap.Length());
                        V=V+N*(Weight*std::min(0.,Gap.Dot(N)-Limit));
                        // Усилитель и рёбра воздухозаборника сминаются
                        // за облицовкой. При обратном ходе сохраняется
                        // свобода скольжения, растяжения за бампер нет.
                        V=V+Facing*(Seat*std::min(0.,(Target-V).Dot(Facing)));
                        // Бампер оседает на уцелевшем болте уже после
                        // отскока стойки. Вблизи шины полку подпирает
                        // протектор даже при разгруженной подвеске.
                        const double Reach=Fade(55.-Across,14.)*Fade(A.Z-21.,19.)*Fade(32.-A.X,14.);
                        const double Bound=Center[J].X-Axle[J].X-.83*std::max(0.,A.X-32.);
                        V.X+=Reach*std::max(0.,Bound-V.X);
                    }
                }
                return V;
            },Protect,false,false,Relief)) return Shared;
            return Buffer;
        }
        if (!HasLive(1) || Parts[1].Axis.Mode>=2) return Shared;
        // У 2104 решётка усилителя и подкладка на основе находятся
        // непосредственно за номером. Их ход ограничен задней поверхностью
        // площадки, пока бампер удерживается на кузове.
        if (ModelId!=0) return Shared;
        const auto Fit=Supports(1,Shared);
        const auto Cover=Parts[1].Local(1);
        if (!Buffer.Overlay(Shared,Fit.At,{43.,54.,29.},[&](Point P,Point V)
        {
            const double W=Fade(std::abs(P.Y)-30.,24.)*Fade(std::abs(P.Z-Fit.At.Z)-11.,18.)*
                Fade(Fit.At.X-P.X-18.,25.);
            if (W>0.)
            {
                const auto Q=P+Surface(1,Fit,P,V);
                const double X=100.*Cover.Origin.Z+Cover.Apply({-Q.Y,Q.Z,Q.X}).Z;
                V.X+=W*std::min(0.,X-P.X-V.X);
            }
            return V;
        })) return Shared;
        return Buffer;
    }
    const PosadkaDamage::Field* Frozen(int I) const
    {
        return Snap[I].Texels.empty() ? nullptr : &Snap[I];
    }
    Pose Get(int I,const Frame& F) const
    {
        const auto& P=Parts[I];
        if (P.Axis.Mode<2) return P.Local(I);
        Pose R=P.Axis;
        R.Spin({0,1,0},F.Yaw);
        R.Origin=Turn(P.Position-F.Place(),F.Yaw)-R.Apply(P.Center+P.MassOffset);
        return R;
    }
};
}
