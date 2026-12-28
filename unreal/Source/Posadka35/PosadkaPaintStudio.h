// Единая примерка кузова и четырёх зон дисков. До подтверждения каталог не изменяется.
#pragma once
#include "PosadkaStyle.h"
#include <charconv>

namespace PosadkaLacquer
{
// js/tune3d.js RIM0: в редакторе вместо шероховатости показывается гладкость.
inline constexpr std::array<int,3> RimBase(bool Lip)
{
    return {95,Lip ? 90 : 83,0};
}

// Параметры наружной поверхности штатного колеса после P35WheelTrim.
// Смена одной лишь шины не должна менять отражения на металле.
inline constexpr std::array<double,2> FactoryRim(bool Lip,bool Alloy)
{
    if (Alloy) return {Lip ? .10 : .30,Lip ? .95 : .83};
    return {Lip ? .10 : .50,Lip ? .90 : .30};
}

inline std::array<double,4> RimParameters(const std::array<int,3>& Surface,bool Lip,bool Stamped)
{
    const auto S=Surface[0]<0 ? RimBase(Lip) : Surface;
    auto P=Parameters(S);
    if (Stamped)
    {
        // Лак постепенно закрывает порошковую фактуру штампованного диска.
        const double Bare=.056+.729*std::pow(1.-std::clamp(S[1],0,100)/100.,Lip ? .67 : .48);
        const double Weight=Smooth(.7,.95,P[1])*(1.-Smooth(0.,.35,P[2]));
        P[0]+=(Bare-P[0])*Weight;
    }
    return {P[0],P[1],P[2],P[3]};
}

// Два столбца нейтральных тонов и шестнадцать оттенков с равным шагом.
// Верхние ряды меняют яркость до чистого пигмента, нижние разбеливают его.
struct Spectrum
{
    static constexpr int Columns=18, Rows=15, Count=Columns*Rows;
    static int RGB(int Index)
    {
        if (Index<0 || Index>=Count) return -1;
        static const auto Table=[]()
        {
            std::array<int,Count> T{};
            for (int I=0;I<Count;++I)
            {
                const int X=I%Columns,Y=I/Columns;
                if (X<2) T[I]=int(std::lround((2*Y+X)*255./(Rows*2-1)))*0x010101;
                else T[I]=Detail::Join({(X-2)/16.,1.-.13*std::max(0,Y-7),1.-.114*std::max(0,7-Y)});
            }
            return T;
        }();
        return Table[Index];
    }

    static int Nearest(int Tint)
    {
        int Index=0,Best=3*255*255+1;
        for (int I=0;I<Count;++I)
        {
            const int ColorRGB=RGB(I);
            if (ColorRGB==Tint) return I;
            int Error=0;
            for (int Shift:{0,8,16})
            {
                const int D=((Tint>>Shift)&255)-((ColorRGB>>Shift)&255);
                Error+=D*D;
            }
            if (Error<Best) { Index=I; Best=Error; }
        }
        return Index;
    }
};

struct Studio
{
    // Общая история кузова и обеих осей в текущем сеансе мастерской.
    // Не пополняем её при наведении, отмене или отказе в оплате.
    std::array<int,8> Recent{-1,-1,-1,-1,-1,-1,-1,-1};
    bool SpectrumOpen=false, DragColor=false;
    bool Active=false, Comparing=false, BodyOnly=false, Fleet=false;
    int Zone=0;
    std::array<Editor,5> Pages{}; // кузов, передние центр/обод, задние центр/обод

    Editor& Page() { return Pages[Zone]; }
    const Editor& Page() const { return Pages[Zone]; }

    // Режим без колёс для отдельной примерки эмали кузова.
    void OpenBody(const Mix& Saved,int RGB)
    {
        const Mix Installed=Saved;
        Close();
        Pages[0].Open(Installed,RGB,{25,61,70});
        Active=BodyOnly=Pages[0].Active;
    }

    bool ApplyBody(Mix& Saved) const
    {
        if (!BodyOnly || !Active || Comparing || Zone!=0 || !Page().Pending() || Page().Comparing ||
            !Page().Draft.Valid() || Page().Original!=Saved) return false;
        Saved=Page().Draft;
        return true;
    }

    void Open(const PosadkaStyle::Catalog& C) { OpenPages(C,nullptr,0); }
    void OpenFleet(const PosadkaStyle::Catalog& C,const Mix& Saved,int RGB)
    {
        OpenPages(C,&Saved,RGB);
    }

private:
    void OpenPages(const PosadkaStyle::Catalog& C,const Mix* Saved,int BodyRGB)
    {
        Close();
        Fleet=Saved!=nullptr;
        const auto Installed=[&](const char* Id,bool Rear=false) -> const PosadkaStyle::Choice*
        {
            const auto* S=C.Find(Id);
            const auto It=C.Installed.find(PosadkaStyle::WheelKey(Id,Rear));
            if (!S || It==C.Installed.end() || It->second<0 || It->second>=int(S->Options.size())) return nullptr;
            return &S->Options[It->second];
        };
        std::array<int,3> Body{15,61,100}; // штатная эмаль, roughness 0,38
        if (Fleet)
        {
            if (C.Editing || C.Comparing || C.Find("color")) { Close(); return; }
            Pages[0].Open(*Saved,BodyRGB,{25,61,70});
            Pages[0].CompactBody=C.CompactBody;
            if (!Pages[0].Active) { Close(); return; }
        }
        else
        {
            const auto* Finish=Installed("finish");
            if (!Finish) return;
            const auto& F=Finish->Finish;
            if (!F.empty())
            {
                if (F.size()!=5) return;
                for (double V:F) if (!(V>=0 && V<=1)) return;
                Body={int(std::lround(F[1]*100)),int(std::lround((.90-F[0])*100/.85)),int(std::lround(F[2]*100))};
            }
        }
        for (int I=Fleet ? 1 : 0;I<5;++I)
        {
            const bool Lip=I==2 || I==4;
            const auto* Swatch=Installed(!I ? "color" : Lip ? "rimLip" : "rimFace",I>=3);
            if (!Swatch || Swatch->Color.size()!=6) { Close(); return; }
            const char* First=Swatch->Color.data();
            unsigned RGB=0;
            const auto Result=std::from_chars(First,First+6,RGB,16);
            if (Result.ec!=std::errc{} || Result.ptr!=First+6) { Close(); return; }
            auto Base=I ? RimBase(Lip) : Body;
            if (Fleet)
            {
                if (!Installed("rims",I>=3)) { Close(); return; }
                if (C.FactoryHubs && !C.Installed.at(PosadkaStyle::WheelKey("rims",I>=3)))
                {
                    const auto P=FactoryRim(Lip,C.FactoryAlloy);
                    Base={int(std::lround(100*P[1])),int(std::lround(100*(.90-P[0])/.85)),0};
                    if (!C.FactoryAlloy && !C.Installed.at(PosadkaStyle::WheelKey(Lip ? "rimLip" : "rimFace",I>=3)))
                        RGB=C.Find(PosadkaNiva::Id) ? PosadkaNiva::RimTint(C.Installed.at(PosadkaNiva::Id)!=0) :
                            C.FactoryTint>=0 ? C.FactoryTint : 0x555555;
                }
            }
            Pages[I].Open(I ? C.WheelLacquer[I-1] : C.Lacquer,int(RGB),Base);
            if (!Pages[I].Active) { Close(); return; }
        }
        Active=true;
    }

public:
    void Close(bool Installed=false)
    {
        auto History=Recent;
        if (Installed && Active && !Comparing)
        {
            for (const auto& E:Pages)
            {
                if (!E.Active || E.Comparing || E.RGB()==E.OriginalRGB() || !E.Draft.Valid()) continue;
                auto It=std::find(History.begin(),History.end(),E.RGB());
                if (It==History.end()) --It;
                std::move_backward(History.begin(),It,It+1);
                History[0]=E.RGB();
            }
        }
        *this=Studio{};
        Recent=History;
    }

    void ToggleSpectrum()
    {
        if (!Active || Comparing) return;
        SpectrumOpen=!SpectrumOpen;
        Page().Drag=-1;
        DragColor=false;
    }

    void Choose(int Cell)
    {
        if (Active && SpectrumOpen && !Comparing) Page().SampleRGB(Spectrum::RGB(Cell));
    }

    void Recall(int I)
    {
        if (Active && SpectrumOpen && !Comparing && I>=0 && I<int(Recent.size())) Page().SampleRGB(Recent[I]);
    }

    void StepColor(int DX,int DY)
    {
        if (!Active || Comparing || !SpectrumOpen || (DX==0)==(DY==0) ||
            DX< -1 || DX>1 || DY< -1 || DY>1) return;
        const int I=Spectrum::Nearest(Page().RGB()),X=I%Spectrum::Columns+DX,Y=I/Spectrum::Columns+DY;
        if (X>=0 && X<Spectrum::Columns && Y>=0 && Y<Spectrum::Rows) Choose(Y*Spectrum::Columns+X);
    }

    void Select(int I)
    {
        if (!Active || BodyOnly || Comparing || I<0 || I>=5 || I==Zone) return;
        const bool Palette=Page().Palette;
        Page().Drag=-1;
        DragColor=false;
        Zone=I;
        auto& E=Page();
        if (E.Palette!=Palette)
        {
            E.Palette=Palette;
            E.Focus=0;
            if (Palette)
                for (int K=0;K<E.ColorCount();++K)
                    if (E.RGB()==E.Swatch(K).RGB) E.Focus=K;
        }
    }

    void Compare(bool Held)
    {
        if (!Active || Held==Comparing) return;
        Comparing=Held;
        DragColor=false;
        for (auto& E:Pages) if (E.Active) { E.Comparing=Held; E.Drag=-1; }
    }

    int Cost() const
    {
        if (!Active || BodyOnly) return 0;
        int Price=Pages[0].Pending() ? 500 : 0;
        for (int I=1;I<=2;++I)
            Price+=Pages[I].Pending() ? 150 : Pages[I+2].Pending() ? 100 : 0;
        return Price;
    }
    bool Pending() const { return BodyOnly ? Active && Pages[0].Pending() : Cost()!=0; }

    bool Matches(const PosadkaStyle::Catalog& C) const
    {
        if (Fleet) return false;
        // Из-за смены образца в каталоге мог измениться и цвет, заданный через -1.
        Studio Current;
        Current.Open(C);
        return MatchesPages(Current);
    }

    bool ApplyFleet(PosadkaStyle::Catalog& C,Mix& Saved,int RGB) const
    {
        if (!Fleet || !Pending()) return false;
        Studio Current;
        Current.OpenFleet(C,Saved,RGB);
        if (!MatchesPages(Current)) return false;
        Saved=Pages[0].Draft;
        C.WheelLacquer=VisibleWheels();
        return true;
    }

    bool MatchesPages(const Studio& Current) const
    {
        if (!Active || BodyOnly || Comparing || Zone<0 || Zone>=5 || !Current.Active || Fleet!=Current.Fleet) return false;
        for (int I=0;I<5;++I)
        {
            const auto& E=Pages[I];
            if (!E.Active || E.Comparing || !E.Draft.Valid() || E.Original!=Current.Pages[I].Original ||
                E.StockMix()!=Current.Pages[I].StockMix()) return false;
        }
        return true;
    }

    std::array<Mix,4> VisibleWheels() const
    {
        std::array<Mix,4> Wheel{};
        for (int I=0;I<4;++I) Wheel[I]=Comparing ? Pages[I+1].Original : Pages[I+1].Draft;
        return Wheel;
    }

    void Apply(PosadkaStyle::Catalog& C) const
    {
        if (!Matches(C)) return;
        C.Lacquer=Pages[0].Draft;
        C.WheelLacquer=VisibleWheels();
    }

    void CopyBody()
    {
        if (Active && !Comparing && Zone>0 && Zone<5) Page().CopyFrom(Pages[0]);
    }

    void CopyAxle()
    {
        if (Active && !Comparing && Zone>0 && Zone<5) Pages[Zone<=2 ? Zone+2 : Zone-2].CopyFrom(Page());
    }
};
}
