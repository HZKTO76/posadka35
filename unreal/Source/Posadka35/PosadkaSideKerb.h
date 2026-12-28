// Низкая боковая грань. Скорости и длины в СИ, оси дороги мировые.
// Сечение колеса встречает бордюр раньше вертикальной пробы под ступицей.
#pragma once
#include "PosadkaStrut.h"
#include "PosadkaKerbProfile.h"

namespace PosadkaDamage::SideKerb
{
struct Surface
{
    Point Foot,Up;
    double BodyGap=0.,Rise=0.,Camber=0.;
    int Variant=0;
    Point Arm; // центр колеса в горизонтальных осях машины
};

struct Contact
{
    Point N; // от оси колеса в стенку
    double Speed=0.,Lever=0.,Across=0.,Height=0.,Angle=0.,Metal=0.,Time=0.;
};

struct Tracker
{
    // Отпускаем после выхода из контакта. Таймера нечувствительности нет.
    Point Face,Inward;
    double Span=0.,Rise=0.,Closest=0.;
    Contact Pending;
    double J=0.,Work=0.,Site=0.;

    bool Passed(double X,double Y,double Lift,double NX,double NY)
    {
        if (!Span || !(Lift>.018)) return false;
        const double D=(Point{X,Y,Face.Z}-Face).Dot(Inward);
        const bool Same=D>=-.014 && D<=1. &&
            (NX*NX+NY*NY<.1 || Inward.Dot({NX,NY,0.})>.80) &&
            std::abs(Lift-Rise)<.023;
        Span=0.;
        return Same;
    }

    template<class Trace>
    void Find(const PosadkaDrive::State& D,int I,const Surface& P,double Spin,double Angle,
              double Width,double Rotation,Trace&& Ray)
    {
        Pending={};
        const double Previous=(Face-P.Foot).Dot(Inward);
        // Удар в конце подшага снижает скорость до обновления позиции.
        // Отсчёт выхода ведём от реально достигнутой дистанции.
        if (Span && (Previous>std::max(Span,Closest)+.012 || Previous<-.014)) Span=0.;
        if (Span) Closest=std::min(Closest,Previous);
        constexpr double H=PosadkaDrive::StepTime;
        const int Side=I%2 ? 1 : -1;
        const double C=std::cos(D.Yaw),S=std::sin(D.Yaw);
        const Point Arm{P.Arm.X*C-P.Arm.Y*S,P.Arm.X*S+P.Arm.Y*C,0.};
        const Point V{D.Vx-D.YawRate*Arm.Y,D.Vy+D.YawRate*Arm.X,0.};
        const Point F{std::cos(D.Yaw+Angle),std::sin(D.Yaw+Angle),0.};
        const Point Out{-F.Y*Side,F.X*Side,0.};
        const double Lateral=V.Dot(Out),Long=V.Dot(F);
        const double MaxClosing=Lateral+.58*std::abs(Long)+.5*std::abs(D.YawRate);
        if (Span && std::abs((P.Foot-Face).Dot({-Inward.Y,Inward.X,0.}))<.20) return;
        if (MaxClosing<.18 || P.BodyGap<=.030 || !(P.Up.Z>.75 && P.Rise>.05 && Width>0.)) return;

        // Проба на 2 см выше касательной дороги видит и обратную грань
        // высотой 3 см. Один луч в свободном пространстве, без поиска верха.
        const auto Grade=[&](Point Delta){return -(P.Up.X*Delta.X+P.Up.Y*Delta.Y)/P.Up.Z;};
        const Point A=P.Foot+Point{0.,0.,.020};
        const double Range=Width+.055+.58*D.Spec.WheelRadius+MaxClosing*H;
        const Point RayEnd=A+Out*Range+Point{0.,0.,Grade(Out)*Range};
        Point Wall,N;
        if (!Ray(A,RayEnd,Wall,N) || std::abs(N.Z)>.36) { Span=0.;return; }
        const double Len=std::hypot(N.X,N.Y);
        if (!(Len>.8)) return;
        N={-N.X/Len,-N.Y/Len,0.};
        const double NX=N.Dot(F),NY=N.Dot(Out);
        if (Span && N.Dot(Inward)>.96 && std::abs((Wall-Face).Dot(Inward))<.012)
        {
            Face=Wall;
            return;
        }
        Span=0.;
        if (NY<.8660254037) return;
        const double Gap=(Wall-P.Foot).Dot(N);
        if (!(Gap>0.)) return;

        // Верх за фаской. Луч сверху должен начаться в свободном
        // пространстве, иначе высокий забор мог бы выдать себя за уступ.
        const Point Over=Wall+N*.012;
        const double Low=P.Foot.Z+Grade(Over-P.Foot);
        // Уклон между ступицей и стенкой меняет запас под порогом.
        const double Ceiling=std::min(.21,P.BodyGap-.005-(Low-P.Foot.Z));
        if (Ceiling<.025-1.e-7) return;
        const Point High{Over.X,Over.Y,Low+Ceiling+.004};
        Point Top,T;
        if (!Ray(High,{High.X,High.Y,Low},Top,T) || T.Z<.78) return;
        const double Ht=Top.Z-Low;
        if (Ht<.025-1.e-7 || Ht>Ceiling) return;
        const auto& Tyres=D.Tyres;
        const bool Bare=Tyres.Bare(I);
        const double Air=Tyres.Air[I],Flange=.01*Tyres.Flange(I);
        const auto Profile=[&](bool Metal)
        {
            return Envelope(P.Variant,Width,Tyres.RimScale,Flange,Tyres.RimDesign[I/2]!=0,Metal,
                P.Rise,Ht,Side*P.Camber,NX,NY,.2808*Tyres.RimScale*Tyres.Collapse(I));
        };
        const auto Patch=Profile(Bare);
        if (!(Patch.Reach>0.)) return;
        // Вдоль почти параллельного борта опирается полоса, а не одна
        // крайняя точка. Усредняем плечо реакции в полосе обжатия 12 мм.
        // Дальность первого касания по-прежнему задаёт край профиля.
        const double X=Patch.X*PosadkaTyres::RimDamage::Ramp(std::abs(NX*Patch.X)/.012);
        const Point Offset=F*X+Out*((Patch.Reach-NX*Patch.X)/NY);
        const double Lever=(Arm.X+Offset.X)*N.Y-(Arm.Y+Offset.Y)*N.X;
        const double Closing=N.X*D.Vx+N.Y*D.Vy+D.YawRate*Lever;
        if (!(Closing>.18 && Gap<=Patch.Reach+Closing*H)) return;

        // Если контакт смещён вдоль грани, проверяем, что короткая
        // секция не кончилась между лучом под ступицей и плечом шины.
        const double Time=std::clamp((Gap-Patch.Reach)/Closing,0.,H);
        const Point End=P.Foot+Offset+V*Time;
        const Point Tangent{-N.Y,N.X,0.};
        const Point Slide=Tangent*(End-Wall).Dot(Tangent);
        const Point Translate=Slide+Point{0.,0.,Grade(Slide)};
        if (Slide.Dot(Slide)>.0004)
        {
            Point Actual,M;
            if (!Ray(Wall+Translate-N*.016,Wall+Translate+N*.016,Actual,M) || M.Dot(N)>-.90) return;
        }
        if (Ray({P.Foot.X,P.Foot.Y,P.Foot.Z+std::min(.21,P.BodyGap-.005)+.004},High,Top,T)) return;
        double Metal=Bare ? 1. : 0.;
        if (!Bare && Air<.40 && Flange>0.)
        {
            // У спущенной шины боковина ещё прикрывает закраину.
            const auto Rim=Profile(true);
            const double Crush=std::min(.028,.004*Closing);
            if (Rim.Reach>0. && Rim.Reach+Crush>=Patch.Reach)
                Metal=(1.-Air/.40)*(.60+.3*Tyres.Bead[I].Loss());
        }
        Pending={N,Closing,Lever,NY,Ht,std::remainder(Spin+Rotation*Time+
            std::atan2(Patch.Z,X),2.*std::numbers::pi),Metal,Time};
        Closest=Gap;
        Span=Patch.Reach;
        Face=Wall;
        Inward=N;
        Rise=Ht;
    }

    // Используем ту же инерцию рыскания, что и у центральной пробы.
    // На каждый угол не более 20% эффективной массы. Общий бюджет
    // четырёх колёс вместе с центральными импульсами меньше единицы.
    Contact Take(PosadkaDrive::State& D,int I,double Kg,double Width,double Section)
    {
        const auto Hit=Pending;
        Pending={};
        J=Work=0.;
        if (Hit.Speed<=0.) return {};
        auto& Tyres=D.Tyres;
        const double R=D.Spec.WheelRadius;
        const double Cover=std::sqrt(std::clamp((Hit.Height-.012)/(.38*R),0.,1.));
        const double Side=I%2 ? 1. : -1.;
        Site=Hit.Angle;
        const double Air=Tyres.Air[I];
        if (!Tyres.Bare(I))
        {
            const double Speed=Hit.Speed*Hit.Across*Cover;
            Tyres.Strike(I,PosadkaTyres::Failure::Sidewall,Speed,Kg,Section,Site);
            if (Tyres.Bead[I].Impact(Side,Speed,Kg,Width*2.,Air,Site)) Tyres.Mask|=1u<<I;
        }
        const double Effective=D.Spec.Kg/(1.+Hit.Lever*Hit.Lever/1.35);
        const double Unsprung=std::clamp(.115*Kg,22.,54.);
        const double Coupled=std::min(.20*Effective,Unsprung+(.035+.105*Hit.Metal)*Effective);
        J=Coupled*Hit.Speed*Cover;
        if (Hit.Metal>0.)
        {
            const double Removed=J*(Hit.Speed-.5*J/Effective);
            Work=Tyres.Rims[I].Fold(.065*Hit.Metal*Removed-10.,Site,Tyres.Flange(I),
                                    Tyres.RimDesign[I/2],Tyres.RimScale);
        }
        return Hit;
    }
};
}
