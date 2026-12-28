// Колер кузова. В профиле храним точный RGB, а не округлённые положения ползунков HSV.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaLacquer
{
struct Mix
{
    int Tint=-1;
    std::array<int,3> Surface{-1,-1,-1}; // Металлик, гладкость, лак.
    constexpr bool Valid() const
    {
        if (Tint< -1 || Tint>0xffffff) return false;
        if (Surface[0]==-1) return Surface[1]==-1 && Surface[2]==-1;
        for (int V:Surface) if (V<0 || V>100) return false;
        return true;
    }
    constexpr bool Empty() const { return *this==Mix{}; }
    bool operator==(const Mix&) const = default;
};

struct Color { const char* Name; int RGB; };
struct Coating { const char* Name; std::array<int,3> Surface; };

// Порядок и названия из js/painteditor.js. Вторая шкала — гладкость, а не шероховатость.
inline constexpr std::array<Color,36> Colors{{
    {"Слоновая кость",0xdcdad3},{"Снежный",0xf2f1ec},{"Серебро",0xc9ccd2},
    {"Кварц",0x8f9499},{"Графит",0x3a3d42},{"Чёрный",0x101114},
    {"Коралл",0xf86352},{"Алый",0xd0202a},{"Рубин",0xa01432},
    {"Вишня",0x7a1f1f},{"Гранат",0x501b29},{"Баклажан",0x5a2f4a},
    {"Лимон",0xf0d24a},{"Янтарь",0xd7a21a},{"Мандарин",0xe8622c},
    {"Медь",0xb55729},{"Шампань",0xc2a878},{"Кофе",0x5a4632},
    {"Лайм",0xabcb36},{"Тайга",0x3f8f5a},{"Хвоя",0x2f5a44},
    {"Малахит",0x0b5149},{"Мурена",0x20c0b8},{"Полынь",0x7fb7a6},
    {"Лёд",0x97cede},{"Лазурь",0x3aa0d8},{"Балтика",0x1e63b0},
    {"Кобальт",0x153f99},{"Сапфир",0x1f3f6e},{"Полночь",0x172039},
    {"Сирень",0xada5db},{"Аметист",0x8a4fb0},{"Ирис",0x4e3e92},
    {"Слива",0x381849},{"Фуксия",0xbe2377},{"Роза",0xe06aa0}
}};
inline constexpr std::array<Color,6> CompactColors{{
    {"Сакура",0xf5b2c6},{"Розовый кварц",0xde8499},{"Карамель",0xeb679c},
    {"Жвачка",0xed569f},{"Пион",0xd33170},{"Алый лак",0xb50b19}
}};
inline constexpr std::array<Coating,6> Coats{{
    {"Глянец",{0,70,100}}, {"Металлик",{75,68,100}}, {"Перламутр",{45,78,100}},
    {"Мат",{5,15,0}}, {"Сатин",{25,45,25}}, {"Хром",{100,96,100}}
}};

// В окрестности перламутрового образца плавно уменьшаем долю слюды.
// Значения стандартной палитры, металлика, мата и хрома не затрагиваем.
inline double PearlStrength(const std::array<int,3>& Surface)
{
    const auto Falloff=[](double X)
    {
        const double T=std::max(0.,1.-std::abs(X));
        return T*T*(3.-2.*T);
    };
    return Falloff((Surface[0]-45)/22.)*Falloff((Surface[1]-78)/30.)*std::clamp(Surface[2]/100.,0.,1.);
}

inline double Smooth(double A,double B,double V)
{
    const double T=std::clamp((V-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}

inline std::array<double,5> Parameters(const std::array<int,3>& Surface)
{
    const auto Unit=[](int V) { return std::clamp(V,0,100)/100.; };
    const double Metal=Unit(Surface[0]), Matte=1.-Unit(Surface[1]);
    return {.05+.85*Matte,Metal,Unit(Surface[2]),.04+.54*Smooth(.20,.97,Matte),
            std::clamp(Metal*(1.-Smooth(.75,1.,Metal))*1.18,0.,1.)};
}

namespace Detail
{
using HSV=std::array<double,3>;

inline HSV Split(int RGB)
{
    const double R=((RGB>>16)&255)/255., G=((RGB>>8)&255)/255., B=(RGB&255)/255.;
    const double V=std::max({R,G,B}), D=V-std::min({R,G,B});
    double H=0;
    if (D>0)
        H=V==R ? std::fmod((G-B)/D+6.,6.) : V==G ? (B-R)/D+2. : (R-G)/D+4.;
    return {H/6.,V>0 ? D/V : 0.,V};
}

inline int Join(const HSV& Values)
{
    const auto [H,S,V]=Values;
    const auto Byte=[&](int N)
    {
        const double K=std::fmod(N+6.*H,6.);
        return int(std::lround(255.*(V-V*S*std::clamp(std::min(K,4.-K),0.,1.))));
    };
    return (Byte(5)<<16) | (Byte(3)<<8) | Byte(1);
}

inline int Mark(const HSV& V,int Axis) { return int(std::lround(V[Axis]*(Axis ? 100 : 360))); }
}

inline int FromHSV(int H,int S,int V)
{
    return Detail::Join({std::clamp(H,0,360)/360.,std::clamp(S,0,100)/100.,std::clamp(V,0,100)/100.});
}

struct Editor
{
    bool Active=false, Comparing=false, Palette=false, CompactBody=false;
    int ColorCount() const { return int(Colors.size()+(CompactBody ? CompactColors.size() : 0)); }
    const Color& Swatch(int I) const
    {
        return I<int(Colors.size()) ? Colors[I] : CompactColors[I-Colors.size()];
    }
    int Focus=0, Drag=-1;
    Mix Original, Draft;
    std::array<int,6> Value{};

    int RGB() const { return Draft.Tint<0 ? Stock : Draft.Tint; }
    int OriginalRGB() const { return Original.Tint<0 ? Stock : Original.Tint; }
    Mix StockMix() const { return {Stock,Base}; }
    bool Pending() const { return Active && Draft!=Original; }

    void Open(Mix Installed,int StockRGB,std::array<int,3> StockSurface)
    {
        Close();
        if (!Installed.Valid() || StockRGB<0 || StockSurface[0]<0 || !Mix{StockRGB,StockSurface}.Valid()) return;
        Stock=StockRGB;
        Base=StockSurface;
        Original=Installed;
        Active=true;
        Reset();
    }

    void Set(int Axis,int Number)
    {
        if (!Active || Comparing || Axis<0 || Axis>=6) return;
        const int Limit=Axis ? 100 : 360;
        Number=std::clamp(Number,0,Limit);
        if (Value[Axis]==Number) return;
        Value[Axis]=Number;
        if (Axis>=3) { UpdateSurface(); return; }

        // Не переводим RGB в целые проценты и обратно при каждом движении.
        // Особенно важно для серого: новый оттенок запоминается до появления
        // насыщенности, а одного движения по оттенку для оплаты недостаточно.
        Current[Axis]=Matches(Anchor,Axis) ? Anchor[Axis] :
                      Matches(Initial,Axis) ? Initial[Axis] : double(Number)/Limit;
        if (Matches(Initial)) Current=Initial;
        else if (Matches(Factory)) Current=Factory;
        else if (Matches(Anchor)) Current=Anchor;
        Tint(Detail::Join(Current));
    }

    void Sample(int I)
    {
        if (!Active || Comparing || I<0 || I>=ColorCount()) return;
        if (Palette) Focus=I;
        SampleRGB(Swatch(I).RGB);
    }

    // Точный цвет с сетки или из истории. Покрытие получателя сохраняется.
    void SampleRGB(int ColorRGB)
    {
        if (!Active || Comparing || ColorRGB<0 || ColorRGB>0xffffff || ColorRGB==RGB()) return;
        SetHSV(Detail::Split(ColorRGB));
        Tint(ColorRGB);
    }

    void Coat(int I)
    {
        if (!Active || Comparing || I<0 || I>=int(Coats.size())) return;
        if (Palette) Focus=ColorCount()+I;
        for (int J=0; J<3; ++J) Value[3+J]=Coats[I].Surface[J];
        UpdateSurface();
    }

    // У зон разные заводские оттенки и покрытия. Привязки к исходному
    // материалу восстанавливаем относительно получателя, а не источника.
    void CopyFrom(const Editor& Source)
    {
        if (!Active || Comparing || !Source.Active || Source.Comparing || !Source.Draft.Valid()) return;
        Drag=-1;
        const int ColorRGB=Source.RGB();
        if (ColorRGB!=RGB())
        {
            SetHSV(Detail::Split(ColorRGB));
            Tint(ColorRGB);
        }
        const auto& S=Source.Draft.Surface[0]<0 ? Source.Base : Source.Draft.Surface;
        for (int I=0; I<3; ++I) Value[3+I]=S[I];
        UpdateSurface();
    }

    // Как в paintMove: при переходе из ряда в 6 образцов к ряду из 2
    // покрытий выбираем ближайший центр. За границы палитры не переходим.
    void Step(int DX,int DY)
    {
        if (!Active || Comparing || !Palette || Focus<0 || Focus>=ColorCount()+int(Coats.size())) return;
        if ((DX==0)==(DY==0) || DX< -1 || DX>1 || DY< -1 || DY>1) return;
        const int Rows=ColorCount()/6;
        const int Row=Focus<ColorCount() ? Focus/6 : Rows+(Focus-ColorCount())/2;
        const int Next=Row+DY;
        if (Next<0 || Next>=Rows+int(Coats.size())/2) return;
        const int Width=Row<Rows ? 6 : 2, Target=Next<Rows ? 6 : 2;
        const int Col=Focus%Width;
        const int X=DX ? Col+DX : (2*Col+1)*Target/(2*Width);
        if (X<0 || X>=Target) return;
        if (Next<Rows) Sample(6*Next+X);
        else Coat(2*(Next-Rows)+X);
    }

    void Reset()
    {
        if (!Active || Comparing) return;
        Draft=Original;
        Drag=-1;
        Initial=Detail::Split(OriginalRGB());
        Factory=Detail::Split(Stock);
        SetHSV(Initial);
        for (int I=0; I<3; ++I) Value[3+I]=Original.Surface[0]<0 ? Base[I] : Original.Surface[I];
    }

    void Close() { *this=Editor{}; }

private:
    int Stock=0;
    std::array<int,3> Base{};
    Detail::HSV Initial{}, Factory{}, Anchor{}, Current{};

    void SetHSV(const Detail::HSV& HSV)
    {
        Anchor=Current=HSV;
        for (int I=0; I<3; ++I) Value[I]=Detail::Mark(HSV,I);
    }
    bool Matches(const Detail::HSV& HSV,int I) const
    {
        const int Delta=std::abs(Value[I]-Detail::Mark(HSV,I));
        return !Delta || (!I && Delta==360);
    }
    bool Matches(const Detail::HSV& HSV) const
    {
        return Matches(HSV,0) && Matches(HSV,1) && Matches(HSV,2);
    }
    void Tint(int ColorRGB)
    {
        Draft.Tint=ColorRGB==OriginalRGB() ? Original.Tint : ColorRGB==Stock ? -1 : ColorRGB;
    }
    void UpdateSurface()
    {
        const std::array<int,3> S={Value[3],Value[4],Value[5]};
        Draft.Surface=S==Original.Surface ? Original.Surface : S==Base ? Mix{}.Surface : S;
    }
};
}
