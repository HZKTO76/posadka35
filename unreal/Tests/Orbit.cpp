// Сборка без UE из unreal через c++ -std=c++17 Tests/Orbit.cpp -o orbit
// ./orbit --trace читает строки «yaw pitch dist x y z frames fps». dist=0 возвращает общий план.
// В --timed добавьте девятым числом длительность из option.view.duration.
// Результат на каждый кадр — время, XYZ камеры и цели (локальные см UE), горизонтальный угол в градусах.
#include "../Source/Posadka35/PosadkaOrbit.h"

#include <cassert>
#include <iomanip>
#include <iostream>
#include <string>

using namespace PosadkaOrbit;

static int Trace(bool Timed, bool Gallery=false, bool Stickers=false)
{
    Camera Rig;
    View V;
    double Time = 0, Fps;
    int Frames;
    std::cout << std::setprecision(12);
    while (std::cin >> V.Yaw >> V.Pitch >> V.Dist >> V.T.X >> V.T.Y >> V.T.Z >> Frames >> Fps)
    {
        if (Timed && !(std::cin >> V.Duration)) return 2;
        if (!(Fps > 0) || Frames < 0 || V.Dist < 0) return 2;
        if (V.Dist == 0) Rig.Home();
        else
        {
            Rig.ShowCard(!Gallery);
            Rig.Look(Stickers && V.Yaw ? StickerView(int(V.Yaw)) : Gallery ? WrapView(int(V.Yaw),V) : V);
        }
        for (int I = 0; I < Frames; ++I)
        {
            const auto A = Rig.Tick(1.0 / Fps);
            Time += 1.0 / Fps;
            std::cout << Time << ' ' << A.Eye.X << ' ' << A.Eye.Y << ' ' << A.Eye.Z
                      << ' ' << A.Target.X << ' ' << A.Target.Y << ' ' << A.Target.Z << ' ' << A.Fov << '\n';
        }
    }
    return std::cin.eof() ? 0 : 2;
}

static void Check(const Shot& S)
{
    assert(std::isfinite(S.Fov + S.Eye.Length() + S.Target.Length()));
    assert(S.Fov >= 56 && S.Fov < 120);
    assert(S.Eye.Z >= 12 - 1e-7 && S.Eye.Z <= 445 + 1e-7);
    assert(std::abs(S.Eye.X) <= 760 + 1e-7 && std::abs(S.Eye.Y) <= 760 + 1e-7);
    assert(std::abs(S.Eye.X) >= 255 - 1e-6 || std::abs(S.Eye.Y) >= 116 - 1e-6 || S.Eye.Z >= 206 - 1e-6);
    assert((S.Eye - S.Target).Length() >= 41.9);
}

static bool Equal(const Shot& A, const Shot& B)
{
    return (A.Eye - B.Eye).Length() < 1e-6 && (A.Target - B.Target).Length() < 1e-6 && std::abs(A.Fov - B.Fov) < 1e-6;
}

// Проверяем экранные координаты исходной точки при разных наклонах камеры.
static double Projection(const Shot& S, const Shot& Original)
{
    assert((Original.Eye - S.Eye).Length() < 1e-7);
    const Vec ViewRay = S.Target - S.Eye, Object = Original.Target - S.Eye;
    const Vec F = ViewRay * (1.0 / ViewRay.Length());
    const double H = std::hypot(F.X, F.Y);
    const Vec Right{-F.Y / H, F.X / H, 0};
    const Vec Up{-F.Z * F.X / H, -F.Z * F.Y / H, H};
    assert(std::abs(Up.Dot(Object)) < 1e-6);
    return 0.5 + Right.Dot(Object) / (2 * F.Dot(Object) * std::tan(S.Fov * Pi / 360));
}

// Точные координаты обеих ступиц из wheelViews. Виды 0/1/2 — диск, шина, размер.
static View Wheel(int Kind, bool Rear, int Side, double Spacer)
{
    const bool Tyre = Kind == 1;
    const double Arc = Tyre ? 0.857 : 1.03;
    return {Side * (Rear ? Pi - Arc : Arc), Tyre ? 0.062 : 0.055, Tyre ? 1.52 : 1.32,
            {(Rear ? 0.785193203737113 : 0.7839761978653954) + Spacer, Tyre ? 0.310 : 0.312,
             Rear ? -1.155 : 1.275}, Tyre ? 0.80 : Kind == 2 ? 0.43 : 0.56};
}

static void CheckWheel(const Shot& S, const View& V)
{
    Check(S);
    const Vec Point{100 * V.T.Z, -100 * std::copysign(V.T.X,V.Yaw), 100 * V.T.Y};
    assert(std::abs(Projection(S,{S.Eye,Point,S.Fov}) - 0.62) < 1e-7);
}

static void AxleFlights()
{
    for (int Fps : {30,60,120})
    for (double Spacer : {0.0,0.094})
    for (int Side : {-1,1})
    for (bool Rear : {false,true})
    for (int Kind : {0,1,2})
    {
        Camera Base;
        const View Start = Wheel(Kind,Rear,Side,Spacer), Other = Wheel(Kind,!Rear,Side,Spacer);
        Base.ShowCard(true);
        Base.Look(Start);
        Check(Base.Tick(Start.Duration - 0.001));
        assert(Base.Flying());
        const Shot AtHub = Base.Tick(0.001);
        CheckWheel(AtHub,Start);
        assert(!Base.Flying());
        for (const View& End : {Other, Wheel(Kind,Rear,-Side,Spacer), Wheel(Kind,!Rear,-Side,0.094-Spacer)})
        {
            Camera Rig = Base;
            Rig.Look(End);
            Shot Prev = AtHub;
            int Steps = 0;
            while (Rig.Flying())
            {
                assert(Steps < 2 * Fps);
                const auto Next = Rig.Tick(1.0 / Fps);
                Check(Next);
                // Исключаем скачки при пересечении продольной оси машины.
                assert((Next.Eye - Prev.Eye).Length() * Fps < 1450);
                assert((Next.Target - Prev.Target).Length() * Fps < 800);
                Prev = Next;
                ++Steps;
            }
            if (End.Yaw == Other.Yaw) assert(Steps == std::ceil(1.02 * Fps));
            CheckWheel(Prev,End);
        }
        // Быстрое переключение осей. При развороте камера ещё движется по инерции.
        Camera Rig = Base;
        Rig.Look(Other);
        constexpr double Dt = 1e-7;
        for (int I = 0; I < 20; ++I)
        {
            for (int J = 0; J < Fps / 6; ++J) Check(Rig.Tick(1.0 / Fps));
            const auto A = Rig.Tick(0), B = Rig.Tick(Dt);
            Rig.Look(I % 2 ? Other : Start);
            assert(Equal(B,Rig.Tick(0)));
            const auto C = Rig.Tick(Dt);
            assert(((C.Eye - B.Eye) - (B.Eye - A.Eye)).Length() / Dt < 0.02);
            assert(((C.Target - B.Target) - (B.Target - A.Target)).Length() / Dt < 0.02);
        }
        CheckWheel(Rig.Tick(2),Other);
    }
}

int main(int Argc, char** Argv)
{
    if (Argc == 2 && std::string(Argv[1]) == "--trace") return Trace(false);
    // В --gallery первое число в строке задаёт номер ракурса 0…5.
    if (Argc == 2 && std::string(Argv[1]) == "--stickers") return Trace(true,true,true);
    if (Argc == 2 && std::string(Argv[1]) == "--gallery") return Trace(true,true);
    if (Argc == 2 && std::string(Argv[1]) == "--timed") return Trace(true);
    // На ультрашироком мониторе объектив плавно меняется и возвращается к
    // исходному FOV. Проверяем также прерванный обратный переход.
    for (double Ratio:{16./10.,16./9.,21./9.,32./9.})
    for (int Plan=0; Plan<WrapViews; ++Plan)
    {
        Camera Gallery;
        Gallery.Look(WrapView(Plan,Overview));
        const auto Initial=Gallery.Tick(2);
        const double Width=std::tan(Initial.Fov*Pi/360);
        double Last=Initial.Fov;
        for (int I=0; I<48; ++I)
        {
            const auto S=Gallery.Tick(1./120,Ratio,true);
            assert(S.Fov>=Last-1e-8 && S.Fov-Last<2);
            Last=S.Fov;
        }
        assert(std::abs(std::tan(Last*Pi/360)/Width-std::max(1.,Ratio*9/16))<1e-6);
        const auto Mid=Gallery.Tick(.15,Ratio,false);
        assert(Mid.Fov<=Last+1e-7);
        assert(std::abs(Gallery.Tick(0,Ratio,true).Fov-Mid.Fov)<1e-7);
        Gallery.Tick(.1,Ratio,true);
        assert(Equal(Initial,Gallery.Tick(1,Ratio,false)));
    }
    AxleFlights();
    const View Front{0, 0.02, 4.52, {0, 0.61, 0}};
    const View Rim{-1.03, 0.055, 1.32, {0.78, 0.315, 1.26}};
    const View Rear{1.03 - Pi, 0.055, 1.32, {0.78, 0.315, -1.21}};
    const View Mirror{-0.9, 0.22, 0.65, {0.95, 1, 0.65}};
    const View Exhaust{-2.55, 0.1, 2.9, {-0.25, 0.36, -1.75}};
    const View Plate{2.95, 0.12, 1.5, {0, 0.6, -2.1}};
    const View Hood{0.35, 0.55, 3, {0, 0.85, 1.4}};
    const View Choices[] = {Overview, Front, Rim, Rear, Mirror, Exhaust, Plate, Hood};
    Camera Rig;
    const Shot Start = Rig.Tick(0);
    for (const auto& Plan : Choices)
    {
        Rig.Look(Plan);
        const auto Center = Rig.Tick(2);
        Rig.ShowCard(true);
        assert(Equal(Rig.Tick(0), Center));
        double Last = 0.5;
        for (int I = 1; I <= 24; ++I)
        {
            Rig.ShowCard(true);
            const double X = Projection(Rig.Tick(1.0 / 60), Center);
            assert(X > Last && X - Last < 0.008);
            if (I == 12) assert(std::abs(X - 0.56) < 1e-7);
            Last = X;
        }
        assert(std::abs(Last - 0.62) < 1e-7);
        Rig.ShowCard(false);
        const auto Half = Rig.Tick(0.2);
        assert(std::abs(Projection(Half, Center) - 0.56) < 1e-7);
        Rig.ShowCard(true);
        assert(Equal(Half, Rig.Tick(0)));
        assert(std::abs(Projection(Rig.Tick(0.2), Center) - 0.62) < 1e-7);
        Rig.Home();
        assert(Equal(Rig.Tick(2), Start));
    }
    Rig.ShowCard(true);
    Rig.Tick(0.4);
    Rig.Reset();
    assert(Equal(Rig.Tick(0), Start));
    Rig.Look(Front);
    for (int I = 0; I < 50; ++I)
    {
        Rig.Look(Front);
        Check(Rig.Tick(1.0 / 60));
        assert(Rig.Flying());
    }
    Rig.Tick(1.0 / 60);
    assert(!Rig.Flying() && std::abs(Rig.Pose().Yaw) < 1e-8);
    Rig.Look(Rim);
    const auto Detail = Rig.Tick(2);
    assert(std::abs(Detail.Target.X - 126) < 1e-7 && std::abs(Detail.Target.Y - 78) < 1e-7);
    Rig.Look(Rear);
    Rig.Tick(1);
    assert(Rig.Flying());
    Rig.Tick(0.02);
    assert(!Rig.Flying());
    Rig.Home();
    assert(Equal(Rig.Tick(2), Start));
    Rig.Look(Plate);
    Rig.Tick(2);
    Rig.Look(Exhaust);
    Rig.Tick(0.28);
    assert(std::abs(std::remainder(Rig.Pose().Yaw - Pi, 2 * Pi)) < 0.45);

    for (int Fps : {30, 60, 120})
    {
        Rig.Reset();
        Rig.Look(Rim);
        for (int I = 0; I < Fps * 3 / 10; ++I) Check(Rig.Tick(1.0 / Fps));
        Camera Fixed;
        Fixed.Look(Rim);
        assert(Equal(Rig.Tick(0), Fixed.Tick(0.30)));
        constexpr double Dt = 1e-7;
        const auto A = Rig.Tick(0), B = Rig.Tick(Dt);
        Rig.Look(Hood);
        assert(Equal(B, Rig.Tick(0)));
        const auto C = Rig.Tick(Dt);
        assert(((C.Eye - B.Eye) - (B.Eye - A.Eye)).Length() / Dt < 0.02);
        assert(((C.Target - B.Target) - (B.Target - A.Target)).Length() / Dt < 0.02);
        Rig.Orbit(0, 0, 1);
        assert(Rig.Flying());
        const auto Before = Rig.Tick(0.08);
        Rig.Orbit(-0.3, 0.15, 0.8);
        assert(!Rig.Flying() && Equal(Before, Rig.Tick(0)));
        assert(!Equal(Before, Rig.Tick(0.2)));
        Rig.Home();
        assert(Equal(Rig.Tick(2), Start));
    }
    unsigned Seed = 7;
    auto Pick = [&](unsigned N) { Seed = 1664525u * Seed + 1013904223u; return (Seed >> 8) % N; };
    for (int I = 0; I < 6000; ++I)
    {
        Rig.Look(Choices[Pick(8)]);
        for (unsigned J = 1 + Pick(25); J; --J) Check(Rig.Tick(1.0 / 60));
        if (!Pick(5)) Rig.Orbit(0.1 * (int(Pick(43)) - 21), 0.1 * (int(Pick(14)) - 3), Pick(2) ? 0.2 : 3.0);
    }
    for (const auto& Plan : Choices)
    {
        Rig.Look(Plan);
        Check(Rig.Tick(2));
        for (int I = 0; I < 720; ++I)
        {
            Rig.Orbit(0.025, I <= 360 ? 0.008 : -0.008, I <= 360 ? 0.97 : 1.03);
            Check(Rig.Tick(1.0 / 60));
        }
    }
    std::cout << "Orbit OK, 30/60/120 Hz, 6000 transitions, 216 axle flights, 1440 reversals, 8 card projections and 8 manual sweeps\n";
}
