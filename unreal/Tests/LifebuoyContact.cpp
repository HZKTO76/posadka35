// №75. Подсказка, момент нажатия и фактический захват круга на воде.
#include "PosadkaLifebuoy.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numbers>

using namespace PosadkaLifebuoy;

static double Step(int Hz,bool Hitch,int Frame)
{
    return Hitch && Frame%11==0 ? .08:1./Hz;
}

// Выставляем ровно показанное расстояние на обеих половинах хода метки.
static Cast Mark(double At,bool Back)
{
    Cast Line;
    const double Angle=std::acos(1.-2.*(At-Cast::NearM)/(Cast::FarM-Cast::NearM));
    Line.Elapsed=Angle*Cast::Period/(2.*std::numbers::pi);
    if (Back) Line.Elapsed=Cast::Period-Line.Elapsed;
    assert(std::abs(Line.Distance()-At)<1.e-12);
    return Line;
}

static int Contacts(bool Help,int Hz,bool Hitch,double Offset)
{
    int Hits=0;
    for (int Side:{-1,1}) for (bool Back:{false,true})
    {
        auto Line=Mark(Cast::Target(Help)+Side*(Cast::Reach+Offset),Back);
        const double Marked=Line.Distance();
        const bool Ready=Line.InReach(Help);
        int Frame=0;
        do
        {
            assert(Frame<Hz);
            Line.Advance(Step(Hz,Hitch,Frame),true,Help);
            assert(Line.RangeM==Marked && !Line.InReach(Help));
            ++Frame;
        } while (Line.Now==Phase::Air);
        assert(Line.Caught()==Ready && Line.Elevation()==0.);
        Hits+=Line.Caught();
    }
    return Hits;
}

static int Direct(bool Help)
{
    const double To=Cast::Target(Help);
    return Cast::Touch(To-Cast::Reach,Help)+Cast::Touch(To+Cast::Reach,Help);
}

// Держим E даже во время возврата. Повторный бросок возможен лишь из рук.
static double Retry(bool Help,int Hz,bool Hitch,double Miss)
{
    auto Line=Mark(Miss,false);
    assert(Line.Travel()==0. && Line.Elevation()==Cast::Height);
    const double PullSeconds=.86+.5*(Miss-2.);
    double Time=0.;
    int Frame=0;
    do
    {
        assert(Frame<6*Hz);
        const double Dt=Step(Hz,Hitch,Frame++);
        const double Before=Line.Travel(),Z=Line.Elevation();
        const bool Pulling=Line.Now==Phase::Haul;
        Line.Advance(Dt,true,Help);
        Time+=Dt;
        assert(!Line.Caught() && Line.Travel()>=0. && Line.Travel()<=Miss);
        // В полёте скорость по вертикали ограничена тяжестью, при подъёме — рукой.
        assert(std::abs(Line.Elevation()-Z)<=5.6*Dt);
        if (Pulling)
        {
            assert(Line.Travel()<=Before && Line.Elevation()>=Z);
            assert(Before-Line.Travel()<=3.5*Dt+1.e-10); // Без скачка из воды в руку.
        }
        if (Time<Cast::Flight())
        {
            assert(Line.Now==Phase::Air && Line.Distance()==Line.Travel());
            assert(std::abs(Line.Travel()-Miss*Time/Cast::Flight())<1.e-10);
            assert(std::abs(Line.Elevation()-(1.2+2.6*Time-4.905*Time*Time))<1.e-10);
        }
        else if (Line.Now!=Phase::Aim)
        {
            assert(Line.Now==Phase::Haul && Line.Distance()==Line.Travel());
            assert(std::abs(Line.HaulTime()-PullSeconds)<1.e-10);
            const double Left=Cast::Flight()+PullSeconds-Time;
            assert(Line.Elevation()>=0. && Line.Elevation()<=Cast::Height);
            if (Left>.45) assert(Line.Elevation()==0.);
            if (Left<.40 && Left>.05) assert(Line.Elevation()>0. && Line.Elevation()<Cast::Height);
        }
    } while (Line.Now!=Phase::Aim);
    assert(Line.Travel()==0. && Line.RangeM==0. && Line.Elevation()==Cast::Height);
    assert(Line.Elapsed>=0. && Line.Elapsed<Step(Hz,Hitch,Frame-1));
    assert(std::abs(Time-Line.Elapsed-Cast::Flight()-PullSeconds)<1.e-10);

    int Wait=0;
    while (!Line.InReach(Help))
    {
        assert(Wait<3*Hz && Line.Now==Phase::Aim);
        Line.Advance(Step(Hz,Hitch,Wait++),false,Help);
    }
    const double At=Line.Distance();
    for (int I=0;I<2*Hz;++I) Line.Advance(Step(Hz,Hitch,I),true,Help);
    assert(Line.Caught() && Line.Travel()==At && Line.Distance()==At && Line.Elevation()==0.);
    return (Time-Cast::Flight())*1000.;
}

int main()
{
    std::puts("hz,hitch_ms,mechanic,direct_of_2,edge_of_4,in_0.1mm_of_4,out_0.1mm_of_4,haul_2m_frame_ms,haul_9m_frame_ms");
    for (int Hz:{30,60,120}) for (bool Hitch:{false,true}) for (bool Help:{false,true})
    {
        const int Exact=Direct(Help),Edge=Contacts(Help,Hz,Hitch,0.);
        const int In=Contacts(Help,Hz,Hitch,-.0001),Out=Contacts(Help,Hz,Hitch,.0001);
        assert(Exact==2 && Edge==4 && In==4 && Out==0);
        const double Near=Retry(Help,Hz,Hitch,Cast::NearM);
        const double Far=Retry(Help,Hz,Hitch,Cast::FarM);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f\n",Hz,Hitch ? 80:0,Help,Exact,Edge,In,Out,Near,Far);
    }
}
