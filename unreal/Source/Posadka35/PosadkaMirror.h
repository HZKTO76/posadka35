// Зеркала 21214. Оси каркаса (-Y, Z, X), метры. Корпус и тяги
// движутся как одно жёсткое тело, пятка остаётся на передней двери.
#pragma once
#include "PosadkaPanels.h"

namespace PosadkaMirror
{
using PosadkaPanels::Pose;
using PosadkaPanels::Panel;
using PosadkaPanels::Plane;
using PosadkaPanels::Scene;
using PosadkaPanels::Norm;
using PosadkaPanels::Cross;
using PosadkaSoft::Vec;

struct Mount
{
    bool Sampled=false,Expedition=false,Lost=false;
    double Fold=0.,Work=0.;
    Pose Previous,LastBody;
    Panel::Edge Border{};
    bool Clipped=false;
    const Panel::Edge* Edge() const { return Clipped ? &Border : nullptr; }
    void FindEdge(int S,const Pose& Door,const Plane& Wall,const Scene& World)
    {
        Clipped=false;
        if (std::abs(Wall.Normal.Dot(Door.Forward))<.6) return;
        // Ищем границу от точки контакта к двери в плоскости удара.
        const Vec Side=Door.Right*(-S);
        const Vec Across=Side-Wall.Normal*Side.Dot(Wall.Normal);
        const Vec Out=Across*(1./Norm(Across));
        const Vec Step=Wall.Normal*.015;
        const auto Covered=[&](double Dist)
        {
            const Vec Q=Wall.At-Out*Dist;
            Plane Hit;
            return World.Trace(Q+Step,Q-Step,Hit) && Hit.Normal.Dot(Wall.Normal)>.995;
        };
        double Lo=0.,Hi=.24;
        if (Covered(Hi)) return;
        for (int K=0;K<9;++K)
        {
            const double Mid=.5*(Lo+Hi);
            if (Covered(Mid)) Lo=Mid;
            else Hi=Mid;
        }
        Border={Wall,{Wall.At-Out*Hi,Out}};
        Clipped=true;
    }
    std::unique_ptr<Panel> Free;

    static constexpr Vec Hinge(int S) { return {-.77*S,1.13,.54}; }
    static constexpr Vec Center(int S) { return {-.89*S,1.164,.45}; }
    static Vec At(const Pose& P,Vec V) { return P.Origin+P.Apply(V); }

    // Внешняя оболочка двух сеток, отступ до 1,38 мм.
    // Tests/FlankHull.py --padding-mm 1.3
    static const auto& Shape(int S)
    {
        static constexpr std::array<Vec,120> Right{{
            {-0.7824,1.1298,0.5587},{-0.9829,1.1483,0.4469},{-0.8617,1.2252,0.4644},{-0.9725,1.1504,0.4087},
            {-0.7547,1.1375,0.5265},{-0.9365,1.1022,0.4535},{-0.8158,1.1591,0.4317},{-0.9555,1.2042,0.4323},
            {-0.8542,1.2202,0.4276},{-0.9239,1.1073,0.4175},{-0.9490,1.1997,0.4693},{-0.7723,1.1076,0.5379},
            {-0.9682,1.1123,0.4171},{-0.8153,1.2048,0.4390},{-0.8365,1.1236,0.4305},{-0.9621,1.1172,0.4674},
            {-0.7657,1.1519,0.5436},{-0.9489,1.2000,0.4123},{-0.8240,1.2172,0.4701},{-0.9727,1.1837,0.4164},
            {-0.9753,1.1842,0.4483},{-0.9754,1.1157,0.4482},{-0.8748,1.2181,0.4800},{-0.7577,1.1211,0.5232},
            {-0.9719,1.1633,0.4659},{-0.9153,1.2173,0.4248},{-0.9267,1.2164,0.4552},{-0.9791,1.1354,0.4156},
            {-0.7812,1.1141,0.5515},{-0.7764,1.1455,0.5553},{-0.9620,1.1170,0.4103},{-0.8343,1.2193,0.4365},
            {-0.9638,1.1063,0.4496},{-0.8394,1.2150,0.4849},{-0.8217,1.2017,0.4308},{-0.8183,1.1397,0.4330},
            {-0.9774,1.1292,0.4575},{-0.9533,1.1056,0.4193},{-0.9642,1.1983,0.4498},{-0.9692,1.1828,0.4108},
            {-0.8115,1.1785,0.4341},{-0.9663,1.1824,0.4665},{-0.8726,1.1112,0.4309},{-0.9815,1.1627,0.4285},
            {-0.9042,1.2170,0.4203},{-0.9137,1.2130,0.4740},{-0.9790,1.1629,0.4154},{-0.9619,1.1973,0.4179},
            {-0.9533,1.1060,0.4609},{-0.9724,1.1247,0.4106},{-0.7569,1.1455,0.5302},{-0.7619,1.1139,0.5263},
            {-0.8730,1.2231,0.4311},{-0.8289,1.2135,0.4313},{-0.8435,1.2215,0.4765},{-0.9449,1.2078,0.4205},
            {-0.9775,1.1698,0.4573},{-0.9780,1.1216,0.4290},{-0.8942,1.2209,0.4692},{-0.9510,1.1083,0.4136},
            {-0.9449,1.2077,0.4618},{-0.9707,1.1323,0.4661},{-0.9679,1.1126,0.4587},{-0.8416,1.2235,0.4673},
            {-0.9681,1.1904,0.4587},{-0.9806,1.1277,0.4473},{-0.8734,1.1134,0.4250},{-0.8242,1.2169,0.4512},
            {-0.8942,1.2227,0.4413},{-0.9338,1.2097,0.4163},{-0.9806,1.1699,0.4473},{-0.9755,1.1631,0.4101},
            {-0.9261,1.1029,0.4365},{-0.8516,1.2245,0.4473},{-0.8266,1.2155,0.4792},{-0.9592,1.1959,0.4125},
            {-0.8155,1.1975,0.4334},{-0.9705,1.1912,0.4302},{-0.7552,1.1298,0.5228},{-0.9763,1.1431,0.4100},
            {-0.9797,1.1490,0.4570},{-0.9757,1.1228,0.4160},{-0.7814,1.1385,0.5579},{-0.9635,1.1066,0.4311},
            {-0.7832,1.1213,0.5563},{-0.7775,1.1093,0.5451},{-0.8471,1.1228,0.4270},{-0.9467,1.2092,0.4521},
            {-0.8134,1.1522,0.4338},{-0.8176,1.2117,0.4522},{-0.9781,1.1771,0.4291},{-0.7677,1.1092,0.5308},
            {-0.7752,1.1113,0.5457},{-0.9652,1.1146,0.4116},{-0.8629,1.2231,0.4738},{-0.7696,1.1476,0.5500},
            {-0.8198,1.2106,0.4386},{-0.7605,1.1502,0.5364},{-0.7711,1.1503,0.5501},{-0.9351,1.1042,0.4219},
            {-0.9703,1.1108,0.4302},{-0.9822,1.1414,0.4285},{-0.8832,1.2242,0.4614},{-0.9256,1.2145,0.4647},
            {-0.7612,1.1155,0.5288},{-0.9550,1.1039,0.4324},{-0.8743,1.2177,0.4231},{-0.9617,1.1971,0.4595},
            {-0.9554,1.1036,0.4508},{-0.8286,1.1283,0.4317},{-0.8527,1.2229,0.4339},{-0.8737,1.2208,0.4252},
            {-0.8568,1.1550,0.4968},{-0.8604,1.1459,0.4952},{-0.8655,1.1679,0.4929},{-0.8750,1.1669,0.4926},
            {-0.8940,1.1645,0.4906},{-0.9035,1.1632,0.4890},{-0.9225,1.1602,0.4846},{-0.9511,1.1549,0.4748},
        }};
        static constexpr auto Left=[]
        {
            auto Points=Right;
            for (auto& P:Points) P.X=-P.X;
            return Points;
        }();
        return S<0 ? Left : Right;
    }
    static Pose Swivel(int S,double Angle,Vec Shift)
    {
        Pose R;
        R.Spin({0,1,0},-S*Angle);
        R.Origin=Hinge(S)+Shift-R.Apply(Hinge(S));
        return R;
    }
    Pose Render(int S,Vec Shift) const
    {
        if (!Free) return Swivel(S,Fold,Shift);
        Pose R=Free->Axis;
        R.Origin=Free->Position-R.Apply(Free->Center);
        return R;
    }
    static Vec Deflection(int S,const PosadkaPanels::Rack& Rack,const PosadkaDamage::Field& Grid)
    {
        const int I=S<0 ? 8 : 9;
        const PosadkaDamage::Point Site{54.,77.*S,113.};
        const auto* Snapshot=Rack.Frozen(I);
        const auto D=Snapshot ? Snapshot->At(Site) : Rack.Live(I,Grid,Site);
        return Vec{-D.Y,D.Z,D.X}*.01;
    }

    // Узел может оказаться между полотном и скользящей машиной. Берём
    // ближайшую грань поперечного сечения, а не бесконечную стенку двери.
    void AgainstBody(const Pose& Body,double Dt)
    {
        auto& P=*Free;
        const Vec D=P.Position-Body.Origin;
        if (D.Squared()>8.) return;
        const Vec Local{D.Dot(Body.Right),D.Dot(Body.Up),D.Dot(Body.Forward)};
        const double Sign=Local.X>0. ? 1. : -1.;
        Vec Normal{};
        double Gap=-10.;
        const auto Face=[&](Vec N,double Limit)
        {
            const double Dist=(N.Dot(Local)-Limit)/Norm(N);
            if (Dist>Gap) { Gap=Dist; Normal=N*(1./Norm(N)); }
        };
        Face({Sign,0.,0.},.820);
        if (Expedition)
        {
            Face({Sign,.19,0.},1.035);
            Face({Sign,.266,.35},1.290);
            Face({0.,1.,0.},1.87);
            Face({0.,.91,1.},2.05);
            Face({0.,1.,-1.},3.38);
        }
        else
        {
            Face({Sign,.266,0.},1.094);
            Face({0.,1.,0.},1.637);
            Face({Sign,.75,0.},1.885);
            Face({0.,.91,1.},1.67);
        }
        Face({0.,0.,-1.},1.76);
        Face({0.,-1.,0.},-.33);
        if (Gap>.21) return;
        const Vec N=Body.Apply(Normal);
        const Vec Near=Local-Normal*Gap;
        const Vec Now=At(Body,Near);
        const Vec Motion=(Now-At(LastBody,Near))*(1./Dt);
        P.Velocity=P.Velocity-Motion;
        P.Resolve({Now,N});
        P.Velocity=P.Velocity+Motion;
        P.Constrain(true,Edge());
        // При зажиме кромки контактные силы разворачивают корпус
        // вокруг второй опоры. Проекция не разгоняет центр масс.
        if (P.Nearby.Count && N.Dot(P.Nearby.Faces[0].Normal)<-.65)
        {
            const auto& Road=P.Nearby.Faces[0];
            for (int K=0;K<9;++K)
            {
                Vec A{},B{};
                double Bottom=0.,Inside=0.;
                for (int J=0;J<P.Contacts;++J)
                {
                    const Vec V=P.ArmAt(J);
                    if (V.Dot(N)<Inside) { Inside=V.Dot(N); A=V; }
                    if (V.Dot(Road.Normal)<Bottom) { Bottom=V.Dot(Road.Normal); B=V; }
                }
                const double Press=-Inside-(P.Position-Now).Dot(N);
                if (Press<=.00005) break;
                const Vec Turn=Cross(A,N)+Cross(B,Road.Normal);
                const double Arm=Norm(Turn);
                if (Arm<.001) break;
                P.Axis.Spin(Turn*(1./Arm),std::min(.02,.78*Press/Arm));
                P.Position=P.Position+N*Press;
                P.Constrain(true,Edge());
            }
        }
    }
    void Fly(double Dt,const Scene& World,const Pose* Body=nullptr,double FrameDt=0.)
    {
        if (!Free || !Free->Moving) return;
        for (int K=0;K<4 && Free->Moving;++K)
        {
            Free->Fly(.25*Dt,&World,false,Edge());
            // Panel::Settle останавливает полёт за краем карты.
            // Отделившаяся деталь без опоры там больше не рисуется.
            if (!Free->Moving && !Free->Grounded) { Lost=true; return; }
            if (Body && FrameDt>0.)
            {
                const double T=.25*(3-K)*Dt/FrameDt;
                Pose Mid=*Body;
                Mid.Origin=Mid.Origin+(LastBody.Origin-Mid.Origin)*T;
                Mid.Right=Mid.Right+(LastBody.Right-Mid.Right)*T;
                Mid.Up=Mid.Up+(LastBody.Up-Mid.Up)*T;
                Mid.Forward=Mid.Forward+(LastBody.Forward-Mid.Forward)*T;
                AgainstBody(Mid,FrameDt*(1.-T));
            }
        }
    }
    void Release(int S,const Pose& Now,const Plane& Wall,double Dt,double Fraction,const Scene& World)
    {
        Free=std::make_unique<Panel>();
        auto& P=*Free;
        P.Wake();
        P.Center=Center(S);
        P.ContactGap=0.;
        P.Axis=Now;
        P.Axis.Mode=2;
        const Vec From=At(Previous,P.Center),To=At(Now,P.Center);
        P.Position=From+(To-From)*Fraction;
        P.Launch=From;
        P.Velocity=(To-From)*(1./Dt);
        P.Omega=(Cross(Previous.Right,Now.Right)+Cross(Previous.Up,Now.Up)+
                 Cross(Previous.Forward,Now.Forward))*(.5/Dt);
        P.Floor=P.Position.Y;
        // Последние восемь точек уточняют вогнутый стык штока с
        // передней кромкой. Они нужны только на торце короткой стены.
        const auto& Points=Shape(S);
        const int Count=int(Points.size())-(Clipped ? 0 : 8);
        for (int J=0;J<Count;++J) P.Support[P.Contacts++]=Points[J]-P.Center;
        P.Bounds();
        P.Half=(P.High-P.Low)*.5;
        // Удар в конкретную кромку порождает вращение. После срыва
        // используем те же трение, отскок и сон, что у оторванного листа.
        P.Resolve(Wall,Edge());
        if (Fraction<1.) Fly((1.-Fraction)*Dt,World);
    }
    void Step(int S,double Dt,const Pose& Door,Vec Shift,const Scene& World)
    {
        auto Attached=[&](double Angle)
        {
            Pose R=Swivel(S,Angle,Shift);
            PosadkaLampPose::Compose(R,Door);
            return R;
        };
        const Pose Now=Attached(Fold);
        const Vec Travel=At(Now,Center(S))-At(Previous,Center(S));
        // Вход в гараж и смена машины не создают удара вдоль пути переноса.
        if (!Sampled || Travel.Squared()>1. || Dt<=0.)
        {
            Work=0.;
            Border={};
            Clipped=false;
            Previous=Now;
            Sampled=true;
            return;
        }
        Work=std::max(0.,Work-2.*Dt);
        const Vec Tip{-.9816*S,1.148,.447};
        const Vec Front=Travel.Dot(Door.Forward)<0. ?
            Vec{-.97249*S,1.1504,.41003} : Vec{-.875*S,1.167,.49255};
        double First=2.;
        Plane Wall{};
        Vec Motion{};
        for (const Vec Probe:{Tip,Front})
        {
            const auto A=At(Previous,Probe),B=At(Now,Probe);
            const auto D=B-A;
            if (D.Squared()<1.e-10) continue;
            Plane Hit;
            if (!World.Trace(A,B,Hit) || D.Dot(Hit.Normal)>=-1.e-7) continue;
            const double T=std::clamp((Hit.At-A).Dot(D)/D.Squared(),0.,1.);
            if (T<First) { First=T; Wall=Hit; Motion=D*(1./Dt); }
        }
        // При дальнейшем медленном нажиме противоположная кромка
        // корпуса может выйти вперёд. Старую плоскость используем лишь
        // для выбора точки, касание заново подтверждаем лучом.
        if (Fold!=0. && First>1. && Travel.Dot(Border.Face.Normal)<-1.e-7)
        {
            const Vec N=Border.Face.Normal;
            double Gap=.0;
            Vec Lead{};
            for (const auto V:Shape(S))
            {
                const Vec Q=At(Now,V);
                if (Clipped && Border.Outside(Q)) continue;
                const double D=(Q-Border.Face.At).Dot(N);
                if (D<Gap) { Gap=D; Lead=V; }
            }
            if (Gap<0.)
            {
                const Vec A=At(Previous,Lead),B=At(Now,Lead),D=B-A;
                Plane Hit;
                if (D.Dot(N)<-1.e-7 && World.Trace(A+N*.003,B,Hit) && Hit.Normal.Dot(N)>.995)
                {
                    First=std::clamp(1.-Gap/D.Dot(N),0.,1.);
                    Motion=D*(1./Dt);
                    Wall=Hit;
                }
            }
        }
        if (First<=1.)
        {
            Border.Face=Wall;
            FindEdge(S,Door,Wall,World);
            const double Closing=-Motion.Dot(Wall.Normal);
            const double Slip=Norm(Motion+Wall.Normal*Closing);
            const double Drag=std::min(2.*Closing,.36*Slip);
            // Оценка работы на фиксаторе при массе узла 0,46 кг.
            // Порог и допустимый поворот требуют натурной калибровки.
            Work+=.23*(Closing*Closing+Drag*Drag);
            const double Along=Motion.Dot(Door.Forward);
            const double Direction=Along<-.15 ? -1. : 1.;
            const auto Room=[&](double Angle)
            {
                const Pose R=Attached(Angle);
                double Gap=1.;
                for (auto V:Shape(S))
                {
                    const Vec Site=At(R,V);
                    if (!Clipped || !Border.Outside(Site))
                        Gap=std::min(Gap,(Site-Wall.At).Dot(Wall.Normal));
                }
                return Gap;
            };
            // До упора фиксатор проворачивается. На узкой преграде
            // нельзя оторвать весь борт, чтобы освободить зеркало.
            const double Stop=Direction>0. ? .45 : -1.15;
            if (Work>=3.6 || Room(Stop)<.001)
            {
                Release(S,Now,Wall,Dt,First,World);
                return;
            }
            double Lo=Fold,Hi=Stop;
            for (int K=0;K<9;++K)
            {
                const double Mid=.5*(Lo+Hi);
                if (Room(Mid)<.002) Lo=Mid;
                else Hi=Mid;
            }
            Fold=Hi;
        }
        Previous=Attached(Fold);
    }
};

struct Pair
{
    Mount Side[2];
    bool Broken() const { return Side[0].Free || Side[1].Free || Side[0].Fold!=0. || Side[1].Fold!=0.; }
    bool Moving() const
    {
        for (auto& M:Side) if (M.Free && M.Free->Moving) return true;
        return false;
    }
    void Pause()
    {
        for (auto& M:Side) { M.Sampled=false; M.Work=0.; M.Border={}; M.Clipped=false; }
    }
    void Step(double Dt,const Pose& Body,const PosadkaPanels::Rack& Rack,
              PosadkaDamage::Field& Grid,const Scene& World,
              const PosadkaSoft::Body* Shell=nullptr,bool Expedition=false)
    {
        // На 30 Гц поле, загруженное на видеокарту, может отставать
        // на четыре шага. Пробуем обе пятки прямо на текущей решётке.
        using PosadkaDamage::Point;
        constexpr Point Sites[2]={{54.,-77.,113.},{54.,77.,113.}};
        Point Offset[2]{};
        const bool Updated=Shell && (!Side[0].Free || !Side[1].Free) &&
                           Grid.SampleStruts(Shell->Positions(),Sites,Offset);
        for (int I=0;I<2;++I)
        {
            auto& M=Side[I];
            M.Expedition=Expedition;
            if (M.Free)
            {
                const bool Near=M.Sampled && (Body.Origin-M.LastBody.Origin).Squared()<=1. &&
                    Body.Up.Dot(M.LastBody.Up)>.9 && Body.Forward.Dot(M.LastBody.Forward)>.9;
                M.Fly(Dt,World,Near ? &Body : nullptr,Dt);
                M.LastBody=Body;
                M.Sampled=true;
                continue;
            }
            M.LastBody=Body;
            auto Door=Rack.Get(8+I,{});
            if (Door.Mode>=2) { M.Sampled=false; continue; }
            PosadkaLampPose::Compose(Door,Body);
            const int S=I ? 1 : -1;
            const auto& D=Offset[I];
            const Vec Move=Updated ? Vec{-D.Y,D.Z,D.X}*.01 : Mount::Deflection(S,Rack,Grid);
            M.Step(S,Dt,Door,Move,World);
        }
    }
};
}
