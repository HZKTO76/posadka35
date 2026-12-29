// Зажатие шины в смятой колёсной нише, пробой и нагрузка на корд.
// Поле и вылет в см UE. Для движения, импульса и работы используются СИ.
#pragma once
#include "PosadkaStrut.h"
#include "PosadkaSideKerb.h"
#include "PosadkaSidewallBand.h"

namespace PosadkaDamage
{
struct Wheelhouse
{
    static constexpr double Down=-.5*std::numbers::pi;
    struct Probes
    {
        Point Site[16]{},Move[16]{};
        void Set(int I,Point Hub,double Radius)
        {
            Site[I]=StrutSite(I,Hub);
            // Обе кромки на уровне середины протектора и верхняя опора.
            // Замер на каркасе до визуальной поправки листа о колесо.
            Site[4+I]=Hub+Point{Radius+5.,0.,5.};
            Site[8+I]=Hub+Point{-Radius-5.,0.,5.};
            Site[12+I]=Hub+Point{0.,0.,Radius+7.};
        }
        void Read(const Field& Grid)
        {
            for (int K=0;K<16;++K) Move[K]=Grid.At(Site[K]);
        }
    };
    struct Clearance
    {
        double Nose=0.,Tail=0.,Top=0.;
        void Measure(const Probes& P,int I,Point Shift)
        {
            Nose=Shift.X-P.Move[4+I].X;
            Tail=P.Move[8+I].X-Shift.X;
            Top=-P.Move[12+I].Z;
        }
        // Сжатие оцениваем сверх хода исправной подвески. Наклон
        // повёрнутого колеса меняет проекцию плеча протектора.
        double Pinch(double Radius,double HalfWidth,double Angle,double Rise,double& At) const
        {
            const double Extra=std::abs(std::sin(Angle))*HalfWidth*.76+
                (std::abs(std::cos(Angle))-1.)*Radius;
            const double End=std::max(Nose,Tail)+Extra-5.;
            const double Crown=Top+std::min(Rise,6.)-8.;
            At=Crown>End ? -Down : Nose>Tail ? 0. : std::numbers::pi;
            return .01*std::max({End,Crown,0.});
        }
    };
    struct Patch
    {
        Clearance Gap;
        SideKerb::Tracker Kerb;
        double ShiftZ=0.,Toe=0.,Side=0.,Width=0.;
        double Lost=0.,LastRoad=0.,LastPinch=0.;
        bool WasDown=false,Airborne=false;
        // Координаты последней опоры и горизонтальная нормаль порога
        // в мировых осях. Нулевая нормаль — стенд с поперечным порогом.
        double ProbeX=0.,ProbeY=0.,EdgeX=0.,EdgeY=0.;
        bool SteepGap=false,HaveProbe=false,Interrupted=false;
        // Одиночная кромка, без накопления реакции за прошлые шаги.
        double LastGrade=0.,EdgeRise=0.,RimImpulse=0.,RimWork=0.,RimAngle=0.;
        double Roll=1.,Pinch=0.,Force=0.,MetalSlip=0.;
        double FrictionJ=0.,HotJ=0.;

        // Место зажатия закреплено на кузове. Материал вращается вместе
        // с колесом. Считаем по конечной позе, не меняя историю удара.
        Point Imprint(const PosadkaDrive::State& D,int I,double Angle,double Stroke,double Spin) const
        {
            if (Gap.Nose<=0. && Gap.Tail<=0. && Gap.Top<=0.) return {};
            const auto& T=D.Tyres;
            const double Lip=T.Flange(I);
            if (!(Lip>0. && Lip<27.98 && T.RimScale>0.) || T.Bare(I)) return {};
            double At=0.;
            const double S=Gap.Pinch(100.*D.Spec.WheelRadius,Width,Angle,Stroke+ShiftZ,At);
            if (!(S>0.)) return {};
            // Зазор каркаса включает изгиб металла. Резина принимает
            // только часть хода. Оставляем 5 мм вокруг закраины и
            // положительный наклон протектора в TYRE_CONTACT.
            const double Limit=.4*(28.48-Lip-.5);
            const double Depth=Limit*std::tanh(100.*S/(T.RimScale*Limit));
            return {Depth*std::cos(Spin+At),0.,Depth*std::sin(Spin+At)};
        }

        // Визуальная оценка работы трения на закраине. Не возвращаем
        // её в уравнения движения и не даём вспышку от чистого качения.
        double SparkLevel(bool Steel,bool Asphalt,double Wetness)
        {
            if (!Steel || !Asphalt || !(FrictionJ>0.))
            {
                HotJ=0.;
                return 0.;
            }
            const double Dry=1.-std::clamp(Wetness,0.,1.);
            HotJ=.993*HotJ+FrictionJ*Dry*Dry;
            if (HotJ<160.) return 0.;
            const double Level=std::clamp(HotJ/90.,1.,4.);
            HotJ=0.;
            return Level;
        }
    } Wheel[4]{};
    // Путь, пройденный со старой скоростью до первого контакта в подшаге.
    Point BeforeHit{};

    static double Section(const PosadkaDrive::State& D,int I)
    {
        const double Seat=D.Tyres.Flange(I);
        return D.Spec.WheelRadius*(1.-(Seat>0. ? Seat : 19.1)/28.08);
    }
    static double MassAt(const PosadkaDrive::State& D,int I)
    {
        return D.Spec.Kg*.5*(I<2 ? D.StaticBias() : 1.-D.StaticBias());
    }

    // Contact и Normal в локальных осях кузова. Ширина препятствия
    // расширяет область только по касательной, не вглубь кузова.
    static bool StrikeAt(PosadkaDrive::State& D,int I,Point Hub,Point Contact,Point Normal,
                         double HalfWidth,double Speed,double Span,double Spin,double Steering,
                         double HalfHeight=0.,StrikeAxes Axes={},StrikeSupport Floor={})
    {
        if (I<0 || I>=4 || !(Speed>1.5) || D.Tyres.Overturned || D.Tyres.Bare(I)) return false;
        const Point V=Contact-Hub;
        const double R=D.Spec.WheelRadius;
        const double C=std::cos(Steering),S=std::sin(Steering);
        const double X=V.X*C+V.Y*S,Y=V.Y*C-V.X*S;
        const double Side=I%2 ? 1. : -1.;
        const double In=-Side*(Normal.Y*C-Normal.X*S);
        const double Z=V.Z;
        if (!(In>=.35 && HalfHeight>=0. && std::isfinite(HalfHeight))) return false;
        const double Flange=D.Tyres.Flange(I);
        const double AtRim=Flange>0. ? .01*Flange*D.Tyres.RimScale : R-Section(D,I);
        double Angle,Overlap;
        if (HalfHeight>0.)
        {
            Axes.DefaultTangent(Normal);
            const auto Local=[&](Point P){return Point{P.X*C+P.Y*S,P.Y*C-P.X*S,P.Z};};
            const auto Hit=SidewallBand::Intersect({X,Y,Z},{Local(Axes.Across),Local(Axes.Rise)},
                Span,HalfHeight,Side,HalfWidth,AtRim,R,{Local(Floor.Up),Floor.Height});
            if (Hit.Overlap<=0.) return false;
            Angle=Hit.Angle+Spin;
            Overlap=Hit.Overlap;
        }
        else
        {
            if (Y*Side<-.025 || Y*Side>HalfWidth+.105 || std::abs(Z)>R) return false;
            // Горизонтальная полоса контакта должна пересечь резину между
            // металлом и плечом. Узкий удар в центр диска корда не касается.
            const double Reach=std::clamp(Span,0.,.55);
            const double Edge=std::max(0.,std::abs(X)-Reach);
            const double Inside=std::hypot(std::abs(X)+Reach,Z)-AtRim;
            if (!(AtRim<R) || Inside<=0. || Edge*Edge+Z*Z>=R*R) return false;
            // Первые 10 мм перекрытия над закраиной нагружают боковину частично.
            Overlap=std::clamp(std::min((R-std::hypot(Edge,Z))/.075,Inside/.010),0.,1.);
            // Центр широкой полосы может прийтись на обод или за пределы колеса.
            // Выбираем ближайшую к нему точку на доступной хорде боковины.
            const double Inner=std::sqrt(std::max(0.,AtRim*AtRim-Z*Z));
            const double Outer=std::sqrt(R*R-Z*Z);
            const double Site=std::copysign(std::clamp(std::abs(X),Inner,Outer),X);
            Angle=std::atan2(Z,Site)+Spin;
        }
        const double HitSpeed=Speed*In*std::sqrt(Overlap);
        const bool Cord=D.Tyres.Strike(I,PosadkaTyres::Failure::Sidewall,HitSpeed,MassAt(D,I),Section(D,I),Angle);
        const bool Released=D.Tyres.Bead[I].Impact(Side,HitSpeed,MassAt(D,I),HalfWidth*2.,D.Tyres.Air[I],Angle);
        if (Released) D.Tyres.Mask|=1u<<I;
        return Cord || Released;
    }

    // Скорость сближения плеча шины с верхним ребром уступа. Уклон
    // опорной плоскости вычитается из высоты следующей пробы.
    void RoadHit(PosadkaDrive::State& D,int I,double Road,bool DownNow,double Spin)
    {
        RoadHit(D,I,Road,DownNow,Spin,D.Forward()*std::tan(D.Pitch)-D.Right()*std::tan(D.Roll));
    }

    // Недостоверный луч прерывает измерение перепада, но не полёт.
    // Иначе на подъёме вычтем скорость дороги только за один из шагов
    // и получим мнимую ступень при следующем попадании.
    void InterruptRoad(int I)
    {
        auto& W=Wheel[I];
        W.Interrupted=true;
        W.SteepGap=W.HaveProbe=false;
        W.EdgeRise=W.EdgeX=W.EdgeY=0.;
        W.Kerb={};
    }

    static double RiseAt(const Patch& W,double Road,double Grade)
    {
        if (W.Interrupted) return 0.;
        // На переломе уклона одна касательная уже может стать горизонтальной.
        const double Elapsed=PosadkaDrive::StepTime*(W.SteepGap ? 2. : 1.);
        return Road-W.LastRoad-Elapsed*std::max(Grade,W.LastGrade);
    }

    // Только при подъёме на ступень измеряем направление её стенки.
    // Два вертикальных луча на плоских участках не различают скользящий
    // и поперечный наезд. У фаски возможна одна проба без опоры между ними.
    template<class Probe>
    void RoadSample(PosadkaDrive::State& D,int I,double Road,bool DownNow,double Spin,double Grade,
                    double X,double Y,Point Wall,Probe&& Trace,double OffsetX=0.,double OffsetY=0.,
                    double NormalZ=1.)
    {
        auto& W=Wheel[I];
        // Если вертикальная проба попала в фаску, её нормаль уже известна.
        // Сохраняем её ровно до следующей пробы. Опоры на самой фаске нет.
        double NX=W.SteepGap ? W.EdgeX : 0.,NY=W.SteepGap ? W.EdgeY : 0.;
        W.EdgeRise=W.EdgeX=W.EdgeY=0.;
        if (!DownNow && W.WasDown && W.HaveProbe && !W.SteepGap && !D.Tyres.Overturned &&
            Wall.X*Wall.X+Wall.Y*Wall.Y>.36)
        {
            W.EdgeX=Wall.X;
            W.EdgeY=Wall.Y;
            W.SteepGap=true;
            return;
        }
        const double Rise=RiseAt(W,Road,Grade);
        if (W.HaveProbe && W.WasDown && DownNow && !D.Tyres.Overturned &&
            Rise>.018 && Rise<D.Spec.WheelRadius)
        {
            const double DX=X-W.ProbeX,DY=Y-W.ProbeY;
            const double Dist=std::hypot(DX,DY);
            if (Dist>1.e-6 && Dist<2. &&
                (W.SteepGap || Trace(W.ProbeX,W.ProbeY,X,Y,.5*(Road+W.LastRoad),NX,NY)))
            {
                const double L=std::hypot(NX,NY);
                if (L>.6)
                {
                    // Направим нормаль к верхней площадке независимо от
                    // порядка вершин. Отрицательная проекция — отъезд.
                    const double Scale=std::copysign(1./L,DX*NX+DY*NY);
                    W.EdgeX=NX*Scale;
                    W.EdgeY=NY*Scale;
                }
            }
        }
        const bool Measured=W.EdgeX!=0. || W.EdgeY!=0.;
        double Speed=D.Forward(),Along=1.;
        if (Measured)
        {
            Speed=std::max(0.,W.EdgeX*(D.Vx-D.YawRate*OffsetY)+W.EdgeY*(D.Vy+D.YawRate*OffsetX));
            const double A=D.Yaw+W.Toe+(I<2 ? D.WheelAngle(W.Side) : 0.);
            Along=W.EdgeX*std::cos(A)+W.EdgeY*std::sin(A);
        }
        if (W.WasDown && DownNow && W.Kerb.Passed(X,Y,Rise,W.EdgeX,W.EdgeY))
        {
            // Тот же уступ уже принял нагрузку боковины до прихода оси.
            // Сама вертикальная опора обновилась в Drive.Support.
            W.SteepGap=false;
            W.LastRoad=Road;
            W.LastGrade=Grade;
        }
        else ApplyRoad(D,I,Road,DownNow,Spin,Grade,Speed,Along,NormalZ);
        W.ProbeX=X;
        W.ProbeY=Y;
        W.HaveProbe=DownNow;
    }

    template<class Probe>
    void SideSample(PosadkaDrive::State& D,int I,const SideKerb::Surface& P,bool Supported,
                    double Spin,bool Locked,Probe&& Trace)
    {
        auto& W=Wheel[I];
        if (!Supported || D.Tyres.Overturned || W.EdgeRise>0.)
        {
            if (!W.SteepGap) W.Kerb={};
            return;
        }
        const double A=W.Toe+(I<2 ? D.WheelAngle(W.Side) : 0.);
        const double Rate=Locked ? 0. : D.WheelSpeed(P.Arm.X,P.Arm.Y,A)*W.Roll*
            D.Spec.WheelRadius/D.Tyres.RollingRadius(I,D.Spec.WheelRadius);
        W.Kerb.Find(D,I,P,Spin,A,W.Width*.01,Rate,Trace);
    }

    void RoadHit(PosadkaDrive::State& D,int I,double Road,bool DownNow,double Spin,double Grade)
    {
        auto& W=Wheel[I];
        W.HaveProbe=false;
        W.EdgeX=W.EdgeY=0.;
        ApplyRoad(D,I,Road,DownNow,Spin,Grade,D.Forward(),1.,1.);
    }
    void ApplyRoad(PosadkaDrive::State& D,int I,double Road,bool DownNow,double Spin,double Grade,
                   double U,double Along,double NormalZ)
    {
        auto& W=Wheel[I];
        W.EdgeRise=0.;
        const double Step=RiseAt(W,Road,Grade);
        W.Interrupted=W.SteepGap=false;
        const double R=D.Spec.WheelRadius;
        if (DownNow && !D.Tyres.Overturned)
        {
            if (!W.WasDown)
            {
                // Grade — скорость изменения высоты под ступицей. Умножение
                // на Nz даёт скорость сближения по нормали даже на подъёме
                // и при движении поперёк склона. Первый луч при установке
                // машины без истории отрыва сохраняет прежнюю проверку падения.
                const double Closing=(Grade-D.Vz)*NormalZ;
                if ((W.Airborne || D.Vz<-.5) && Closing>.5)
                    D.Tyres.Strike(I,PosadkaTyres::Failure::BottomOut,Closing,MassAt(D,I),
                        Section(D,I),Spin+Down);
            }
            else if (W.WasDown && Step>.018 && Step<R)
            {
                // Давление именно ДО наезда. Событие не должно возникнуть от
                // прокола, который только что вызвала эта же ступенька.
                if (D.Tyres.Air[I]<.40) W.EdgeRise=Step;
                const double Alpha=std::acos(1.-Step/R);
                // Продавливающаяся шина и скруглённое плечо гасят мелкий стык.
                const double Closing=std::abs(U)*std::sin(Alpha)*PosadkaDrive::Smooth(.018,.080,Step);
                D.Tyres.Strike(I,PosadkaTyres::Failure::BottomOut,Closing,MassAt(D,I),
                    Section(D,I),Spin+Down+PosadkaTyres::RimDamage::SiteOffset(Alpha,U,Along));
            }
        }
        // Одиночная фаска в RoadSample возвращается до ApplyRoad.
        // Потеря луча при перевороте также не означает прыжка.
        W.Airborne=!DownNow && !D.Tyres.Overturned;
        W.WasDown=DownNow;
        W.LastRoad=Road;
        W.LastGrade=Grade;
    }

    double Squeeze(PosadkaDrive::State& D,int I,double A,double Travel,double Spin)
    {
        if (I<0 || I>=4) return Down;
        constexpr double H=PosadkaDrive::StepTime;
        auto& W=Wheel[I];
        if (D.Tyres.Bare(I))
        {
            W.Pinch=W.LastPinch=0.;
            return Down;
        }
        const double R=D.Spec.WheelRadius,SectionM=Section(D,I);
        double At=0.;
        W.Pinch=W.Gap.Pinch(R*100.,W.Width,A,Travel+W.ShiftZ,At);
        // При сжатии до закраины диска учитываем энергию закрытия
        // зазора. Повторять тот же удар на каждом шаге нельзя.
        const double Crimp=.72*SectionM;
        if (W.Pinch>=Crimp && W.LastPinch<Crimp)
            D.Tyres.Strike(I,PosadkaTyres::Failure::Pinch,(W.Pinch-W.LastPinch)/H,
                           MassAt(D,I),SectionM,Spin+At);
        // Даже медленное смятие может пережать корд ободом.
        // Первые 9 мм сверх профиля допускаем на изгиб кромки крыла.
        const double Bottom=SectionM+.009;
        if (W.Pinch>Bottom && W.LastPinch<=Bottom)
            D.Tyres.Crush(I,W.Pinch-.009,SectionM,Spin+At);
        W.LastPinch=W.Pinch;
        return At;
    }

    // Один фиксированный шаг. При упоре в арку крутящий момент
    // передаётся на дорогу только в пределах сцепления этой шины.
    void Step(PosadkaDrive::State& D,const PosadkaDrive::Contact (&Hub)[4],const bool (&Touch)[4],
              const double (&Travel)[4],const double (&Spin)[4],bool Handbrake)
    {
        BeforeHit={};
        for (auto& W:Wheel)
        {
            W.RimImpulse=W.RimWork=W.RimAngle=W.MetalSlip=W.FrictionJ=0.;
            W.Kerb.J=W.Kerb.Work=0.;
            if (D.Tyres.Overturned) { W.EdgeRise=0.; W.Kerb={}; }
        }
        if (D.Tyres.Overturned) return;
        using namespace PosadkaDrive;
        constexpr double H=StepTime, Inertia=1.35;
        constexpr double RollingMass=13.; // I/R² для колеса в сборе, кг
        const double C=std::cos(D.Yaw),S=std::sin(D.Yaw);
        // Обе стороны оси встречают порог одновременно. Все импульсы
        // считаем по одной скорости шасси, иначе появляется ложное рыскание.
        // Каждый J не больше 0,22 эффективной массы, умноженной на |U|.
        // Суммарно для четырёх колёс даже вдоль одной оси это меньше 1.
        double HitX=0.,HitY=0.,HitYaw=0.,Trip=0.,RollBudget=0.;
        for (int I=0;I<4;++I)
        {
            auto& W=Wheel[I];
            const double Rise=W.EdgeRise;
            W.EdgeRise=0.;
            if (!Touch[I] || Rise>0.) W.Kerb.Pending={};
            if (!Touch[I]) continue;
            if (!(Rise>0.))
            {
                if (W.Kerb.Pending.Speed<=0.) continue;
                const auto Side=W.Kerb.Take(D,I,MassAt(D,I),W.Width*.01,Section(D,I));
                const double Delta=W.Kerb.J/D.Spec.Kg;
                BeforeHit=BeforeHit+Side.N*(Delta*Side.Time);
                HitX+=Delta*Side.N.X;
                HitY+=Delta*Side.N.Y;
                HitYaw+=Delta*Side.Lever/Inertia;
                const double Arm=std::max(.28,D.MassHeight-D.Lowering)-Side.Height;
                Trip+=Delta*(C*Side.N.Y-S*Side.N.X)*Arm;
                RollBudget+=.10*Delta*Side.Speed;
                if (Side.Metal>0.)
                {
                    W.RimImpulse=W.Kerb.J*Side.Metal;
                    W.RimWork=W.Kerb.Work;
                    W.RimAngle=W.Kerb.Site;
                }
                continue;
            }
            const double A=W.Toe+(I<2 ? D.WheelAngle(W.Side) : 0.);
            const bool Measured=W.EdgeX!=0. || W.EdgeY!=0.;
            const double X=Measured ? W.EdgeX*C+W.EdgeY*S : std::cos(A);
            const double Y=Measured ? W.EdgeY*C-W.EdgeX*S : std::sin(A);
            const double Arm=Hub[I].X*Y-Hub[I].Y*X;
            const double U=D.Forward()*X+D.Right()*Y+D.YawRate*Arm;
            if (Measured && U<=0.) continue;
            const double Along=Measured ? X*std::cos(A)+Y*std::sin(A) : 1.;
            auto& T=D.Tyres;
            const auto Hit=T.Rims[I].Edge(Rise,U,Spin[I],T.ContactRadius(I,D.Spec.WheelRadius),
                T.Flange(I),T.RimDesign[I/2],T.RimScale,I%2 ? 1. : -1.,T.Air[I],T.Bead[I],
                MassAt(D,I),D.Spec.Kg/(1.+Arm*Arm/Inertia),Along,T.Bare(I));
            W.RimImpulse=Hit.Impulse;
            W.RimWork=Hit.Work;
            W.RimAngle=Hit.Site;
            const double DU=std::copysign(Hit.Impulse,U)/D.Spec.Kg;
            HitX+=(X*C-Y*S)*DU;
            HitY+=(X*S+Y*C)*DU;
            HitYaw+=Arm*DU/Inertia;
        }
        D.Vx-=HitX;
        D.Vy-=HitY;
        D.YawRate-=HitYaw;
        // Часть потерянной энергии переходит в крен. Порог отрыва
        // колёс по-прежнему определяет Tyres.Transfer на следующем шаге.
        if (Trip!=0.)
        {
            const double Height=std::max(.28,D.MassHeight-D.Lowering);
            const double Moment=.28+Height*Height+(D.Tyres.Mask ? D.RollArm()*D.RollArm() : 0.);
            double& Rate=D.Tyres.Mask ? D.Tyres.Rate : D.RollRate;
            const double Cap=std::sqrt(Rate*Rate+2.*RollBudget/Moment)-std::abs(Rate);
            Rate+=std::clamp(Trip/Moment,-Cap,Cap);
        }
        const double Grip=D.SurfaceGrip()*D.Spec.Grip;
        const double R=D.Spec.WheelRadius;
        double DX=0.,DY=0.,Turn=0.;
        for (int I=0;I<4;++I)
        {
            auto& W=Wheel[I];
            const double A=W.Toe+(I<2 ? D.WheelAngle(W.Side) : 0.);
            const double Speed=D.HubSpeed(Hub[I],W.Side,W.Toe)*R;
            const double Air=D.Tyres.Air[I];
            const double At=Squeeze(D,I,A,Travel[I],Spin[I]);
            const double Bias=I<2 ? D.StaticBias() : 1.-D.StaticBias();
            const double CG=std::max(.28,D.MassHeight-D.Lowering);
            const double Shift=(I<2 ? -1. : 1.)*D.AxleAcceleration*CG/(D.Spec.Base*Gravity);
            const double Track=I<2 ? D.HalfTrack : D.RearArm();
            const double Lateral=std::clamp(-D.BodyRoll/.0085,-14.,14.);
            const double Side=(I%2 ? -1. : 1.)*Lateral*CG/(Track*Gravity);
            const double Load=Touch[I] ? std::max(0.,.5*D.Spec.Kg*Gravity*(Bias+Shift)*(1.+Side)+
                210.*std::clamp(Travel[I]+W.ShiftZ,-12.,9.)) : 0.;
            const double Demand=std::min(6500.,W.Pinch*67000.)*(.48+.52*Air);
            const double Capacity=Load*Grip*D.Tyres.Grip(I,D.Wetness);
            const double Skid=I<2 ? D.FrontSkid : D.RearSkid;
            const bool Held=Handbrake && I>=2;
            const double Limit=Held ? 0. : Capacity*(1.-std::clamp(Skid,0.,1.));
            const double Available=std::max(0.,std::abs(Speed)-W.Lost);
            // Реакция дороги поступает одновременно с тормозящим моментом.
            // Даже при полной блокировке арка удерживает этот момент.
            const double Request=Demand+W.Lost*RollingMass/H;
            const double X=std::cos(A),Y=std::sin(A);
            const double Arm=Hub[I].X*Y-Hub[I].Y*X;
            const double U=D.Forward()*X+D.Right()*Y+D.YawRate*Arm;
            // Каждая из четырёх проекций гасит не более четверти
            // относительной скорости. Не разгоняем машину у остановки.
            const double Stop=.25*std::abs(U)*D.Spec.Kg/((1.+Arm*Arm/Inertia)*H);
            W.Force=std::min({Request,Limit,Stop});
            const double Taken=std::min(Demand,Available*RollingMass/H+W.Force);
            const double Drag=std::copysign(W.Force,U);
            DX-=X*Drag; DY-=Y*Drag; Turn-=Arm*Drag;
            W.Lost=std::clamp(W.Lost+(Taken-W.Force)*H/RollingMass,0.,std::abs(Speed));
            W.Roll=std::abs(Speed)>1.e-6 ? 1.-W.Lost/std::abs(Speed) : 1.;
            const double Path=Held ? 0. : std::abs(Speed)*W.Roll*H;
            if (Air<=.32 || D.Tyres.Bead[I].FlexJ!=0. || D.Tyres.Bare(I))
            {
                const double V=D.Right()*X-D.Forward()*Y+D.YawRate*(Hub[I].X*X+Hub[I].Y*Y);
                // При заблокированном диске нет вращения, скольжение остаётся.
                const auto Metal=[&](){
                    if (!(Load>0.)) return;
                    W.MetalSlip=std::hypot(U-(Held ? 0. : Speed*W.Roll),V);
                    if (W.MetalSlip>3.)
                        W.FrictionJ=H*Load*Grip*D.Tyres.Grip(I,D.Wetness)*W.MetalSlip;
                };
                if (D.Tyres.Bare(I)) { Metal();continue; }
                const double Radius=D.Tyres.RollingRadius(I,R);
                const double Sweep=std::copysign(Path/Radius,Speed);
                const double Brake=std::clamp(Skid,0.,1.)*Capacity;
                const double DragN=std::max(Brake,W.Force);
                if (D.Tyres.Bead[I].Scrub(H,U,V,Load,Capacity,DragN,W.Width*.02,Air,
                                         Spin[I]+Down+Sweep*.5,Sweep))
                    D.Tyres.Mask|=1u<<I;
                if (D.Tyres.Flange(I)>0.)
                {
                    const double SideN=std::sqrt(std::max(0.,Capacity*Capacity-DragN*DragN));
                    const double Work=H*SideN*std::abs(V)*std::min(1.,std::abs(V)/.75);
                    D.Tyres.Belt[I].Roll(D.Tyres.Carcass[I],D.Tyres.Bead[I],Air,Load,W.Width*.02,
                                         Radius,Spin[I]+Down,Sweep,Work,Taken*Path);
                    if (D.Tyres.Bare(I)) { Metal();continue; }
                }
            }
            // Примерная грузоподъёмность по размеру шины. Усталость
            // растёт с числом рабочих циклов, а истирание — с работой.
            const double Rating=std::clamp(4600.*(R/.285)*(R/.285)*(W.Width/8.9),3300.,7300.);
            if (D.Tyres.Carcass[I].Tear>0.) continue;
            const double Turns=Path/(2.*std::numbers::pi*R*(1.-D.Tyres.Collapse(I)));
            const double Arc=std::copysign(Turns*(2.*std::numbers::pi),Speed);
            D.Tyres.Work(I,Turns,Load/Rating,Taken*Path,Spin[I]+Down,Arc,At-Down);
        }
        const double J=H/D.Spec.Kg;
        D.Vx+=(DX*C-DY*S)*J;
        D.Vy+=(DX*S+DY*C)*J;
        D.YawRate+=Turn*J/Inertia;
        D.AxleAcceleration+=DX/D.Spec.Kg;
    }
};
}
