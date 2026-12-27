// Камера мастерской. Вход как в js/tune3d.js, выход в локальных сантиметрах автомобиля UE.
#pragma once

#include <algorithm>
#include <cmath>

namespace PosadkaOrbit
{
constexpr double Pi = 3.14159265358979323846;

struct Vec
{
    double X = 0, Y = 0, Z = 0;
    Vec operator+(Vec B) const { return {X + B.X, Y + B.Y, Z + B.Z}; }
    Vec operator-(Vec B) const { return {X - B.X, Y - B.Y, Z - B.Z}; }
    Vec operator*(double K) const { return {X * K, Y * K, Z * K}; }
    double Dot(Vec B) const { return X * B.X + Y * B.Y + Z * B.Z; }
    double Length() const { return std::sqrt(Dot(*this)); }
};

struct View
{
    double Yaw = 0, Pitch = 0, Dist = 0;
    Vec T{};
    double Duration = 0; // Для специальных планов showroom.js.
    double Lens = 0; // Дополнительная кратность. Ноль соответствует штатному объективу.
    bool Sized = false; // В сохранённом кадре Pose() дистанция уже соответствует машине.
};

struct Shot
{
    Vec Eye, Target;
    double Fov; // Горизонтальный угол, градусы.
};

constexpr View Overview{-0.62, 0.012, 5.58, {0, 0.70, 0}};

// Лента ливрей занимает низ кадра. На наклонном плане целимся чуть
// ниже кузова, на виде сверху поднимаем его в кадре вдоль поперечной оси.
constexpr int WrapViews = 6;
inline View WrapView(int Index, View OverviewPlan)
{
    switch (Index)
    {
    case 1: return {-1.47,.13,5.74,{0,.43,0},.83};
    case 2: return {-2.81,.23,6.30,{0,.30,-.30},.96};
    case 3: return {1.49,.13,5.74,{0,.43,0},1.04};
    case 4: return {.22,.43,7.68,{0,.16,.25},.98};
    case 5: return {-1.52,1.24,6.07,{.30,.56,0},1.12};
    default:
        OverviewPlan.Yaw=-1.027;
        OverviewPlan.Pitch=.206;
        OverviewPlan.Dist=6.18;
        OverviewPlan.T={0,.445,0};
        return OverviewPlan;
    }
}

// Редактор наклеек. На виде сверху нос машины направлен вверх.
inline View StickerView(int Zone)
{
    switch (Zone)
    {
    case 2: return {-Pi,.08,5.40,{0,.36,-1.15},.96};
    case 3: return {Pi/2,.052,5.56,{0,.446,0},.95};
    case 4: return {0,.095,5.40,{0,.36,1.15},.96};
    case 5: return {-Pi,1.25,9,{0,.86,-1.13},1.12};
    default: return {-Pi/2,.052,5.56,{0,.446,0},.90};
    }
}

class Camera
{
public:
    void Reset() { *this = Camera{}; }
    void Home() { ShowCard(false); Look(General); }

    // На смене модели сохраняем текущую точку обзора. Ширину проекции
    // и вылет камеры у колеса меняем плавно, даже при повторном нажатии Q/E.
    void SetBody(Vec Half, double RadiusScale, View Plan, bool Snap)
    {
        General = Plan;
        OldHalf = Size;
        NewHalf = Half;
        WheelScale = RadiusScale;
        Resize = 0;
        if (Snap)
        {
            Size = Half;
            Resize = GalleryWeight = 1;
            Current = Aim = General;
            Speed = {};
            Duration = 0;
        }
    }
    void ShowCard(bool Visible,double Shift=.12,bool FromBumper=false)
    {
        if (Visible && !CardVisible && Card==0) SwingTime=FromBumper ? 0 : .88;
        CardVisible=Visible;
        if (!Visible) return;
        CardAim=std::clamp(Shift,0.,.20);
        if (Card==0) CardShift=CardAim;
    }
    bool Flying() const { return Duration > 0; }
    double Progress() const { return Flying() ? Elapsed / Duration : 1; }
    const View& Pose() const { return Current; }

    void Look(View Next)
    {
        if (!std::isfinite(Next.Yaw + Next.Pitch + Next.Dist + Next.T.X + Next.T.Y + Next.T.Z + Next.Lens)) return;
        Next.Lens = std::clamp(Next.Lens,0.,3.);
        Next.T.X = std::abs(Next.T.X);
        const bool Wheel = Next.T.X > 0.55 && Next.T.Y < 0.43 && std::abs(Next.T.Z) > 0.82 && Next.Dist <= 2.1;
        // Выбираем дистанцию для диска и шины до начала перелёта. Ракурсы
        // подвески (от 1,85 м) уже учитывают радиус в редакторе.
        if (Wheel && !Next.Sized && Next.Dist<1.8) Next.Dist*=WheelScale;
        Next.Sized = true;
        Next.Dist = std::clamp(Next.Dist, 0.42, 9.0);
        Next.Pitch = std::clamp(Next.Pitch, -0.15, 1.25);
        const double Turn = std::remainder(Next.Yaw - Current.Yaw, 2 * Pi);
        Next.Yaw = Current.Yaw + Turn;
        if (std::abs(std::remainder(Next.Yaw - Aim.Yaw, 2 * Pi)) < 1e-7 &&
            Next.Pitch == Aim.Pitch && Next.Dist == Aim.Dist && Next.Lens == Aim.Lens && (Next.T - Aim.T).Length() < 1e-7)
            return;

        From = Current;
        Initial = Speed;
        Aim = Next;
        Elapsed = 0;
        const Vec Travel = Aim.T - From.T;
        const double Zoom = Aim.Dist - From.Dist, Arc = std::abs(Turn);
        const bool Moving = std::abs(Speed.Yaw) + std::abs(Speed.Pitch) +
                            std::abs(Speed.Dist) + std::abs(Speed.Lens) + Speed.T.Dot(Speed.T) > 0.001;
        const bool Reverse = Initial.Yaw * Turn + 0.12 * Initial.Dist * Zoom + 0.25 * Initial.T.Dot(Travel) < 0;
        const bool CloseWheel = Wheel && Current.Dist < 2.1 && Arc < 1.5;
        const bool Across = Wheel && Current.Dist < 2.1 && std::abs(Travel.Z) > 1.8;
        const bool Mirror = Wheel && Current.Dist < 2.1 && std::sin(From.Yaw) * std::sin(Aim.Yaw) < 0;
        Duration = std::clamp(0.45 + 0.55 * Arc + 0.055 * std::abs(Zoom), 0.45, 1.02) - (Moving ? 0.14 : 0);
        if (!Moving && Next.Duration > 0) Duration = std::clamp(Next.Duration, 0.3, 1.5);
        if (Across) Duration = 1.02;
        // Если весь борт в кадре, путь до противоположного порога длиннее
        // обычного приближения к детали. Учитываем и радиус, и угол поворота.
        if (!Moving && Arc>2. && From.Dist>5. && std::abs(std::sin(From.Yaw))>.96)
            Duration=std::max(Duration,std::min(1.26,.50+.025*Arc*(From.Dist+Aim.Dist)));
        // Время открытия карточки с общего плана слишком мало для облёта с другого борта.
        if (Mirror) Duration = std::max(Duration, 0.52 + 0.30 * Arc);
        Lift = CloseWheel && !Across ? 0 : std::min(0.85, Arc * 0.38) + std::max(0.0, Travel.Length() - 1.5) * 0.28;
        Carry = Reverse ? 0.11 : 0.26;
    }

    // Изменения углов в радианах, масштаб мультипликативный. Нулевой жест не останавливает полёт.
    void Orbit(double Yaw, double Pitch, double Zoom = 1)
    {
        if (!std::isfinite(Yaw + Pitch + Zoom) || Zoom <= 0 || (!Yaw && !Pitch && Zoom == 1)) return;
        if (Flying())
        {
            Aim = Current;
            Duration = 0;
        }
        Aim.Yaw += Yaw;
        if (Pitch) Aim.Pitch = std::clamp(Aim.Pitch + Pitch, -0.02, 1.25);
        if (Zoom != 1) Aim.Dist = std::clamp(Aim.Dist * Zoom, Aim.Dist < 0.95 ? 0.42 : 0.95, 9.0);
    }

    Shot Tick(double Seconds, double Aspect = 16./9., bool Gallery = false)
    {
        if (std::isfinite(Seconds) && Seconds > 0)
        {
            if (Resize < 1)
            {
                Resize = std::min(1.,Resize + Seconds/.4);
                Size = OldHalf + (NewHalf-OldHalf)*Smooth(Resize);
            }
            GalleryWeight=std::clamp(GalleryWeight+(Gallery ? Seconds : -Seconds)/.4,0.,1.);
            Card = std::clamp(Card + (CardVisible ? Seconds : -Seconds) / 0.4, 0.0, 1.0);
            SwingTime=std::min(.88,SwingTime+Seconds);
            CardShift+=std::clamp(CardAim-CardShift,-Seconds*.24,Seconds*.24);
            if (Flying()) Fly(Seconds);
            else
            {
                const auto Damp = [Seconds](double Delta, double Rate) { return Delta * std::exp(-Rate * Seconds); };
                Current.Yaw = Aim.Yaw + Damp(Current.Yaw - Aim.Yaw, 7.2);
                Current.Pitch = Aim.Pitch + Damp(Current.Pitch - Aim.Pitch, 6.2);
                Current.Dist = Aim.Dist + Damp(Current.Dist - Aim.Dist, 4.2);
                Speed = {(Aim.Yaw - Current.Yaw) * 7.2, (Aim.Pitch - Current.Pitch) * 6.2,
                         (Aim.Dist - Current.Dist) * 4.2, {}};
            }
        }
        Shot Result=Frame();
        // Сохраняем вертикальное поле в галерее на широком мониторе.
        // Эту же оптику используем для проекции меток при выходе.
        if (GalleryWeight>0 && std::isfinite(Aspect) && Aspect>16./9.)
        {
            const double Scale=1+Smooth(GalleryWeight)*(Aspect*9/16-1);
            Result.Fov=360/Pi*std::atan(std::tan(Result.Fov*Pi/360)*Scale);
        }
        return Result;
    }

private:
    View Current = Overview, Aim = Overview, General = Overview, From{}, Speed{}, Initial{};
    // Полуразмеры в метрах UE, отдельно от радиуса колеса.
    Vec Size{2.08,.83,.70}, OldHalf{}, NewHalf{};
    double WheelScale = 1, Resize = 1;
    double Duration = 0, Elapsed = 0, Carry = 0, Lift = 0;
    bool CardVisible = false;
    double CardShift=.12,CardAim=.12,SwingTime=.88;
    double Card = 0, GalleryWeight = 0;

    void Fly(double Seconds)
    {
        Elapsed += Seconds;
        if (Elapsed >= Duration - 1e-12)
        {
            Current = Aim;
            Duration = 0;
            Speed = {};
            return;
        }
        // Сохраняем скорость показанного кадра при прерывании, быстрее гасим её при развороте.
        const double U = Elapsed / Duration;
        const double K = U * U * (3 - 2 * U), DK = 6 * U * (1 - U) / Duration;
        const double Arc = 4 * K * (1 - K) * Lift, DArc = 4 * DK * (1 - 2 * K) * Lift;
        const double R = std::max(0.0, 1 - Elapsed / Carry);
        const double Lead = Carry * (1 - R * R * R) / 3;
        const double Drift = Lead * (1 - K), DDrift = R * R * (1 - K) - Lead * DK;
        const auto Blend = [&](double W, double V, double A) -> View
        {
            return {(Aim.Yaw - From.Yaw) * W + Initial.Yaw * V,
                    (Aim.Pitch - From.Pitch) * W + Initial.Pitch * V + 0.037 * A,
                    (Aim.Dist - From.Dist) * W + Initial.Dist * V + A,
                    (Aim.T - From.T) * W + Initial.T * V, 0,
                    (Aim.Lens - From.Lens) * W + Initial.Lens * V};
        };
        const View Delta = Blend(K, Drift, Arc);
        Current = {From.Yaw + Delta.Yaw, From.Pitch + Delta.Pitch, From.Dist + Delta.Dist, From.T + Delta.T,
                   0,std::clamp(From.Lens+Delta.Lens,0.,3.),true};
        Speed = Blend(DK, DDrift, DArc);
    }

    static double Smooth(double X)
    {
        X = std::clamp(X, 0.0, 1.0);
        return X * X * (3 - 2 * X);
    }

    static double Exit(double P, double D, double HalfSize)
    {
        return std::abs(D) < 1e-7 ? 1e6 : (std::copysign(HalfSize, D) - P) / D;
    }

    static Vec Centimetres(Vec Point) { return {100 * Point.Z, -100 * Point.X, 100 * Point.Y}; }

    // При взгляде сверху ход камеры ограничивает потолок. Угол подбирается
    // по восьми углам габарита, включая ближайшие к объективу углы бамперов.
    double BodyTangent(Vec Eye,Vec Focus) const
    {
        const Vec To=Focus-Eye;
        const Vec F=To*(1./To.Length());
        const double H=std::hypot(F.X,F.Z);
        const Vec Right{F.Z/H,0.,-F.X/H};
        const Vec Up{-F.X*F.Y/H,H,-F.Z*F.Y/H};
        double Slope=0.;
        for (double X:{-Size.Y,Size.Y})
        for (double Y:{0.,2.*Size.Z})
        for (double Z:{-Size.X,Size.X})
        {
            const Vec Ray=Vec{X,Y,Z}-Eye;
            const double Span=std::max(std::abs(Ray.Dot(Right)),std::abs(Ray.Dot(Up))*16./9.);
            Slope=std::max(Slope,Span/Ray.Dot(F));
        }
        return Slope;
    }

    Shot Frame() const
    {
        const double SY = std::sin(Current.Yaw), CY = std::cos(Current.Yaw), CP = std::cos(Current.Pitch);
        const Vec Dir{SY * CP, std::sin(Current.Pitch), CY * CP};
        Vec Focus = Current.T;
        // Переносим взгляд между левым и правым бортом без скачка на оси. У колеса дуга шире.
        // Сохраняем ширину дуги и посередине порога при переходе по диагонали.
        const double Wheel = Smooth((0.55 - Focus.Y) / 0.15) * Smooth((Focus.X - 0.5) / 0.18);
        Focus.X *= 2 * Smooth(0.5 + 0.5 * SY / (0.333 + 0.367 * Wheel)) - 1;
        // Границы в метрах включают обвес, зеркала и спойлер. Даже когда цель внутри машины,
        // объектив остаётся снаружи. Под потолком и у стен компенсируем нехватку хода углом обзора.
        const double Clearance = std::min({Exit(Focus.X, Dir.X, 1.16), Exit(Focus.Z, Dir.Z, 2.55),
                                           Dir.Y > 0 ? (2.06 - Focus.Y) / Dir.Y : 1e6});
        const double Room = std::min({Exit(Focus.X, Dir.X, 7.60), Exit(Focus.Z, Dir.Z, 7.60),
                                     Dir.Y > 0 ? (4.45 - Focus.Y) / Dir.Y : 1e6, 7.4});
        const double Zoom = std::max(0.42, Current.Dist);
        const double D = std::min(std::max(Zoom, Clearance), Room);
        Vec Eye = Focus + Dir * D;
        Eye.Y = std::max(Eye.Y, 0.12);
        // На общем плане середина экранной проекции не совпадает с центром кузова.
        const double Fit = std::max(0.0, 1 - std::hypot(Focus.X, Focus.Z)) * Smooth((D - 2.5) * 0.5);
        if (Fit > 0)
        {
            double Left = 0, Right = 0;
            for (double X : {-Size.Y, Size.Y})
            for (double Z : {-Size.X, Size.X})
            {
                const double U = (X * CY - Z * SY) / (D - (X * SY + Z * CY) * CP);
                Left = std::min(Left, U);
                Right = std::max(Right, U);
            }
            Focus = Focus + Vec{CY, 0, -SY} * (D * 0.5 * (Left + Right) * Fit);
        }
        double Tan = std::tan(17 * Pi / 180) * std::max(1.0, Zoom / D) * 16.0 / (9.0 * (1.0 + Current.Lens));
        // Только для обхода машины целиком. При ручном наезде постепенно
        // снимаем ограничение, иначе колёсико мыши перестанет приближать.
        const double Body = Smooth((Current.Pitch-.04)/.08) * Smooth((Zoom-3.5)/1.3) *
                            (1.-Smooth(std::hypot(Current.T.X,Current.T.Z)/.10)) * (1.-Smooth(Card));
        if (Body>0)
        {
            const double Need = BodyTangent(Eye,Focus)/.86;
            Tan += Body * std::max(0.,Need-Tan);
        }
        Shot S{Centimetres(Eye), Centimetres(Focus), 360.0 / Pi * std::atan(Tan)};
        if (Card > 0)
        {
            // Для общего плана уводим деталь вправо на 12%, у крупного плана диска ход короче.
            // Поворачиваем взгляд, сохраняя положение объектива и высоту точки в проекции.
            const Vec V = S.Target - S.Eye;
            const double H = std::hypot(V.X, V.Y);
            // При переходе с центральной метки бампера сначала освобождаем
            // левую треть под карточку. К концу поворота камера догоняет
            // машину. Сравнение и смена детали не повторяют этот ход.
            const double Swing=.128*Smooth(SwingTime/.48)*Smooth((.88-SwingTime)/.4);
            const double K = 2 * (CardShift+Swing) * Smooth(Card) * Tan;
            if (H > 1e-6)
            {
                const double Sn = std::min(0.99, V.Length() / H * K / std::sqrt(1 + K * K));
                const double Cs = std::sqrt(1 - Sn * Sn);
                S.Target = S.Eye + Vec{(V.X * Cs + V.Y * Sn) * Cs, (V.Y * Cs - V.X * Sn) * Cs, V.Z}
                                     * std::sqrt(1 + K * K);
            }
        }
        return S;
    }
};
}
