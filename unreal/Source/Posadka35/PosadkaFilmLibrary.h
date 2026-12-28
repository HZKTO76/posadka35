// В гараже у каждого кузова своя оклейка. Общие только каталог и одна
// текстура активной машины. Менять комплект можно до подтверждения.
#pragma once

#include "PosadkaLineup.h"
#include "PosadkaStickers.h"
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace PosadkaFilms
{
using Layers=std::vector<PosadkaInk::Layer>;
using Editor=PosadkaStickers::Editor;
struct Collection
{
    int Model;
    std::string Name;
    Layers Items;
};

// Шаг между внутренними кромками шин и середина колёсной базы, см.
// У семи исходных шасси в world.json середина смещена вперёд на 6 см.
struct SideSpan
{
    double Middle,Clearance,Height;
    static constexpr SideSpan For(int Id)
    {
        const bool Custom=PosadkaLineup::CustomHubs(Id);
        const auto& Spec=PosadkaLineup::Cars[Id].Spec;
        const double Centre=Custom ? .5*(PosadkaLineup::Hub(0,Id).X+PosadkaLineup::Hub(2,Id).X) : 6.;
        const double Radius=28.08*PosadkaLineup::WheelScale(Id);
        return {Centre,100.*Spec.Base-2.*Radius,Radius};
    }
};

// В атласе координаты центра нормированы, размеры рисунка заданы в метрах.
// Масштабируем всю группу относительно одной точки. Иначе текст смещается
// относительно подложки, особенно при переносе на короткий кузов M150.
inline void Fit(Layers& Items,int From,int To)
{
    if (From==To) return;
    const auto A=PosadkaLineup::Layout(From).Parked;
    const auto B=PosadkaLineup::Layout(To).Parked;
    const double Width=B.Y/A.Y;
    // Линейный масштаб по площади горизонтальной проекции. При возврате
    // к исходной машине множители взаимно обратны, даже если пропорции разные.
    const double Roof=std::sqrt(Width*B.X/A.X);
    const auto Src=SideSpan::For(From), Dst=SideSpan::For(To);
    const double Span=Dst.Clearance/Src.Clearance;
    for (auto& L:Items)
    {
        const bool End=L.Zone==2 || L.Zone==4;
        const bool Top=L.Zone==5;
        const double Scale=End ? Width : Top ? Roof : Span;
        const bool Side=!End && !Top;
        // Зона 6 хранится в координатах левого борта, как и зона 3.
        const double Offset=Side ? (Dst.Middle-Src.Middle*Scale)*(L.Zone==1 ? 1. : -1.)/220. : 0.;
        const double Pivot=Top ? 0. : End ? -.29 : (Src.Height+30.-80.)/70.;
        const double Lift=Side ? (Dst.Height-Src.Height)/70. : 0.;
        L.X=std::clamp(L.X*Scale+Offset,-1.,1.);
        L.Y=std::clamp(Pivot+(L.Y-Pivot)*Scale+Lift,-1.,1.);
        L.W=std::clamp(L.W*Scale,.01,8.);
        L.H=std::clamp(L.H*Scale,.01,8.);
    }
}

struct Library
{
    // Коллекция текущей машины находится в Editor::Installed, остальные
    // лежат здесь, включая временные изменения при ошибке записи на диск.
    std::array<Layers,PosadkaLineup::Count> Saved;
    std::array<bool,PosadkaLineup::Count> Valid{};
    std::array<bool,PosadkaLineup::Count> Writable{};
    std::vector<Collection> Examples;
    int Model=0;

    bool Active() const { return Index>=0; }
    int Current() const { return Index; }
    bool Compared=false, AutoFit=true;
    int Face=1;
    bool Available() const { return Count()>0; }
    int Count() const
    {
        int N=int(Examples.size());
        for (const auto& Set:Saved) if (!Set.empty()) ++N;
        return N;
    }
    bool Fits() const { return Active() && !Preview.empty(); }
    int Added() const { return int(Incoming.size()); }
    const std::string& Name() const { return Title; }
    const Layers& Visible(const Editor& E) const
    {
        if (!Active()) return E.Visible();
        return Compared || !Fits() ? E.Draft.Layers : Preview;
    }

    void Close()
    {
        Index=-1;
        Compared=false;
        Incoming.clear();
        Preview.clear();
    }
    void Switch(int Next,Editor& E)
    {
        Close();
        E.Close(false);
        if (Next==Model) return;
        Saved[Model].swap(E.Installed);
        Model=Next;
        E.Installed.swap(Saved[Model]);
    }

    bool Open(Editor& E)
    {
        if (Active() || !Available() || !E.Active || E.Comparing || E.Previewing()) return false;
        E.Dragging=false;
        AutoFit=true;
        Face=E.Face;
        Index=0;
        Show(E,0);
        return true;
    }
    void Show(const Editor& E,int Delta)
    {
        if (!Active()) return;
        const int N=Count();
        Index=((Index+Delta)%N+N)%N;
        int I=Index;
        int From=-1;
        // Работы владельца идут первыми. Из исходного профиля копируем
        // только слои без эмали, обвеса, деталей и параметров подвески.
        for (int K=0;K<PosadkaLineup::Count;++K)
        {
            if (Saved[K].empty()) continue;
            if (I>0) { --I; continue; }
            From=K;
            constexpr const char* Base[]={"ТАЗ «Сарай»","ТАЗ «Классик»","ТАЗ «Клин»"};
            const char* Name=PosadkaLineup::Cars[K].Name;
            Title=K<3 && !*Name ? Base[K] : Name;
            Incoming=Saved[K];
            break;
        }
        if (From<0)
        {
            const auto& Demo=Examples[I];
            From=Demo.Model;
            Title=Demo.Name;
            Incoming=Demo.Items;
        }
        if (AutoFit) Fit(Incoming,From,Model);
        Preview.clear();
        if (E.Draft.Layers.size()+Incoming.size()>Editor::Limit) return;
        Preview=E.Draft.Layers;
        Preview.insert(Preview.end(),Incoming.begin(),Incoming.end());
    }
    bool Add(Editor& E)
    {
        if (Compared || !Fits() || !E.Append(Incoming)) return false;
        Close();
        return true;
    }
private:
    int Index=-1;
    std::string Title;
    Layers Incoming, Preview;
};
}
