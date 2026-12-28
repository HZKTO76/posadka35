// Парные столкновения на разных осях, проверка через локальные точки решёток Soft.
// c++ -std=c++20 -O2 unreal/Tests/Pair.cpp -o Pair && ./Pair
#include "../Source/Posadka35/PosadkaPair.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <numbers>
#include <string>

using PosadkaPair::XY;
using PosadkaPair::Contact;
using PosadkaPair::Resolve;
using PosadkaTraffic::Pose;
using PosadkaDrive::State;
constexpr double Pi=std::numbers::pi;

static void Near(double A,double B,double Tol=1e-7) { assert(std::abs(A-B)<Tol); }
static void Near(XY A,XY B) { Near(A.X,B.X); Near(A.Y,B.Y); }
static XY Direction(double Yaw) { return {std::cos(Yaw),std::sin(Yaw)}; }
static XY Velocity(const State& A) { return {A.Vx,A.Vy}; }
static XY Slide(const Pose& B) { return {B.SlideX,B.SlideY}; }
static XY World(PosadkaSoft::Vec V,XY Forward)
{
    // В Soft вправо направлена отрицательная ось X, вперёд — Z.
    return Forward*V.Z-Forward.Side()*V.X;
}

static void HeadOn(int I,int J,double Shift,bool Fast=false)
{
    State A;
    assert(PosadkaDrive::ConfigureStock(A,I));
    const auto EA=PosadkaLineup::Layout(I).Extent, EB=PosadkaLineup::Layout(J).Extent;
    const double LA=EA.X*.01,WA=EA.Y*.01,LB=EB.X*.01,WB=EB.Y*.01;
    const double MA=A.Spec.Kg, MB=PosadkaDrive::Fleet[J].Kg;
    const double IA=MA*(LA*LA+WA*WA)/3., IB=MB*(LB*LB+WB*WB)/3.;
    const XY Origin{66.9,-975.6};
    A.Yaw=.67;
    const XY N=Direction(A.Yaw), T=N.Side();
    const XY Delta=N*(LA+LB-.08)+T*Shift, Center=Origin+Delta;
    const double U=Fast ? 23. : 9., V=Fast ? 18. : 6.;
    A.Vx=N.X*U;
    A.Vy=N.Y*U;
    Pose B{Center.X,Center.Y,A.Yaw+Pi,V,0.,0.,J};
    Contact C;
    assert(Resolve(A,I,Origin,B,C));
    assert(B.Brake && B.Wreck && C.Player.Speed>0 && C.Other.Speed>0);
    Near(C.Closing,U+V);
    Near(C.Player.Speed+C.Other.Speed,C.Closing);
    Near(B.Speed,std::hypot(B.SlideX,B.SlideY));
    Near(C.Depth,.08);
    Near(C.Axis,N);
    const double Lo=std::max(-WA,Shift-WB), Hi=std::min(WA,Shift+WB);
    Near(C.Width,std::max(.14,.5*(Hi-Lo)+.04));
    const XY Impact=N*(LA-.04)+T*(.5*(Lo+Hi));
    Near(C.Player.Point.Y,.56);
    Near(C.Other.Point.Y,.56);
    Near(World(C.Player.Point,N),Impact);
    Near(World(C.Other.Point,N*(-1.)),Impact-Delta);
    Near(World(C.Player.Normal,N),N*(-1.));
    Near(World(C.Other.Normal,N*(-1.)),N);
    Near(C.Player.Normal.Y,0.);
    Near(C.Other.Normal.Y,0.);

    // Баланс в мировых осях. Угловой момент берём относительно центра A.
    const XY VA=Velocity(A),VB=Slide(B);
    Near(VA*MA+VB*MB,N*(MA*U-MB*V));
    Near(VA.Dot(T),0.);
    Near(VB.Dot(T),0.);
    const double Before=MA*U*U+MB*V*V;
    const double After=MA*VA.Dot(VA)+MB*VB.Dot(VB)+IA*A.YawRate*A.YawRate+IB*B.Spin*B.Spin;
    assert(After<Before);
    const double Closing=(VA-VB).Dot(N)+Impact.Cross(N)*A.YawRate-(Impact-Delta).Cross(N)*B.Spin;
    Near(Closing,-.10*(U+V),1e-6);
    if (Fast)
    {
        // После ограничения обеих угловых скоростей не должно быть повторного удара.
        Near(std::abs(A.YawRate),4.);
        Near(std::abs(B.Spin),4.);
    }
    else
    {
        Near(IA*A.YawRate+IB*B.Spin+MB*Delta.Cross(VB),MB*Delta.Cross(N*(-V)));
        const double Impulse=MA*(U-VA.Dot(N));
        Near(Before-After,Impulse*(U+V+Closing));
        if (Shift==0.)
        {
            Near(A.YawRate,0.);
            Near(B.Spin,0.);
            Near(C.Player.Speed,(U+V)*MB/(MA+MB));
        }
        else assert(A.YawRate*Shift>0. && B.Spin*Shift>0.);
    }
    Contact Again;
    assert(!Resolve(A,I,Origin,B,Again));
    // Меняем участников местами. «Сарай» не встречается среди машин потока.
    if (I==0) return;
    State Reverse;
    assert(PosadkaDrive::ConfigureStock(Reverse,J));
    Reverse.Yaw=B.Heading;
    Reverse.Vx=-N.X*V;
    Reverse.Vy=-N.Y*V;
    Pose Other{Origin.X,Origin.Y,A.Yaw,U,0.,0.,I};
    assert(Resolve(Reverse,J,Center,Other,Again));
    Near(Velocity(Reverse),VB);
    Near(Slide(Other),VA);
    Near(Reverse.YawRate,B.Spin);
    Near(Other.Spin,A.YawRate);
    Near(Again.Axis,C.Axis*(-1.));
    Near(Again.Width,C.Width);
    Near(Again.Player.Speed,C.Other.Speed);
    Near(Again.Other.Speed,C.Player.Speed);
}

static void Crossing(int I,int J)
{
    const auto E=PosadkaLineup::Layout(J).Extent;
    const double L=PosadkaLineup::Layout(I).Extent.X*.01;
    State A;
    assert(PosadkaDrive::ConfigureStock(A,I));
    A.Vx=6.;
    // Касательное движение второй машины не должно пропадать после удара в борт.
    Pose B{L+E.Y*.01-.05,.45,Pi*.5,11.,0.,0.,J};
    Contact C;
    assert(Resolve(A,I,{},B,C));
    Near(C.Closing,6.);
    Near(B.SlideY,11.);
    Near(C.Player.Slip,11.);
    Near(C.Other.Slip,11.);
    Near(C.Other.Point.X,-E.Y*.01+.025);
    Near(C.Other.Point.Z,-.45);
    Near(C.Other.Normal.X,1.);
    Near(C.Other.Normal.Z,0.);
    Near(A.YawRate,0.);
    assert(B.Spin>0.);

    // Удар углом. Контакт должен быть у переднего правого края второго
    // кузова, а не в центре всей его проекции на поперечную ось.
    const double Q=std::sqrt(.5);
    A.Vx=6.;
    B={L+Q*(E.X+E.Y)*.01-.05,-Q*(E.X-E.Y)*.01,.75*Pi,4.,0.,0.,J};
    assert(Resolve(A,I,{},B,C));
    Near(C.Closing,6.+4.*Q);
    Near(C.Player.Point.X,0.);
    Near(C.Other.Point.Z,E.X*.01-.025*Q);
    Near(C.Other.Point.X,-E.Y*.01+.025*Q);
    Near(C.Other.Normal.X,Q);
    Near(C.Other.Normal.Z,-Q);
    Near(C.Width,.20);
}

static void Limits()
{
    State A;
    Contact C;
    Pose B{4.,0.,0.,0.,0.,0.,1};
    A.Vx=-2.;
    assert(!Resolve(A,0,{},B,C));
    Near(A.Vx,-2.);
    A.Vx=1.;
    assert(Resolve(A,0,{},B,C));
    Near(A.Vx,-.12);
    assert(!B.Wreck && !B.Brake && C.Width==0. && C.Player.Speed==0. && C.Other.Speed==0.);
    // Вызов UE после отвода кузова по нормали Sweep. Зазор сам по себе не удар.
    A.Vx=8.;
    B.X=4.2;
    assert(!Resolve(A,0,{},B,C));
    assert(Resolve(A,0,{},B,C,{1.,0.}) && C.Depth<0.);
    // Повторное столкновение с уже скользящей машиной. Скорость по модулю
    // направлена поперёк движения, угловая скорость меняет сближение.
    A.Vx=8.;
    A.YawRate=0.;
    B={4.,.6,0.,5.,0.,0.,1,true,true,0.,5.,1.};
    assert(Resolve(A,0,{},B,C));
    Near(C.Closing,8.-C.Other.Point.X);
    Near(B.SlideY,5.);
    // При чисто касательном движении ошибка скалярного произведения порядка
    // 1e-15 не должна превращаться в парковочный импульс.
    A={};
    A.Yaw=2.8;
    const XY Origin{66.9,-975.6}, N=Direction(A.Yaw),Center=Origin+N*4.;
    A.Vx=-15.*N.Y;
    A.Vy=15.*N.X;
    B={Center.X,Center.Y,A.Yaw+Pi,0.,0.,0.,1};
    assert(!Resolve(A,0,Origin,B,C) && !B.Wreck);
}

// Два контрольных удара рассчитаны независимо от Layout и Resolve.
// Для прямоугольника с полуосями L и W момент инерции I=m(L²+W²)/3.
// При плечах a и b импульс J=1.10·(u+v)/(1/mA+1/mB+a²/IA+b²/IB).
// Угловые скорости в обоих случаях ниже ограничения 4 рад/с.
static void KlassikImpact()
{
    // 2106 (1030 кг, 4264.4×1671.2 мм) против 2114 (970 кг, 4122×1650 мм).
    // Границы контакта отступают от кузова на 30 мм по длине и 20 по ширине.
    // Полуоси 2.1022×.8156 и 2.031×.805 м, плечи .3053 и .2947 м.
    for (int Side:{-1,1})
    {
        State A;
        assert(PosadkaDrive::ConfigureStock(A,PosadkaLineup::Klassik));
        A.Vx=15.;
        Pose B{4.04,Side*.60,Pi,10.,0.,0.,PosadkaLineup::Torp};
        Contact C;
        assert(Resolve(A,PosadkaLineup::Klassik,{},B,C) && B.Wreck && B.Brake);
        Near(C.Depth,.0932);
        Near(C.Width,.5503);
        Near(C.Player.Point.X,-Side*.3053);
        Near(C.Other.Point.X,-Side*.2947);
        Near(C.Player.Point.Z,2.0556);
        Near(C.Other.Point.Z,1.9844);
        // J=13024.093532423 Н·с. Смена борта меняет знак вращения.
        Near(A.Forward(),2.355248998);
        Near(B.SlideX,3.426900549);
        Near(A.YawRate,Side*2.277794362);
        Near(B.Spin,Side*2.487064235);
    }
}

// Запись встречного удара у перехода. Входные данные стенда до первого
// контакта, физику движения, контакта и обрыва креплений считаем заново.
static void Pursuit(const std::string& Runtime)
{
    constexpr int Police=6, Torp=3, Impact=26;
    constexpr double Dt=PosadkaDrive::StepTime;
    const auto Start=PosadkaTraffic::CrossingStart;
    const XY N=Direction(Start.Heading);
    XY Point{Start.X,Start.Y};
    const XY Opposite=Point+N*13.3+N.Side()*.45;
    State A;
    assert(PosadkaDrive::ConfigureStock(A,Police));
    A.Yaw=Start.Heading;
    A.Vx=N.X*100./3.6;
    A.Vy=N.Y*100./3.6;
    A.Gear=4;
    A.Rpm=3600.;
    PosadkaTraffic::Flow Traffic;
    auto& Agent=Traffic.Slots[2];
    Agent.Path=0;
    auto& B=Agent.Car;
    B={Opposite.X,Opposite.Y,A.Yaw+Pi,60./3.6,0.,0.,Torp};

    // Продольный уклон дороги в 10⁻⁸ рад. Восстановлен по соседним
    // отсчётам Pitch с частотой 120 Гц с учётом Damp(...,14).
    constexpr int Grade[]={269372,281524,265847,255021,274052,289088,295181,295776,314062,
        332494,346335,363858,377589,404840,420199,421301,434107,435742,441549,444066,
        457573,452823,453159,462488,452039,458216};
    static_assert(std::size(Grade)==Impact);
    PosadkaDrive::Contact Wheels[4]{};
    for(auto& W:Wheels) W.Hit=true;
    PosadkaDrive::Road Road(Wheels,0.,0.);
    double Z=0.;
    A.Pitch=Grade[0]*1.e-8;
    Contact C;
    for(int Tick=1;Tick<=Impact;++Tick)
    {
        Road.Pitch=Grade[Tick-1]*1.e-8;
        A.Advance({},Road,Z);
        Point=Point+Velocity(A)*Dt;
        const double Speed=std::hypot(A.Vx,A.Vy), Other=B.Speed;
        assert(Resolve(A,Police,Point,B,C)==(Tick==Impact));
        if(Tick==Impact)
        {
            Near(Speed*3.6,99.401590536,1.e-5);
            Near(Other*3.6,60.);
            Near(C.Closing,Speed+Other);
            Near((XY{B.X,B.Y}-Point).Dot(N.Side()),.45);
            // ДПС и 2114, полуоси 2.13×.83 и 2.031×.805 м.
            // При смещении .45 м плечи .2375 и .2125 м, J=24876.535114118 Н·с.
            Near(A.Forward(),5.979783262,1.e-6);
            Near(B.Speed,8.979245822,1.e-6);
            Near(A.YawRate,2.949335200);
            Near(B.Spin,3.425375480);
            assert(B.Wreck && A.YawRate>0. && B.Spin>0.);
            std::cout<<std::setprecision(9)<<"DPS / torp km/h: "<<Speed*3.6<<" + "<<Other*3.6
                     <<", closing "<<C.Closing*3.6<<'\n';
            Point=Point-C.Axis*(C.Depth+.006);
        }
        else
        {
            B.X-=N.X*B.Speed*Dt;
            B.Y-=N.Y*B.Speed*Dt;
        }
    }
    Near(C.Player.Speed+C.Other.Speed,C.Closing);
    assert(C.Player.Speed<C.Other.Speed && C.Player.Point.X<0. && C.Other.Point.X<0.);

    PosadkaSoft::Body Shell[2];
    PosadkaPanels::Rack Parts[2];
    constexpr int Models[]={Police,Torp};
    const PosadkaPair::Patch Patch[]={C.Player,C.Other};
    for(int I=0;I<2;++I)
    {
        const auto& Spec=PosadkaDrive::Fleet[Models[I]];
        std::ifstream File(Runtime+"/"+Spec.Type+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        assert(Shell[I].Load(Bytes,Spec.Kg));
        const auto& P=Patch[I];
        Shell[I].Hit(P.Point,P.Normal,P.Speed,C.Width,P.Slip);
        Parts[I].Hit(Models[I],P.Point,P.Normal,P.Speed,C.Width,P.Slip);
    }
    // Первые 125 мс после удара. Штатные панели модели, а не общая шкала урона.
    const auto& Cabin=PosadkaLineup::Layout(Police);
    for(int Tick=Impact;Tick<=40;++Tick)
    {
        if(Tick>Impact)
        {
            A.Advance({},Road,Z);
            Point=Point+Velocity(A)*Dt;
        }
        const PosadkaPanels::Frame Frames[]={{Point.X,Point.Y,Z,A.Yaw,A.Vx,A.Vy},
                                             {B.X,B.Y,0.,B.Heading,B.SlideX,B.SlideY}};
        for(int I=0;I<2;++I)
        {
            auto& Rack=Parts[I];
            Shell[I].Step(Dt);
            Rack.Step(Dt,Shell[I],Frames[I]);
            const int Hood=Tick<(I ? 36:38) ? 1:2;
            const int Expected[]={Hood,Tick==Impact?1:2,0,Tick==Impact?1:2,2,2,
                                  int(Tick>=(I?27:28)),int(Tick>=27),0,0,0,0,0};
            static_assert(std::size(Expected)==PosadkaPanels::Rack::Count);
            for(int J=0;J<PosadkaPanels::Rack::Count;++J)
            {
                assert(Rack.Get(J,Frames[I]).Mode==Expected[J]);
                const int Full=J==0 || J>=8 ? 7:15;
                assert((Rack.Broken(J)!=0)==(Expected[J]!=0));
                assert((Rack.Broken(J)==Full)==(Expected[J]==2));
            }
        }
        Traffic.Advance(Dt,{Point.X,Point.Y,A.Yaw,A.Vx,A.Vy,false,Cabin.TrafficLength,Cabin.TrafficWidth},nullptr,0.);
    }
    for(int I=0;I<2;++I)
    {
        const auto& Rack=Parts[I];
        // Разрыв креплений не означает разрыв листа. Смятие носа
        // измеряем по узлам силового каркаса в собственной системе кузова.
        double Crush=0.;
        const auto& Rest=Shell[I].Rest();
        for(std::size_t J=0;J<Rest.size();++J)
            if(Rest[J].Z>1.5) Crush=std::max(Crush,Rest[J].Z-Shell[I].Positions()[J].Z);
        assert(Shell[I].BrokenBeams()>0 && Crush>.1);
        for(int J:{0,1,5}) assert(Rack.Frozen(J) && !Rack.Frozen(J)->Texels.empty());
        std::cout<<PosadkaDrive::Fleet[Models[I]].Type<<": beams "<<Shell[I].BrokenBeams()
                 <<", frontal crush "<<Crush<<" m\n";
    }
}

int main(int Argc,char** Argv)
{
    Pursuit(Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime");
    KlassikImpact();
    Limits();
    for (int I=0;I<7;++I)
    for (int J=1;J<=5;++J)
    {
        for (double Offset:{0.,-.75,.75}) HeadOn(I,J,Offset);
        HeadOn(I,J,1.45,true);
        Crossing(I,J);
    }
    std::cout<<"Pair OK: 7 x 5 models, momentum, energy, Soft points, spin limit, tangential and parking contacts\n";
}
