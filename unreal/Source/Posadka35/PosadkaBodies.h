// Независимые вмятины и пластическая деформация балок на время сессии.
// Только выбранная машина использует поле смещений для рендера и подвески.
#pragma once
#include "PosadkaLineup.h"
#include "PosadkaSoft.h"
#include "PosadkaPanels.h"
#include "PosadkaBodyField.h"
#include <array>
#include <cstdint>
#include <span>

namespace PosadkaDamage
{
struct WheelDamage
{
    Point Shift;
    double Toe;
};

inline WheelDamage AtStrut(const Field& Grid,int Corner,Point Strut)
{
    const auto D=Grid.At(Strut);
    return {{std::clamp(.77*D.X,-24.,24.),std::clamp(.67*D.Y,-11.,11.),std::clamp(.14*D.Z,-1.,3.)},
            std::clamp(.009*D.X*(Corner%2 ? 1. : -1.),-.24,.24)};
}

class Bodies
{
    struct Slot
    {
        PosadkaSoft::Body Shell;
        PosadkaPanels::Rack Pieces;
        bool Dented=false;
    };
    std::array<Slot,PosadkaLineup::Count> Cars;
    int Model=0;

    unsigned LastSupport=0;

public:
    Field Grid;
    static constexpr int Size=int(PosadkaDrive::Fleet.size());
    static constexpr int Bytes=16+16*Field::Count+32*8363;
    static constexpr const char* File(int I) { return I ? PosadkaDrive::Fleet[I].Type : "saray"; }

    bool Load(int I,std::span<const std::uint8_t> Data)
    {
        if (I<0 || I>=Size || Data.size()!=Bytes || !Cars[I].Shell.Rest().empty()) return false;
        // Ошибка комплектации архива тоже опасна. Все P35S имеют одну длину.
        if (!Cars[I].Shell.Load(Data,PosadkaDrive::Fleet[I].Kg)) return false;
        if (I==PosadkaLineup::Kalina) FitShell(Cars[I].Shell,I);
        return true;
    }
    static void FitShell(PosadkaSoft::Body& Shell,int Version)
    {
        if (Version==PosadkaLineup::Kalina)
        {
            // Сечения 1118 от заднего бампера через полку крышки и стекло
            // до кромки капота. Высота и полуширина заданы у верхнего ряда.
            struct Section { double Along,Height,Half; };
            constexpr Section Sedan[]={
                {-2.020,.675,.632},{-1.902,1.015,.658},{-1.805,1.056,.687},
                {-1.695,1.079,.690},{-1.605,1.090,.681},{-1.5085,1.0816,.673},
                {-1.190,1.346,.588},{-.633,1.492,.561},{-.300,1.500,.551},
                { .213,1.477,.571},{ .637,1.275,.646},{ .994,.9695,.707},
                {1.170,.976,.713},{1.280,.953,.699},{1.415,.920,.699},
                {1.550,.879,.675},{1.680,.831,.661},{1.810,.771,.615},
                {1.920,.704,.548},{2.020,.611,.475}};
            static_assert(std::size(Sedan)==Field::NZ);
            if (Shell.Rest().size()!=Field::Count) return;
            // Refit меняет узлы на месте. Сохраняем исходные края сечений
            // granit.soft, чтобы растянуть каждый ряд от неподвижного пола.
            PosadkaSoft::Vec Edge[Field::NZ];
            for (int K=0;K<Field::NZ;++K)
                Edge[K]=Shell.Rest()[(K+1)*Field::NX*Field::NY-1];
            Shell.Refit(PosadkaLineup::Cars[Version].Spec.Kg,[&](PosadkaSoft::Vec P)
            {
                int K=0;
                while (K+1<Field::NZ && P.Z>Edge[K].Z) ++K;
                const auto& S=Sedan[K];
                const double H=(P.Y-.14)/(Edge[K].Y-.14);
                const double T=std::clamp((H-.55)/.45,0.,1.);
                P.X*=std::lerp(.838/.88,S.Half/Edge[K].X,T);
                P.Y=std::lerp(.14,S.Height,H);
                P.Z=S.Along;
                return P;
            });
            return;
        }
        Shell.Refit(PosadkaLineup::Cars[Version].Spec.Kg,[Version](PosadkaSoft::Vec P)
        {
            if (PosadkaLineup::Offroad(Version))
            {
                P.Z*=1.87/2.06;
                if (Version==9) P.Z+=.25*std::clamp(P.Z/.48,-1.,1.);
                P.X*=1.68/1.62;
                P.Y=.09+P.Y*1.07;
            }
            if (Version==PosadkaLineup::Twelve || Version==PosadkaLineup::Eleven)
            {
                // Сечения partner.soft вдоль оси Z в метрах. Передок общий.
                // У 2111 заднее стекло круче, крыша доходит до петель
                // пятой двери. Пол остаётся на месте, рейлинги выше каркаса.
                struct Station { double From,To,Lift,WagonTo=To,WagonLift=Lift; };
                constexpr Station Rows[]={
                    {-2.22,    -2.035,  -.030, -2.15,    -.233},
                    {-2.068,   -1.94,   -.018, -2.083,   -.126},
                    {-1.916,   -1.81,    .036, -2.0155,  -.011},
                    {-1.764,   -1.68,    .128, -1.873,    .172},
                    {-1.612,   -1.55,    .219, -1.71,     .368},
                    {-1.46,    -1.41,    .312, -1.47,     .374},
                    {-1.046667,-1.18,    .094, -1.186,    .089},
                    {-.633333, -.633333,-.031, -.633333, -.032},
                    {-.22,     -.22,    -.015, -.22,     -.030},
                    {.193333,.193333,-.086},{.606667,.606667,-.073},{1.02,1.002,-.008},
                    {1.305,1.306,0.},{1.812,1.766,0.},{2.24,2.135,-.045}};
                std::size_t I=1;
                while (I+1<std::size(Rows) && P.Z>Rows[I].From) ++I;
                const auto A=Rows[I-1],B=Rows[I];
                const double T=std::clamp((P.Z-A.From)/(B.From-A.From),0.,1.);
                const bool Wagon=Version==PosadkaLineup::Eleven;
                P.Z=Wagon ? std::lerp(A.WagonTo,B.WagonTo,T) : std::lerp(A.To,B.To,T);
                const double Lift=Wagon ? std::lerp(A.WagonLift,B.WagonLift,T) : std::lerp(A.Lift,B.Lift,T);
                P.Y+=Lift*std::clamp((P.Y-.14)/.86,0.,1.);
                const double Glass=std::clamp((P.Y-.90)/.48,0.,1.);
                const double Rear=std::clamp((-P.Z-1.18)/.23,0.,1.);
                P.X*=.84/.87*(1.-Glass*(.14+.14*Rear));
            }
            if (Version==PosadkaLineup::Matiz)
            {
                // Смещение осей и укороченные свесы M150. Положительная
                // производная сохраняет порядок поперечных сечений балки.
                const double X=P.Z;
                P.Z=X>1.29 ? 1.0575+(X-1.29)*.972 : X< -1.17 ? -1.2875+(X+1.17)*.554 :
                    std::lerp(-1.2875,1.0575,(X+1.17)/2.46);
                P.X*=1.495/1.65; P.Y*=1.485/1.39;
            }
            if (Version==PosadkaLineup::Tico || Version==PosadkaLineup::Lanos)
            {
                // Между осями сохраняем привязку стоек подвески. Свесы
                // сжимаются отдельно, чтобы узлы заканчивались у бамперов.
                const int Source=PosadkaLineup::Cars[Version].Source;
                const double Front=Source==2 ? 1.29 : 1.295,Rear=Source==2 ? -1.17 : -1.175;
                const double Nose=PosadkaLineup::Hub(0,Version).X*.01;
                const double Tail=PosadkaLineup::Hub(2,Version).X*.01;
                const auto From=PosadkaFleet::Cabin(Source).Parked;
                const auto To=PosadkaLineup::Layout(Version).Parked;
                const double X=P.Z;
                P.Z=X>Front ? Nose+(X-Front)*(.01*To.X-Nose)/(.01*From.X-Front) :
                    X<Rear ? Tail+(X-Rear)*(.01*To.X+Tail)/(.01*From.X+Rear) :
                    std::lerp(Tail,Nose,(X-Rear)/(Front-Rear));
                P.X*=Source==2 ? 1.4/1.65 : 1.678/1.66;
                P.Y*=Source==2 ? 1.395/1.39 : 1.432/1.40;
            }
            if (Version==19) P.Y-=.03;
            return P;
        });
    }

    PosadkaSoft::Body& Shell() { return Cars[Model].Shell; }
    PosadkaPanels::Rack& Panels() { return Cars[Model].Pieces; }
    // Копирующий код вызывает Reset у копии. Исходная машина может быть помята.
    const PosadkaSoft::Body& Source(int I) const { return Cars[I].Shell; }
    bool Damaged() const { return Cars[Model].Dented; }
    bool Select(int I,int Version=-1)
    {
        if (I<0 || I>=Size || Cars[I].Shell.Rest().size()!=Field::Count) return false;
        if (Version<0) Version=I;
        if (Version>=PosadkaLineup::Count || PosadkaLineup::Cars[Version].Base!=I) return false;
        if (Version!=I && Cars[Version].Shell.Rest().empty())
        {
            Cars[Version].Shell=Cars[I].Shell;
            FitShell(Cars[Version].Shell,Version);
        }
        Model=Version;
        LastSupport=0;
        if(!Grid.Init(Shell().Rest())) return false;
        Grid.CopyScratches(Panels().Wear);
        return Grid.Update(Shell().Positions());
    }
    bool Refresh()
    {
        Grid.CopyScratches(Panels().Wear);
        if (!Grid.Update(Shell().Positions())) return false;
        Cars[Model].Dented=true;
        return true;
    }
    bool SupportMoved() const { return LastSupport!=Cars[Model].Pieces.SupportRevision(); }
    const Field& CommitFoundation(Field& Buffer)
    {
        LastSupport=Cars[Model].Pieces.SupportRevision();
        return Panels().Foundation(Grid,Buffer);
    }
    void Repair()
    {
        Shell().Reset();
        Panels().Reset();
        LastSupport=0;
        Grid.ClearScratches();
        Cars[Model].Dented=false;
        Grid.Update(Shell().Rest());
    }
    WheelDamage AtStrut(int Corner,Point Strut) const
    {
        if (!Damaged()) return {};
        return PosadkaDamage::AtStrut(Grid,Corner,Strut);
    }
};
}
