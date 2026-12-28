// Покраска в кассе. node tools/test/unreal-style.mjs ./EnamelOrder unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaTill.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaShop;
    using PosadkaLacquer::Mix;
    PosadkaStickers::Editor E;
    const auto Factory=PosadkaFixture::Read(E);
    if (E.Stamps.empty()) E.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(E.Init());
    E.Open();
    E.Add(0);
    E.Close(true);
    const auto Decals=E.Installed;
    assert(Decals.size()==1);
    auto C=Factory;
    PosadkaLacquer::Studio Paint;
    PosadkaPerf::Editor Engine;
    PosadkaStance::Editor Ride;
    Till T;
    T.Budget=T.Wallet.Cash=50000;
    std::string Disk=Encode(T.Budget,T.Wallet,C,E);
    int Writes=0, Failures=0;
    bool Writable=true;
    const auto Submit=[&](Job Work,bool Confirm=false)
    {
        return T.Submit(Work,Confirm,C,E,Engine,Ride,[&](const std::string& Data)
        {
            if (!Writable) { ++Failures; return false; }
            ++Writes;
            Disk=Data;
            return true;
        },&Paint);
    };
    const auto FailWrite=[&](Job Work)
    {
        const auto Before=Disk;
        const auto Balance=T.Wallet;
        const auto Installed=C.Installed, Draft=C.Draft;
        const auto Old=C.Lacquer, Next=Paint.Page().Draft;
        const auto History=Paint.Recent;
        const auto Rims=C.WheelLacquer, Preview=Paint.VisibleWheels();
        const int Count=Writes;
        Writable=false;
        assert(Submit(Work,true)==Result::DiskError);
        Writable=true;
        assert(!T.Dialog.Active() && T.Wallet==Balance && Before==Disk && Writes==Count);
        assert(C.Installed==Installed && C.Lacquer==Old && C.Draft==Draft && Paint.Page().Draft==Next);
        assert(Paint.Recent==History && C.WheelLacquer==Rims && Paint.VisibleWheels()==Preview);
        assert(Work==Job::Enamel ? Paint.Pending() : C.Pending());
        assert(Submit(Work,true)==Result::Invalid); // нельзя списать без нового предложения
    };
    const auto Confirm=[&](Job Work,int Price,Mix Expected)
    {
        const int Count=Writes, Cash=T.Wallet.Cash;
        assert(T.Dialog.Yes && Submit(Work,true)==Result::Installed);
        assert(T.Dialog.Installing() && !Paint.Active && !C.Editing && C.Lacquer==Expected);
        assert(Submit(Work,true)==Result::Invalid);
        T.Dialog.Tick(.5);
        assert(!T.Dialog.Active() && Submit(Work,true)==Result::Invalid);
        assert(T.Wallet.Cash==Cash-Price && Writes==Count+1);
        auto Saved=Factory;
        auto Layers=E;
        Layers.Installed.clear();
        Account Buyer;
        assert(Restore(Disk,T.Budget,Buyer,Saved,Layers));
        assert(Buyer==T.Wallet && Saved.Installed==C.Installed && Saved.Lacquer==Expected);
        assert(Saved.WheelLacquer==C.WheelLacquer);
        assert(Layers.Installed==Decals && E.Installed==Decals);
        assert(Encode(T.Budget,Buyer,Saved,Layers)==Disk);
    };
    const auto Pick=[&](const char* Id,int Index,int Price)
    {
        C.Focus(C.SectionOf(Id));
        C.Pick(Index);
        assert(C.Pending() && Style(T.Wallet,C).Cost==Price);
        assert(Submit(Job::Body)==Result::Review);
    };

    assert(Submit(Job::Enamel)==Result::Invalid);
    Paint.Open(C);
    assert(Paint.Active && Submit(Job::Enamel)==Result::Invalid);
    Paint.Page().Sample(8);
    Paint.Page().Coat(1);
    Paint.Compare(true);
    assert(Submit(Job::Enamel)==Result::Invalid && !T.Dialog.Active());
    Paint.Compare(false);
    T.Wallet.Cash=499;
    assert(Submit(Job::Enamel)==Result::Declined && !T.Dialog.Yes);
    assert(Submit(Job::Enamel,true)==Result::Declined && T.Wallet.Cash==499);
    T.Dismiss();
    T.Wallet.Cash=T.Budget;
    assert(Submit(Job::Enamel)==Result::Review);
    T.Dismiss();
    assert(Submit(Job::Enamel,true)==Result::Invalid && Paint.Pending());
    assert(Submit(Job::Enamel)==Result::Review);
    // Цена та же. Изменение только одного канала требует нового подтверждения.
    Paint.Page().Sample(27);
    assert(Submit(Job::Enamel,true)==Result::Review);
    Paint.Page().Set(3,37);
    assert(Submit(Job::Enamel,true)==Result::Review);
    const auto Both=Paint.Page().Draft;
    assert(Both.Tint==PosadkaLacquer::Colors[27].RGB && Both.Surface[0]==37);
    assert(Writes==0 && T.Wallet.Cash==50000 && C.Lacquer.Empty());
    FailWrite(Job::Enamel);
    assert(Submit(Job::Enamel)==Result::Review);
    Confirm(Job::Enamel,500,Both);
    assert(T.Wallet.Owned.empty() && T.Wallet.Cash==49500);

    Pick("fbumper",1,1750);
    Confirm(Job::Body,1750,Both);
    Pick("wrap",1,400);
    Confirm(Job::Body,400,Both);
    assert(C.Installed.at("fbumper")==1 && C.Installed.at("wrap.front")==1);
    assert(T.Wallet.Owned.size()==1 && T.Wallet.Owned.contains({"fbumper",1}));

    // Индексы color/finish всё время были заводскими. Меняются только поля смеси.
    for (const auto* Id : {"color","finish"})
    {
        Pick(Id,0,500);
        assert(C.Draft==C.Installed);
        FailWrite(Job::Body);
        C.Comparing=true;
        assert(Submit(Job::Body)==Result::Invalid && C.VisibleMix()==C.Lacquer);
        C.Comparing=false;
        assert(Submit(Job::Body)==Result::Review);
        Confirm(Job::Body,500,Id==std::string_view("color") ? Mix{-1,Both.Surface} : Mix{});
    }
    assert(Disk.find("P35GARAGE 1 ")!=Disk.npos);

    // Обратная последовательность с ненулевыми индексами обычной палитры.
    Paint.Open(C);
    Paint.Page().Sample(27);
    Paint.Page().Coat(1);
    Paint.Page().Set(3,37);
    assert(Submit(Job::Enamel)==Result::Review);
    Confirm(Job::Enamel,500,Both);
    Pick("finish",1,500);
    Confirm(Job::Body,500,Mix{Both.Tint});
    Pick("color",1,500);
    Confirm(Job::Body,500,{});
    assert(C.Installed.at("color")==1 && C.Installed.at("finish")==1);
    assert(T.Wallet.Cash==44850 && T.Wallet.Owned.size()==1 && Writes==8 && Failures==3);

    // Точный оттенок вне сетки из истории кузова наносим на перламутровую основу
    // переднего диска. На заднем ободе выбираем другой цвет из сетки.
    assert(Paint.Recent[0]==Both.Tint && Paint.Recent[1]==-1);
    Paint.Open(C);
    constexpr int RGB=0x47a6e3;
    Paint.Page().SampleRGB(RGB);
    Paint.Page().Coat(3);
    const auto Body=Paint.Page().Draft;
    assert(Body.Tint==RGB && Body.Surface==PosadkaLacquer::Coats[3].Surface);
    assert(Submit(Job::Enamel)==Result::Review && Paint.Recent[0]==Both.Tint);
    Confirm(Job::Enamel,500,Body);
    const auto Recent=Paint.Recent;
    assert(Recent[0]==RGB && Recent[1]==Both.Tint && Recent[2]==-1);
    const auto Wheels=C.WheelLacquer;
    const auto Balance=T.Wallet;
    const auto Profile=Disk;
    constexpr int Cell=42;
    const int Rear=PosadkaLacquer::Spectrum::RGB(Cell);
    const auto TryRims=[&]()
    {
        Paint.Open(C);
        Paint.ToggleSpectrum();
        Paint.Select(1);
        Paint.Page().Coat(2);
        Paint.Recall(0);
        assert(Paint.Page().RGB()==RGB && Paint.Page().Draft.Surface==PosadkaLacquer::Coats[2].Surface);
        Paint.Select(4);
        Paint.Page().Coat(4);
        Paint.Choose(Cell);
        assert(Paint.Page().RGB()==Rear && Paint.Page().Draft.Surface==PosadkaLacquer::Coats[4].Surface);
        assert(Paint.Pages[0].Draft==Body && Paint.Cost()==250 && Paint.Recent==Recent);
    };
    const auto Unpaid=[&]()
    {
        assert(C.Lacquer==Body && C.WheelLacquer==Wheels && Paint.Recent==Recent);
        assert(Disk==Profile && T.Wallet==Balance && Writes==9);
    };
    TryRims();
    Paint.Compare(true);
    assert(Submit(Job::Enamel)==Result::Invalid && Paint.VisibleWheels()==Wheels);
    Unpaid();
    Paint.Compare(false);
    assert(Submit(Job::Enamel)==Result::Review);
    T.Dismiss();
    Paint.Close();
    Unpaid();
    TryRims();
    T.Wallet.Cash=249;
    assert(Submit(Job::Enamel)==Result::Declined && Submit(Job::Enamel,true)==Result::Declined);
    assert(T.Wallet.Cash==249 && Paint.Active && Paint.Pending());
    T.Dismiss();
    T.Wallet.Cash=Balance.Cash;
    Unpaid();
    assert(Submit(Job::Enamel)==Result::Review);
    FailWrite(Job::Enamel);
    Unpaid();
    const auto Draft=Paint.VisibleWheels();
    assert(Submit(Job::Enamel)==Result::Review);
    Confirm(Job::Enamel,250,Body);
    assert(C.WheelLacquer==Draft && Draft[0].Tint==RGB && Draft[3].Tint==Rear);
    assert(Draft[1]==Wheels[1] && Draft[2]==Wheels[2]);
    assert(Paint.Recent[0]==Rear && Paint.Recent[1]==RGB && Paint.Recent[2]==Both.Tint && Paint.Recent[3]==-1);
    assert(T.Wallet.Cash==44100 && Writes==10 && Failures==4);
    std::cout<<"Enamel orders OK: "<<Writes<<" purchases, "<<Failures<<" failed writes, "
             <<T.Wallet.Cash<<" rubles left\n";
}
