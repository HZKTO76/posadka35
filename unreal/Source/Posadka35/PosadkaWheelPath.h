// Мастерская. Выбор узла на колесе и действия над диском предшествуют
// карточке. Перемещение между метками не создаёт примерку и не меняет ось.
#pragma once
#include "PosadkaPartCursor.h"

namespace PosadkaRail
{
struct WheelPath
{
    enum class Level { Body, Components, Finish };
    enum class Command { Move, Catalog, Paint };
    // Общая композиция для меток и карточки. Зазор до правой витрины
    // учитывает выступы протектора, до левой стрелки — наклон колеса.
    static constexpr double CardShift=.074;
    Level Page=Level::Body;
    Cursor Pointer{};
    int Item=0;
    static constexpr const char* Keys[2][4]={
        {"rims","tyre","disc","caliper"},
        {"rims","rimFace","rimLip","rimSize"}
    };
    static constexpr const char* Titles[2][4]={
        {"Колёсный диск","Шина","Тормозной диск","Суппорт"},
        {"Сменить диск","Цвет основы","Цвет обода","Размер диска"}
    };
    bool Active() const { return Page!=Level::Body; }
    bool Inner() const { return Page==Level::Finish; }
    const char* Name(int I) const { return Titles[Inner()][I]; }
    int Zone() const { return Inner() && (Item==1 || Item==2) ? 2*Pointer.Axle+Item : 0; }
    void Reset() { *this={}; }

    bool Focus(const PosadkaStyle::Catalog& C,int I)
    {
        if (I<0 || I>3 || !Active()) return false;
        const int Section=C.SectionOf(Keys[Inner()][I]);
        if (Section<0 || (I==Item && Pointer.Section==Section)) return false;
        Item=I;
        Pointer.Section=Section;
        Pointer.FromX=Pointer.X;
        Pointer.FromY=Pointer.Y;
        Pointer.FromAngle=Pointer.Angle;
        Pointer.Elapsed=0;
        Pointer.Selected=-1;
        Pointer.ShowLabel=false;
        return true;
    }
    bool Enter(const PosadkaStyle::Catalog& C,const Cursor& Parent)
    {
        if (!Parent.Active() || Parent.Axle<0 || Parent.Axle>1 || C.Editing) return false;
        for (const auto& Row:Keys) for (const char* Key:Row)
        {
            const auto* Slot=C.Find(Key);
            if (!Slot || Slot->Axles.size()!=2) return false;
        }
        Page=Level::Components;
        Pointer=Parent;
        Pointer.Section=-1;
        return Focus(C,0);
    }
    Command Confirm(const PosadkaStyle::Catalog& C)
    {
        if (!Inner() && Item==0)
        {
            Page=Level::Finish;
            Pointer.Section=-1;
            Focus(C,0);
            return Command::Move;
        }
        return Zone() ? Command::Paint : Command::Catalog;
    }
    void Back(const PosadkaStyle::Catalog& C)
    {
        if (!Inner()) { Reset(); return; }
        Page=Level::Components;
        Pointer.Section=-1;
        Focus(C,0);
    }
    // Возврат из карточки должен привести к выбранной ступице на обоих уровнях.
    void FollowAxle(const PosadkaStyle::Catalog& C,Cursor& Parent,bool Flip)
    {
        if (!C.PinMode || !C.Editing || !C.Current().Wheel() || Parent.Axle<0 ||
            C.Target==PosadkaStyle::Axle::Both) return;
        const int Hub=C.Target==PosadkaStyle::Axle::Rear ? RearRim : FrontRim;
        if (!Parent.Focus(C,Hub,Flip)) return;
        Parent.Started=false;
        if (!Active()) return;
        Pointer=Parent;
        Pointer.Section=C.SectionOf(Keys[Inner()][Item]);
    }
    // У заводского и сменного суппортов разные положения на экране.
    // Учитываем также смещение кнопок при появлении выносок.
    bool Arrow(const PosadkaStyle::Catalog& C,int Key,const std::vector<PosadkaPins::Mark>& Marks)
    {
        if (Key<0 || Key>3 || !Active()) return false;
        if (Marks.size()!=4) return Arrow(C,Key);
        for (int I=0;I<4;++I)
            if (Marks[I].Axle!=Pointer.Axle || Marks[I].Section!=C.SectionOf(Keys[Inner()][I])) return Arrow(C,Key);
        int Next=-1,Wrap=-1;
        double Best=0.,Opposite=0.;
        for (int I=0;I<4;++I)
        {
            const double X=Marks[I].X-Marks[Item].X,Y=Marks[I].Y-Marks[Item].Y;
            const double Forward=(Key<2 ? X : Y)*(Key%2 ? 1. : -1.);
            if (Forward<Opposite) { Opposite=Forward; Wrap=I; }
            if (Forward<=0.) continue;
            // Чем больше отклонение от направления стрелки, тем дальше сосед.
            const double Cost=(X*X+Y*Y)/Forward;
            if (Next<0 || Cost<Best) { Next=I; Best=Cost; }
        }
        if (Next<0) Next=Wrap;
        return Next<0 ? Arrow(C,Key) : Focus(C,Next);
    }
    // При обходе с другого борта экранный порядок зеркальный. Метки
    // остаются на своих деталях и при переходе от переднего колеса к заднему.
    bool Arrow(const PosadkaStyle::Catalog& C,int Key)
    {
        if (Key<0 || Key>3 || !Active()) return false;
        if (Key<2 && (Pointer.Flip!=(Pointer.Axle==1))) Key=1-Key;
        static constexpr int Map[2][4][4]={
            {{3,1,3,2},{0,3,3,2},{3,1,0,0},{1,0,0,2}},
            {{1,2,3,3},{3,0,2,3},{0,3,1,3},{2,1,0,0}}
        };
        return Focus(C,Map[Inner()][Item][Key]);
    }
    bool Over(const PosadkaStyle::Catalog& C,const PosadkaPins::Mark& Mark)
    {
        if (Mark.Axle!=Pointer.Axle) return false;
        for (int I=0;I<4;++I)
            if (C.SectionOf(Keys[Inner()][I])==Mark.Section) return Focus(C,I);
        return false;
    }
    View HubView(const PosadkaStyle::Catalog& C,int A,bool Rim) const
    {
        auto V=C.Find(Rim ? "rims":"tyre")->Axles[A];
        V.T.X+=(C.Lateral(1+2*A,false)+C.Ride.Track(A!=0))*.01;
        if (Pointer.Flip) V.Yaw=-V.Yaw;
        return V;
    }

    View Plan(const PosadkaStyle::Catalog& C) const { return HubView(C,Pointer.Axle,Inner()); }

    View PaintPlan(const PosadkaStyle::Catalog& C,int PaintZone) const
    {
        // Из метки диска палитра открывается поверх того же ракурса.
        // Смена оси переносит камеру вдоль выбранного борта.
        if (Active() && PaintZone>=1 && PaintZone<=4) return HubView(C,PaintZone>=3,true);
        return C.PaintView(PaintZone);
    }

    // Проекция действительного центра ступицы после посадки и проставок.
    // В перелёте ведём один узел. После сближения с колесом раскладываем
    // кнопки в постоянном порядке, чтобы выбор не сдвигал соседние кнопки.
    template<class Transform>
    void Mounted(const PosadkaStyle::Catalog& C,const PosadkaOrbit::Shot& Frame,
                 const PosadkaOrbit::Camera& Rig,double W,double H,double Dt,
                 Transform ToBody,std::vector<PosadkaPins::Mark>& Out)
    {
        Out.clear();
        if (!Active() || W<430 || H<300) return;
        const int A=Pointer.Axle;
        const double Direction=A ? -1.:1.;
        const int Size=C.Diameter(A!=0);
        constexpr double Rim[]={21.7,23.5,18.7,21.1},Rotor[]={16.5,16.5,13.4,16.};
        const int S=std::clamp(Size,0,3);
        const double R=Rim[S],D=Rotor[S];
        const double Brake=C.Lateral(2*A+1,true)-C.Lateral(2*A+1,false);
        // Размеры здесь в сантиметрах исходного меша. Высота ступицы уже в
        // масштабе кузова, а ToBody применяет масштаб колеса ровно один раз.
        // Держим точку посередине боковины, учитывая смещение вверх.
        constexpr double Tread=28.48, TyreZ=3.2;
        const double Sidewall=(R+.2+Tread)*.5;
        const double Rubber=std::sqrt(Sidewall*Sidewall-TyreZ*TyreZ);
        const bool Stock=C.StockBrake(A!=0);
        const PosadkaOrbit::Vec Caliper=Stock ? PosadkaOrbit::Vec{Frame.Eye.Y<0 ? 8.5:-8.5,-3.4,7.2} :
            PosadkaOrbit::Vec{.846*D,Brake-1.45,.29*D};
        const PosadkaOrbit::Vec Offsets[2][4]={
            {{Direction*.77*R,8.4,3.5},{Direction*Rubber,9.2,TyreZ},
             {0,Brake-3.5,Stock ? -10.25 : -.8*D},Caliper},
            {{0,7.4,2.3},{-Direction*.60*R,8.4,3.4},
             {Direction*.91*R,8.3,2.2},{Direction*.96*R,8.4,-.28*R}}
        };
        auto Add=[&](int I)
        {
            const int Section=C.SectionOf(Keys[Inner()][I]);
            const auto P=ToBody(Offsets[Inner()][I]);
            const auto One=PosadkaPins::Project({{Section,A,P,true}},Frame,W,H,Section,A,true);
            if (One.empty()) return;
            auto M=One[0];
            // Парабола ограничивает сверху высоту окружности радиуса Gap.
            // При сближении точек выноска удлиняется без скачка кнопки.
            constexpr double Gap=50.;
            const double Sign=(I==3 && !Inner()) || (I==1 && Inner()) ? -1. : 1.;
            double Y=M.Y;
            for (const auto& Prev:Out)
            {
                const double DX=M.X-Prev.X;
                const double MinY=Gap-DX*DX/(2.*Gap);
                Y+=Sign*std::max(0.,MinY-Sign*(Y-Prev.Y));
            }
            if (Y!=M.Y)
            {
                M.TipX=M.X;
                M.TipY=M.Y;
                M.Y=std::clamp(Y,30.,H-96.);
            }
            Out.push_back(M);
        };
        // Раскладка одинакова до и после появления остальных кнопок.
        for (int I=0;I<4;++I) Add(I);
        if (Rig.Progress()<=.68)
            std::erase_if(Out,[&](const auto& M){ return M.Section!=Pointer.Section; });
        // Переход «диск → шина» занимает примерно 13 кадров при 30 к/с.
        Pointer.Animate(Out,Dt,Rig,.49);
    }

    void Project(const PosadkaStyle::Catalog& C,const PosadkaOrbit::Shot& Frame,
                 const PosadkaOrbit::Camera& Rig,double W,double H,double Dt,
                 PosadkaOrbit::Vec Hub,std::vector<PosadkaPins::Mark>& Out)
    {
        Mounted(C,Frame,Rig,W,H,Dt,[&](PosadkaOrbit::Vec V) {
            V=Hub+V;
            if (Frame.Eye.Y<0) V.Y=-V.Y;
            return V;
        },Out);
    }
};
}
