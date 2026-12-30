// Проверка меняющейся по ширине грани в системе координат кузова, метры.
#pragma once
#include "PosadkaSoft.h"
#include <algorithm>
#include <array>
#include <functional>

namespace PosadkaPanels
{
// Действует только на время одного Crash. Проекция идёт на исходную
// плоскость удара, до ограничения центра площадки габаритами кузова.
struct HoodFace
{
    using Vec=PosadkaSoft::Vec;
    Vec At,Normal;
    std::function<bool(Vec,double)> Covered;
};

class HoodFootprint
{
    using Vec=PosadkaSoft::Vec;
    struct Site { Vec At; double Depth,T; };
    // Основная выборка — самые глубокие точки с шагом 25 мм.
    // Для узкой стойки сохраняем также края по касательной T в плоскости XZ.
    static constexpr int Limit=24;
    std::array<Site,Limit> Sites;
    int Count=0;
    struct Sections
    {
        std::array<Site,Limit+1> Points{};
        int Used=0;
        void Add(Site P,bool Protect)
        {
            int K=Used;
            while (K>0 && Points[K-1].T>P.T){ Points[K]=Points[K-1]; --K; }
            Points[K]=P;
            if (++Used<int(Points.size())) return;
            // При слиянии удаляем внутреннюю точку, только если две соседние
            // разделяет не более 4 см. На вертикальной грани такой ширины
            // и той же высоты хотя бы один сосед останется внутри стойки.
            // Если подходящей пары нет, отклоняем новую пробу.
            int Drop=K;
            double Cost=Protect ? .04 : 1.e9;
            for (int I=1;I<Used-1;++I)
            {
                const double Span=Points[I+1].T-Points[I-1].T;
                if (Span<Cost || (Span==Cost && Points[I].Depth<Points[Drop].Depth))
                {
                    Cost=Span;
                    Drop=I;
                }
            }
            --Used;
            for (int I=Drop;I<Used;++I) Points[I]=Points[I+1];
        }
    } Extra;
    void Insert(const HoodFace& Face,Vec V,double Depth)
    {
        const Vec P=V+Face.Normal*Depth;
        Site Probe{P,Depth,(P.X-Face.At.X)*Face.Normal.Z-(P.Z-Face.At.Z)*Face.Normal.X};
        int Shallow=0;
        for (int I=0;I<Count;++I)
        {
            if ((Sites[I].At-P).Squared()<.025*.025)
            {
                if (Depth>Sites[I].Depth) std::swap(Sites[I],Probe);
                if (Probe.Depth>=0.) Extra.Add(Probe,false);
                return;
            }
            if (Sites[I].Depth<Sites[Shallow].Depth) Shallow=I;
        }
        if (Count<int(Sites.size())) Sites[Count++]=Probe;
        else
        {
            if (Depth>Sites[Shallow].Depth) std::swap(Sites[Shallow],Probe);
            if (Probe.Depth>=0.) Extra.Add(Probe,false);
        }
    }
public:
    void Consider(const HoodFace& Face,Vec V)
    {
        const double Depth=(Face.At-V).Dot(Face.Normal);
        if (!(Depth>=-.001 && Depth<=.07)) return;
        Insert(Face,V,Depth);
    }
    bool Find(const HoodFace& Face,Vec& Point) const
    {
        Sections Keep;
        for (int I=0;I<Count;++I) if (Sites[I].Depth>=0.) Keep.Add(Sites[I],true);
        // Ближние к месту удара первыми заполняют свободные места.
        // Максимум 24 трассы даже для скользящего контакта.
        // Extra отсортирован по T. Идём от нуля к краям без копии массива.
        int Right=0;
        while (Right<Extra.Used && Extra.Points[Right].T<0.) ++Right;
        int Left=Right-1;
        while (Left>=0 || Right<Extra.Used)
        {
            const bool TakeLeft=Right>=Extra.Used ||
                (Left>=0 && -Extra.Points[Left].T<=Extra.Points[Right].T);
            Keep.Add(Extra.Points[TakeLeft ? Left-- : Right++],true);
        }
        double Best=-1.;
        for (int I=0;I<Keep.Used;++I)
        {
            const auto& S=Keep.Points[I];
            if (S.Depth>Best && Face.Covered(S.At,S.Depth))
            {
                Best=S.Depth;
                Point=S.At;
            }
        }
        return Best>=0.;
    }
};
}
