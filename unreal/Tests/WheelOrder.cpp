// Касса покраски дисков. node tools/test/unreal-style.mjs ./WheelOrder unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaTill.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaShop;
    using PosadkaStyle::Axle;
    using PosadkaLacquer::Mix;
    using Wheels=std::array<Mix,4>;
    PosadkaStickers::Editor Art;
    const auto Factory=PosadkaFixture::Read(Art);
    if (Art.Stamps.empty()) Art.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(Art.Init());
    auto C=Factory;
    PosadkaPerf::Editor Engine;
    PosadkaStance::Editor Ride;
    PosadkaLacquer::Studio Paint;
    Till T;
    T.Budget=T.Wallet.Cash=50000;
    std::string Disk=Encode(T.Budget,T.Wallet,C,Art);
    const auto Original=Disk;
    int Writes=0,Failures=0;
    bool Writable=true;
    const auto Submit=[&](Job Work,bool Confirm=false)
    {
        return T.Submit(Work,Confirm,C,Art,Engine,Ride,[&](const std::string& Bytes)
        {
            if (!Writable) { ++Failures; return false; }
            ++Writes;
            Disk=Bytes;
            return true;
        },&Paint);
    };

    Paint.Open(C);
    assert(Paint.Active && !Paint.Pending());
    for (int I=0; I<5; ++I)
    {
        Paint.Select(I);
        Paint.Page().Sample(8+I);
        Paint.Page().Coat(I);
        assert(Paint.Cost()==(I==0 ? 500 : I==1 ? 650 : 800));
    }
    const auto Body=Paint.Pages[0].Draft;
    auto Expected=Paint.VisibleWheels();
    for (const auto& Zone:Expected) assert(Zone.Tint>=0 && Zone.Surface[0]>=0);
    Paint.Compare(true);
    assert(Paint.VisibleWheels()==Wheels{} && Submit(Job::Enamel)==Result::Invalid);
    Paint.Compare(false);
    T.Wallet.Cash=799;
    assert(Submit(Job::Enamel)==Result::Declined && !T.Dialog.Yes);
    assert(Submit(Job::Enamel,true)==Result::Declined && T.Wallet.Cash==799);
    T.Dismiss();
    T.Wallet.Cash=T.Budget;
    assert(Submit(Job::Enamel)==Result::Review && T.Dialog.Yes);
    // Даже при той же цене старая квитанция не подтверждает другой оттенок.
    Paint.Page().Sample(27);
    assert(Paint.Cost()==800 && Paint.VisibleWheels()!=Expected);
    Expected[3].Tint=PosadkaLacquer::Colors[27].RGB;
    assert(Paint.VisibleWheels()==Expected && Submit(Job::Enamel,true)==Result::Review);
    Writable=false;
    assert(Submit(Job::Enamel,true)==Result::DiskError);
    Writable=true;
    assert(!T.Dialog.Active() && Submit(Job::Enamel,true)==Result::Invalid);
    assert(Failures==1 && Writes==0 && Disk==Original && T.Wallet.Cash==T.Budget);
    assert(C.WheelLacquer==Wheels{} && C.Lacquer.Empty() && Paint.VisibleWheels()==Expected);

    // После каждого заказа открываем записанный профиль в чистом каталоге.
    const auto Install=[&](Job Work,int Price)
    {
        const int Money=T.Wallet.Cash, Prior=Writes;
        if (Price)
        {
            assert(Submit(Work)==Result::Review && T.Dialog.Yes);
            assert(Submit(Work,true)==Result::Installed);
        }
        else assert(Submit(Work)==Result::Installed);
        assert(T.Dialog.Installing() && !C.Editing && !Paint.Active);
        assert(Submit(Work,true)==Result::Invalid);
        T.Dialog.Tick(.5);
        assert(!T.Dialog.Active() && Submit(Work,true)==Result::Invalid);
        assert(Writes==Prior+1 && T.Wallet.Cash==Money-Price);
        assert(C.WheelLacquer==Expected && C.Lacquer==Body);
        auto Saved=Factory;
        auto Layers=Art;
        Account Buyer;
        assert(Restore(Disk,T.Budget,Buyer,Saved,Layers));
        assert(Buyer==T.Wallet && Saved.Installed==C.Installed && Saved.Lacquer==Body);
        assert(Saved.WheelLacquer==Expected && Encode(T.Budget,Buyer,Saved,Layers)==Disk);
    };
    Install(Job::Enamel,800);
    assert(T.Wallet.Cash==49200 && T.Wallet.Owned.empty());
    Paint.Open(C);
    assert(!Paint.Pending() && Submit(Job::Enamel)==Result::Invalid && Writes==1);
    Paint.Close();

    const auto Pick=[&](const char* Id,Axle Target,int Index,int Price)
    {
        C.Target=Target;
        C.Focus(C.SectionOf(Id));
        C.Pick(Index);
        const auto QuoteNow=Style(T.Wallet,C);
        assert(C.Pending() && QuoteNow.Valid && QuoteNow.Cost==Price && C.DraftWheels()==Expected);
    };
    // Покупка одной модели на обе оси, снятие и повторная установка без новой оплаты.
    for (int I : {1,0,1})
    {
        const int Price=T.Wallet.Owned.empty() ? 250 : 0;
        Pick("rims",Axle::Both,I,Price);
        Install(Job::Body,Price);
        assert(C.Installed.at("rims")==I && C.Installed.at("rims.rear")==I);
        assert(T.Wallet.Owned.size()==1 && T.Wallet.Owned.contains({"rims",1}));
    }

    // Основа возвращается к прежнему индексу, обод меняется на графит.
    // Сброс ручного цвета вместе со сменой образца оплачивается один раз.
    Expected[2].Tint=-1;
    Pick("rimFace",Axle::Rear,0,100);
    assert(C.Draft==C.Installed);
    Install(Job::Body,100);
    Expected[3].Tint=-1;
    Pick("rimLip",Axle::Rear,2,100);
    Install(Job::Body,100);
    assert(C.Installed.at("rimLip")==0 && C.Installed.at("rimLip.rear")==2);
    for (const auto& Zone:C.WheelLacquer) assert(Zone.Surface[0]>=0);

    Expected={};
    Pick("kit",Axle::Both,0,300);
    Install(Job::Body,300);
    assert(C.Installed==Factory.Installed && Disk.find("P35GARAGE 5 ")!=Disk.npos);
    assert(Writes==7 && T.Wallet.Cash==48450 && T.Wallet.Owned.size()==1);
    std::cout<<"WheelOrder OK: 800 for five zones, 250 rims, 100+100 rear, 300 reset, "
             <<T.Wallet.Cash<<" rubles left\n";
}
