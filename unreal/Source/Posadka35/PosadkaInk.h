// Наклейки «Сарая». Та же система координат и укладка атласа, что и в drawWrap из tune3d.js.
#pragma once

#include "PosadkaType.h"
#include <string>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace PosadkaInk
{
struct Layer
{
    int Stamp = 0, Zone = 1;
    double X = 0, Y = 0, W = .45, H = .45, Angle = 0, Skew = 0;
    unsigned Color = 0xffffff;
    int Opacity = 100;
    bool Lettering = false, Hidden = false, Flip = false;
    std::string Text{};
    int Font = 0;
    bool operator==(const Layer&) const = default;
};

class Surface
{
    using Byte = std::uint8_t;
    static constexpr int Size = 2048, StampSize = 512;
    struct Rect
    {
        int L = Size, T = Size, R = 0, B = 0;
        bool Empty() const { return L >= R || T >= B; }
        void Include(Rect V)
        {
            if (V.Empty()) return;
            L = std::min(L,V.L); T = std::min(T,V.T);
            R = std::max(R,V.R); B = std::max(B,V.B);
        }
    };
    struct Projection
    {
        Rect Bounds;
        double Cx, Cy, Ux, Uy, Vx, Vy;
        int ULevel, VLevel;
    };

    // Размеры зоны в метрах и пикселях. Все границы кратны 16 даже у нижнего ряда.
    struct Panel { int X, Y, W, H; double MetresX, MetresY; };
    static constexpr Panel Panels[] = {
        {0,560,2048,560,4.4,1.4}, {1024,1632,1024,416,1.8,1.1},
        {0,0,2048,560,4.4,1.4}, {0,1632,1024,416,1.8,1.1},
        {0,1120,2048,512,1.8,4.4}
    };

    std::vector<Layer> Previous;
    const Byte* Source = nullptr;
    int Count = 0;
    // Свой уровень фильтрации по каждой оси. Узкая надпись не теряет детали по длине.
    // Строим только востребованные варианты. У одной маски не более 9 ступеней по оси.
    struct Filtered { int Width, Height; std::vector<Byte> Data; };
    std::vector<std::vector<Filtered>> Cache;

    struct TextMask { std::string Text; int Face; Filtered Bitmap; };
    mutable std::vector<TextMask> LettersCache;

    const Byte* Letters(const Layer& A, int W, int H) const
    {
        for (const auto& M : LettersCache)
            if (M.Face==A.Font && M.Bitmap.Width==W && M.Bitmap.Height==H && M.Text==A.Text)
                return M.Bitmap.Data.data();
        auto Data=Type.Raster(A.Text,A.Font,W,H);
        if (Data.size()!=std::size_t(W*H)) return nullptr;
        // Храним до 16 недавних размеров. Перенос и перекраска не требуют растеризации.
        if (LettersCache.size()>=16) LettersCache.erase(LettersCache.begin());
        LettersCache.push_back({A.Text,A.Font,{W,H,std::move(Data)}});
        return LettersCache.back().Bitmap.Data.data();
    }

    const Byte* Cached(int Index, int W, int H) const
    {
        if (W == StampSize && H == StampSize) return Source + std::size_t(Index)*StampSize*StampSize;
        for (const auto& M : Cache[Index])
            if (M.Width == W && M.Height == H) return M.Data.data();
        return nullptr;
    }

    const Byte* Mask(int Index, int W, int H)
    {
        if (const auto* Data = Cached(Index,W,H)) return Data;
        const int Sx = W < StampSize ? 2 : 1, Sy = H < StampSize ? 2 : 1;
        const int Stride = W*Sx;
        const Byte* Data = Mask(Index,Stride,H*Sy);
        std::vector<Byte> Out(W*H);
        for (int Y0 = 0; Y0 < H; ++Y0)
        for (int X0 = 0; X0 < W; ++X0)
        {
            const Byte* P = Data + Y0*Sy*Stride + X0*Sx;
            const Byte* Q = P + (Sy-1)*Stride;
            Out[Y0*W+X0] = Byte((P[0]+P[Sx-1]+Q[0]+Q[Sx-1]+2)/4);
        }
        Cache[Index].push_back({W,H,std::move(Out)});
        return Cache[Index].back().Data.data();
    }

    static int Filter(double A, double B, int Resolution=StampSize)
    {
        const double Span = std::hypot(A,B);
        int Level = 0;
        while ((Resolution >> Level)>1 && (Resolution >> Level)*Span > 2.0) ++Level;
        return Level;
    }

    static Projection Project(const Layer& A, int Zone, bool Mirror)
    {
        const Panel& P = Panels[Zone-1];
        const double M = Mirror ? -1 : 1;
        const double C = std::cos(A.Angle), S = M*std::sin(A.Angle), K = M*A.Skew;
        const double W = A.Flip != (Mirror && !A.Lettering) ? -A.W : A.W;
        // Вектор U направлен вправо на маске, V вниз. На крыше продольная ось идёт по X атласа.
        const double Ux = C*W, Uy = S*W, Vx = (S-C*K)*A.H, Vy = -(C+S*K)*A.H;
        const bool Top = Zone == 5;
        const double Fx = P.W/(Top ? P.MetresY : P.MetresX);
        const double Fy = P.H/(Top ? P.MetresX : -P.MetresY);
        const double X0 = P.X + .5*P.W*(1 + (Top ? A.Y : M*A.X));
        const double Y0 = P.Y + .5*P.H*(1 + (Top ? A.X : -A.Y));
        const double Ax = Fx*(Top ? Uy : Ux), Ay = Fy*(Top ? Ux : Uy);
        const double Bx = Fx*(Top ? Vy : Vx), By = Fy*(Top ? Vx : Vy);
        const double Det = Ax*By-Ay*Bx;
        if (!std::isfinite(X0+Y0+Det) || std::abs(Det) < 1e-10) return {};
        const double Rx = .5*(std::abs(Ax)+std::abs(Bx)), Ry = .5*(std::abs(Ay)+std::abs(By));
        const auto Clip = [](double V, int Lo, int Hi) { return int(std::clamp(V,double(Lo),double(Hi))); };
        Rect Bounds{Clip(std::floor(X0-Rx),P.X,P.X+P.W), Clip(std::floor(Y0-Ry),P.Y,P.Y+P.H),
                    Clip(std::ceil(X0+Rx),P.X,P.X+P.W), Clip(std::ceil(Y0+Ry),P.Y,P.Y+P.H)};
        Projection Q{Bounds,X0,Y0,By/Det,-Bx/Det,-Ay/Det,Ax/Det,0,0};
        Q.ULevel = Filter(Q.Ux,Q.Uy,A.Text.empty() ? StampSize : Size);
        Q.VLevel = Filter(Q.Vx,Q.Vy);
        return Q;
    }

    bool Visible(const Layer& A) const
    {
        return !A.Hidden && A.Opacity > 0 &&
               (A.Text.empty() ? A.Stamp >= 0 && A.Stamp < Count :
                Type.Ready() && A.Stamp==-1 && A.Font>=0 && A.Font<PosadkaType::Faces && PosadkaType::Valid(A.Text)) &&
               A.Zone >= 1 && A.Zone <= 6 && A.W > 0 && A.H > 0;
    }

    template<class Visit>
    void Each(const Layer& A, Visit Func) const
    {
        if (!Visible(A)) return;
        if (A.Zone == 6)
        {
            Func(Project(A,3,false));
            Func(Project(A,1,true));
        }
        else Func(Project(A,A.Zone,false));
    }

    static int Sample(const Byte* Data, int W, int H, double U, double V)
    {
        U = std::clamp(U*W-.5,0.,double(W-1));
        V = std::clamp(V*H-.5,0.,double(H-1));
        const int I = int(U), J = int(V);
        const int Fx = int((U-I)*256+.5), Fy = int((V-J)*256+.5);
        const Byte* A = Data+J*W, *B = A + (J+1 < H ? W : 0);
        const int Next = std::min(I+1,W-1);
        const int Top = A[I]*(256-Fx)+A[Next]*Fx, Bottom = B[I]*(256-Fx)+B[Next]*Fx;
        return (Top*(256-Fy)+Bottom*Fy+32768)>>16;
    }

    void Paint(const Layer& A, const Projection& Q)
    {
        const Rect R{std::max(X,Q.Bounds.L),std::max(Y,Q.Bounds.T),
                     std::min(X+Width,Q.Bounds.R),std::min(Y+Height,Q.Bounds.B)};
        if (R.Empty()) return;
        const int W = (A.Text.empty() ? StampSize : Size) >> Q.ULevel, H = StampSize >> Q.VLevel;
        const Byte* Alpha = A.Text.empty() ? Mask(A.Stamp,W,H) : Letters(A,W,H);
        if (!Alpha) return;
        const int Opacity = std::min(100,A.Opacity);
        const int Blue = A.Color & 255, Green = (A.Color >> 8) & 255, Red = (A.Color >> 16) & 255;
        for (int J = R.T; J < R.B; ++J)
        {
            Byte* D = Pixels[0].data()+4*(J*Size+R.L);
            const double U0 = .5 + (J+.5-Q.Cy)*Q.Uy, V0 = .5 + (J+.5-Q.Cy)*Q.Vy;
            for (int I = R.L; I < R.R; ++I, D+=4)
            {
                // Отсчёт от центра слоя, иначе при частичном обновлении меняется округление.
                const double U = U0 + (I+.5-Q.Cx)*Q.Ux, V = V0 + (I+.5-Q.Cx)*Q.Vx;
                if (!(U >= 0 && V >= 0 && U < 1 && V < 1)) continue;
                const int Weight = (Sample(Alpha,W,H,U,V)*Opacity+50)/100;
                if (!Weight) continue;
                const int Rest = 255-Weight;
                D[0] = Byte((Blue*Weight+D[0]*Rest+127)/255);
                D[1] = Byte((Green*Weight+D[1]*Rest+127)/255);
                D[2] = Byte((Red*Weight+D[2]*Rest+127)/255);
                D[3] = Byte(Weight+(D[3]*Rest+127)/255);
            }
        }
    }

    void Downsample(int Level)
    {
        const int N = Size >> Level;
        for (int J = Y>>Level; J < ((Y+Height)>>Level); ++J)
        {
            const int Start = X>>Level;
            const Byte* A = Pixels[Level-1].data()+8*(2*J*N+Start);
            Byte* Out = Pixels[Level].data()+4*(J*N+Start);
            for (int I = 0; I < (Width>>Level); ++I, A+=8, Out+=4)
                for (int K = 0; K < 4; ++K)
                    Out[K] = Byte((A[K]+A[K+4]+A[K+8*N]+A[K+8*N+4]+2)/4);
        }
    }

public:
    // BGRA8 с предумноженной альфой. Прямоугольник обновления задан в пикселях уровня 0.
    std::array<std::vector<Byte>,5> Pixels;
    int X = 0, Y = 0, Width = 0, Height = 0;

    PosadkaType::Font Type;
    void Reset()
    {
        auto Loaded = std::move(Type);
        *this = Surface{};
        Type = std::move(Loaded);
    }

    // Координаты wrapAt внутри панели, [-1,1] вправо и вверх. На крыше вверх смотрит нос.
    // Прозрачный участок верхнего штампа пропускает нажатие к слою под ним.
    int Pick(const std::vector<Layer>& Layers, int Zone, double U, double V) const
    {
        if ((!Source && !Type.Ready()) || Zone<1 || Zone>5 || !(std::abs(U)<=1 && std::abs(V)<=1)) return -1;
        const Panel& P = Panels[Zone-1];
        const double Px = P.X + .5*P.W*(1+(Zone==5 ? V : U));
        const double Py = P.Y + .5*P.H*(1+(Zone==5 ? U : -V));
        for (int I=int(std::min<std::size_t>(300,Layers.size()))-1; I>=0; --I)
        {
            const auto& A = Layers[I];
            if (!Visible(A) || (A.Zone!=Zone && !(A.Zone==6 && (Zone==1 || Zone==3)))) continue;
            const Projection Q = Project(A,Zone,A.Zone==6 && Zone==1);
            if (Q.Bounds.Empty()) continue;
            const double S = .5 + (Py-Q.Cy)*Q.Uy + (Px-Q.Cx)*Q.Ux;
            const double T = .5 + (Py-Q.Cy)*Q.Vy + (Px-Q.Cx)*Q.Vx;
            if (!(S>=0 && S<1 && T>=0 && T<1)) continue;
            int W = (A.Text.empty() ? StampSize : Size) >> Q.ULevel, H = StampSize >> Q.VLevel;
            const Byte* Alpha = A.Text.empty() ? Cached(A.Stamp,W,H) : Letters(A,W,H);
            if (!Alpha && !A.Text.empty()) continue;
            if (!Alpha) // Новый размер слоя до ближайшего Draw.
            {
                W = H = StampSize;
                Alpha = Cached(A.Stamp,W,H);
            }
            if (Sample(Alpha,W,H,S,T)*std::min(100,A.Opacity) >= 50) return I;
        }
        return -1;
    }

    // Исходные маски неизменны до Reset или смены адреса библиотеки.
    bool Draw(const std::vector<Layer>& Layers, const Byte* Masks, int MaskCount)
    {
        X = Y = Width = Height = 0;
        if (MaskCount < 0 || (!Masks && MaskCount)) return false;
        const std::size_t N = std::min<std::size_t>(Layers.size(),300);
        Rect Area;
        if (Pixels[0].empty() || Source != Masks || Count != MaskCount)
        {
            Source = Masks;
            Count = MaskCount;
            Cache.clear();
            Cache.resize(Count);
            for (int I = 0; I < 5; ++I) Pixels[I].resize(4*(Size>>I)*(Size>>I));
            Area = {0,0,Size,Size};
        }
        else
        {
            std::size_t First = 0, Old = Previous.size(), End = N;
            while (First < Old && First < End && Previous[First] == Layers[First]) ++First;
            while (First < Old && First < End && Previous[Old-1] == Layers[End-1]) { --Old; --End; }
            if (First == End && First == Old) return false;
            const auto Include = [&Area](const Projection& Q) { Area.Include(Q.Bounds); };
            for (std::size_t I = First; I < Old; ++I) Each(Previous[I],Include);
            for (std::size_t I = First; I < End; ++I) Each(Layers[I],Include);
        }
        Previous.assign(Layers.begin(),Layers.begin()+N);
        if (Area.Empty()) return false;
        X = Area.L & ~15; Y = Area.T & ~15;
        Width = ((Area.R+15) & ~15)-X;
        Height = ((Area.B+15) & ~15)-Y;
        for (int Row = Y; Row < Y+Height; ++Row)
            std::fill_n(Pixels[0].data()+4*(Row*Size+X),4*Width,Byte(0));
        for (const auto& A : Previous) Each(A,[&](const Projection& Q) { Paint(A,Q); });
        for (int I = 1; I < 5; ++I) Downsample(I);
        return true;
    }
};
}
