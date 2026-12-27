// Сценарии кассы от примерки до записи профиля. Тест исполняется без движка.
#include "../Source/Posadka35/PosadkaTill.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaShop;
    PosadkaStickers::Editor E;
    auto C=PosadkaFixture::Read(E);
    assert(E.Init());
    PosadkaPerf::Editor MotorEdit;
    PosadkaStance::Editor Ride;
    Till T;
    T.Budget=T.Wallet.Cash=50000;
    std::string Disk;
    int Writes=0;
    bool Permit=true;
    const auto Submit=[&](Job J,bool Confirm=false)
    {
        return T.Submit(J,Confirm,C,E,MotorEdit,Ride,[&](const std::string& Bytes){
            if (!Permit) return false;
            ++Writes;
            Disk=Bytes;
            return true;
        });
    };
    const auto Verify=[&]{
        assert(T.Dialog.Installing());
        T.Dialog.Tick(.479);
        assert(T.Dialog.Active());
        T.Dialog.Tick(.001);
        assert(!T.Dialog.Active());
        Account Restored;
        auto Catalog=C;
        auto Layers=E;
        assert(Restore(Disk,T.Budget,Restored,Catalog,Layers));
        assert(Restored==T.Wallet && Catalog.Installed==C.Installed &&
               Catalog.Performance==C.Performance && Catalog.Ride==C.Ride && Layers.Installed==E.Installed);
    };
    const auto Pick=[&](const char* Id,int N){ C.Focus(C.SectionOf(Id)); C.Pick(N); };
    Pick("hood",1);
    assert(Submit(Job::Body)==Result::Review && T.Dialog.Yes && Writes==0);
    T.Dismiss();
    assert(C.Pending() && !T.Dialog.Active() && T.Wallet.Owned.empty());
    assert(Submit(Job::Body,true)==Result::Invalid);
    assert(Submit(Job::Body)==Result::Review);
    // Стоимость, деньги и выбранная деталь сверяются повторно перед оплатой.
    C.Pick(2);
    assert(Submit(Job::Body,true)==Result::Review);
    T.Wallet.Cash-=50;
    assert(Submit(Job::Body,true)==Result::Review && Writes==0);
    Permit=false;
    assert(Submit(Job::Body,true)==Result::DiskError);
    assert(Disk.empty() && C.Pending() && C.Installed.at("hood")==0 && T.Wallet.Owned.empty());
    Permit=true;
    C.Pick(1);
    assert(Submit(Job::Body)==Result::Review);
    assert(Submit(Job::Body,true)==Result::Installed && Writes==1);
    assert(T.Wallet.Cash==46200 && C.Installed.at("hood")==1 && !C.Editing);
    assert(Submit(Job::Body,true)==Result::Invalid && Writes==1);
    Verify();
    for (int I:{0,1})
    {
        Pick("hood",I);
        assert(Submit(Job::Body)==Result::Installed && T.Wallet.Cash==46200);
        Verify();
    }
    Pick("kit",1);
    assert(Submit(Job::Body)==Result::Review);
    assert(Submit(Job::Body,true)==Result::Installed && T.Wallet.Cash==33700);
    Verify();
    const int Bal=T.Wallet.Cash;
    Pick("kit",0);
    assert(Submit(Job::Body)==Result::Installed);
    Verify();
    Pick("ffender",2);
    assert(Submit(Job::Body)==Result::Installed && T.Wallet.Cash==Bal);
    Verify();
    MotorEdit.Open(C);
    MotorEdit.Draft.Level.fill(3);
    MotorEdit.KitLevel=3;
    const auto Saved=Disk;
    assert(Submit(Job::Motor)==Result::Declined && !T.Dialog.Yes);
    assert(Submit(Job::Motor,true)==Result::Declined && T.Wallet.Cash==Bal && Disk==Saved);
    T.Dismiss();
    MotorEdit.Draft.Level.fill(1);
    MotorEdit.KitLevel=1;
    assert(Submit(Job::Motor)==Result::Review);
    assert(Submit(Job::Motor,true)==Result::Installed && T.Wallet.Cash==Bal-16300);
    Verify();
    Ride.Open(C);
    Ride.Draft.Value[0]=2;
    assert(Submit(Job::Ride)==Result::Invalid && T.Wallet.Cash==Bal-16300);
    Ride.Draft.Value[0]=120;
    assert(Submit(Job::Ride)==Result::Installed && T.Wallet.Cash==Bal-16300);
    Verify();
    E.Open();
    E.Add(5);
    assert(Submit(Job::Vinyl)==Result::Review);
    E.Do(PosadkaStickers::Action::MoveX,6);
    assert(Submit(Job::Vinyl,true)==Result::Review);
    assert(Submit(Job::Vinyl,true)==Result::Installed && T.Wallet.Cash==Bal-16700);
    Verify();
    assert(E.Installed.size()==1);
    std::cout<<"Till OK, "<<Writes<<" orders, no double charges, repricing, disk failure, restore\n";
}
