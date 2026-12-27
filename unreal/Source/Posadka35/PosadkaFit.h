// Реальные сечения шин, обвеса и арок из P35M. Оси и сантиметры UE.
// Профили строит tools/unreal/stance.mjs. Расчёт не зависит от редактора.
#pragma once

#include "PosadkaStance.h"
#include "PosadkaStyle.h"
#include <bit>
#include <cstdint>
#include <span>

namespace PosadkaStance
{
struct Result
{
    double Drop=0;
    std::array<double,4> Lift{};
    double MaxDrop=0;
};

struct Fit
{
    // Взаимное смещение ступицы и смятой кромки крыла. Высота ступицы
    // на дороге учитывается отдельно вместе со сжатием стойки.
    struct Offset
    {
        double X=0, Y=0, Z=0, Toe=0;
        bool operator==(const Offset&) const = default;
    };
    std::array<Offset,4> Bent{};
private:
    static constexpr int Along=641, Across=224, Maps=18;
    struct Point { double X,Z; };
    struct Hub { double X,Y,Z; };
    std::array<Hub,4> Wheels{};
    using Profile=std::vector<Point>;
    std::map<std::string,Profile> Profiles;
    // Высота в десятых долях миллиметра. Ось X отсчитана от центра ступицы.
    using Arch=std::vector<std::uint16_t>;
    std::array<Arch,Maps> Arches;
    struct Memo
    {
        PosadkaStyle::Build Parts;
        Setup Stance;
        std::array<Offset,4> Bent{};
        double Left=0, Right=0;
        Result Last;
    };
    mutable Memo Cache;

    struct Reader
    {
        std::span<const std::uint8_t> Bytes;
        std::size_t At=0;
        unsigned Byte() { return At<Bytes.size() ? Bytes[At++] : 0; }
        unsigned Short() { const auto A=Byte(); return A+(Byte()<<8); }
        std::uint32_t Word() { const auto A=Short(); return A+(Short()<<16); }
        double Float() { return std::bit_cast<float>(Word()); }
    };

    static double Ceiling(const Arch& Table,double Long,double Out)
    {
        const double U=std::clamp(Long*10+320,0.,Along-1.001);
        const double V=std::clamp((Out-78)*10,0.,Across-1.001);
        const int X=int(U), Y=int(V), I=X*Across+Y;
        const double A=Table[I]+(Table[I+1]-Table[I])*(V-Y);
        const double B=Table[I+Across]+(Table[I+Across+1]-Table[I+Across])*(V-Y);
        return (A+(B-A)*(U-X))*.01;
    }

    // Верхняя половина вращающейся оболочки, независимо от фазы рисунка протектора.
    static const std::array<Point,129>& Ring()
    {
        static const auto Samples=[] {
            std::array<Point,129> Arc;
            for (int J=0; J<=128; ++J)
            {
                const double A=PosadkaOrbit::Pi*J/128;
                Arc[J]={std::cos(A),std::sin(A)};
            }
            return Arc;
        }();
        return Samples;
    }

    double Limit(const Arch& Table,const Profile& Rows,Hub W,double Angle,double Tilt,
                 double Pitch,double Lift,double Shift=0.) const
    {
        const double C=std::cos(Pitch), S=std::sin(Pitch);
        const double Ct=std::cos(Tilt), St=std::sin(Tilt);
        const double Cy=std::cos(Angle), Sy=std::sin(Angle);
        const double Margin=std::min(1.,std::abs(Angle)*4)*.35;
        const double SideGap=Margin+.4*St;
        double Drop=100;
        for (auto [D,R]:Rows)
        {
            if (W.Y+D*Ct*Cy+std::abs(Sy)*R+SideGap<78) continue;
            for (auto [A,B]:Ring())
            {
                const double Long=A*R, Up=B*R, Lateral=D*Ct-Up*St;
                const double Y=W.Y+Lateral*Cy+Long*Sy+SideGap;
                if (Y<78) continue;
                const double X=W.X+Shift+Long*Cy-Lateral*Sy;
                // Ищем X до поворота кузова вокруг Z=28.08 с уточнением по высоте губы.
                double H=Ceiling(Table,(X+S*(54-W.Z))/C-W.X,Y);
                if (S) H=Ceiling(Table,(X+S*(H-W.Z))/C-W.X,Y);
                Drop=std::min(Drop,(H-W.Z+X*S)/C-Lift-(D*St+Up*Ct)-.25-Margin);
            }
        }
        return Drop;
    }

public:
    // Только на время расчёта. Следующая загрузка профилей меняет память.
    auto WheelProfile(const std::string& Name) const
    {
        const auto It=Profiles.find(Name);
        return It==Profiles.end() ? std::span<const Point>{} : std::span<const Point>{It->second};
    }

    bool Load(std::span<const std::uint8_t> Data)
    {
        if (Data.size()<64 || Data.size()>8*1024*1024) return false;
        Reader In{Data};
        if (In.Word()!=0x46353350u || In.Word()!=1) return false;
        const auto Count=In.Word();
        if (Count<32 || Count>2048 || In.Word()!=Maps) return false;
        Fit F;
        for (int I=0; I<4; ++I)
        {
            auto& W=F.Wheels[I];
            W={In.Float(),In.Float(),In.Float()};
            if (!(std::abs(W.X-(I<2?127.5:-115.5))<1 && std::abs(W.Y-(I%2?70:-70))<1 &&
                std::abs(W.Z-28.08)<.1)) return false;
        }
        for (unsigned I=0; I<Count; ++I)
        {
            const auto Len=In.Byte();
            if (!Len || Len>99 || In.At+Len+2>Data.size()) return false;
            const std::string Name(reinterpret_cast<const char*>(Data.data()+In.At),Len);
            In.At+=Len;
            const auto N=In.Short();
            if (!N || N>256 || In.At+N*8>Data.size()) return false;
            Profile P(N);
            for (auto& V:P)
            {
                V={In.Float(),In.Float()};
                if (!(std::abs(V.X)<300 && V.Z>=0 && V.Z<240)) return false;
            }
            if (!F.Profiles.emplace(Name,std::move(P)).second) return false;
        }
        for (auto& Table:F.Arches)
        {
            Table.resize(Along*Across);
            // Разности соседних сечений. 1…127 — длина серии нулей,
            // 128 — длинное приращение, 129…255 — шаг -63…63 мм.
            int Previous[Across]{};
            unsigned Zeros=0;
            for (int X=0; X<Along; ++X)
            {
                auto* Row=Table.data()+X*Across;
                int Delta=0;
                for (int Y=0; Y<Across; ++Y)
                {
                    if (Zeros) --Zeros;
                    else
                    {
                        const unsigned Code=In.Byte();
                        if (!Code || (Code==128 && In.At+2>Data.size())) return false;
                        if (Code<128) Zeros=Code-1;
                        else Delta+=Code==128 ? int(In.Short())-2048 : int(Code)-192;
                    }
                    Previous[Y]+=Delta;
                    if (Previous[Y]<0 || (Previous[Y]>620 && Previous[Y]!=825)) return false;
                    Row[Y]=std::uint16_t(1750+10*Previous[Y]);
                }
                // При приближении к листу ограничиваем ход подвески до касания.
                for (int I=Across-2; I>=0; --I)
                    Row[I]=std::uint16_t(std::min<int>(Row[I],Row[I+1]+31));
            }
            if (Zeros) return false;
        }
        if (In.At!=Data.size()) return false;
        *this=std::move(F);
        return true;
    }

    Result Solve(const Setup& S,const PosadkaStyle::Catalog& C,double Left,double Right) const
    {
        if (Profiles.empty() || !S.Valid() || !(std::abs(Left)<1.6 && std::abs(Right)<1.6)) return {};
        const auto& Parts=C.Visible();
        if (S==Cache.Stance && Left==Cache.Left && Right==Cache.Right && Cache.Parts==Parts && Cache.Bent==Bent)
            return Cache.Last;
        const auto* Tyre=C.Find("tyre");
        const auto* Rim=C.Find("rims");
        if (!Tyre || !Rim || Parts.empty()) return {};
        Result R;
        const double Pitch=S.Pitch(), Sine=std::sin(Pitch), Cosine=std::cos(Pitch);
        R.MaxDrop=100;
        const auto Floor=[&](const std::string& Name)
        {
            if (Name.empty()) return;
            const auto It=Profiles.find(Name);
            if (It==Profiles.end()) { R.MaxDrop=0; return; }
            for (auto [X,Z]:It->second)
                R.MaxDrop=std::min(R.MaxDrop,Wheels[0].Z+X*Sine+(Z-Wheels[0].Z)*Cosine-.2);
        };
        Floor(C.Base);
        for (const auto& Slot:C.Slots)
        {
            if (Slot.Wheel() || Slot.Id=="kit" || C.Cosmetic(Slot.Id)) continue;
            Floor(PosadkaStyle::FittedMesh(Slot.Options[Parts.at(Slot.Id)],Parts));
        }
        for (int I=0; I<4; ++I)
        {
            const bool Rear=I>=2;
            const int Side=I%2 ? 1 : -1;
            const double Tilt=S.Camber(Rear);
            const double Angle=Side*(I==0 ? Left : I==1 ? Right : 0);
            auto W=Wheels[I];
            W.Y=Side*(W.Y+C.Lateral(I,false))+S.Track(Rear);
            const auto Rubber=Profiles.find(C.WheelMesh(*Tyre,I));
            const auto Alloy=Profiles.find(C.WheelMesh(*Rim,I));
            if (Rubber==Profiles.end() || Alloy==Profiles.end()) return {};
            double Support=0;
            for (auto [D,Radius]:Rubber->second)
                Support=std::max(Support,Radius*std::cos(Tilt)-D*std::sin(Tilt));
            // Как в seatTyre, в пятне контакта резина обжата на 4 мм.
            R.Lift[I]=Support-.4-W.Z;
            if (std::abs(R.Lift[I])<.0001) R.Lift[I]=0;
            const int Map=Rear ? 6+Parts.at("rfender") : (Parts.at("fbumper")==7 ? 12 : 0)+Parts.at("ffender");
            if (Map<0 || Map>=Maps) return {};
            const auto& D=Bent[I];
            for (const auto* Shape:{&Rubber->second,&Alloy->second})
            {
                double Cap=Limit(Arches[Map],*Shape,W,Angle,Tilt,Pitch,R.Lift[I]);
                if (D!=Offset{})
                {
                    Hub Moved=W;
                    Moved.Y+=Side*D.Y;
                    const double BentCap=Limit(Arches[Map],*Shape,Moved,Angle+Side*D.Toe,
                                               Tilt,Pitch,R.Lift[I]+D.Z,D.X);
                    // Пневма компенсирует небольшое смещение после удара. Сильно
                    // смятое крыло не может вытолкнуть кузов выше хода стойки.
                    Cap=std::min(Cap,std::max(std::max(0.,std::min(12.,Cap)-3.),BentCap));
                }
                R.MaxDrop=std::min(R.MaxDrop,Cap);
            }
        }
        R.Drop=std::min(S.Drop(),R.MaxDrop);
        if (Cache.Parts!=Parts) Cache.Parts=Parts;
        Cache.Stance=S;
        Cache.Bent=Bent;
        Cache.Left=Left;
        Cache.Right=Right;
        Cache.Last=R;
        return R;
    }
};
}
