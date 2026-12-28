// Дополнительный режим мастерской. Списание, покупка и установка составляют одну запись.
#pragma once
#include "PosadkaShopSave.h"
#include "PosadkaCheckout.h"
#include "PosadkaPerformance.h"
#include "PosadkaRide.h"
#include "PosadkaPaintStudio.h"

namespace PosadkaShop
{
enum class Job { Body, Motor, Vinyl, Ride, Enamel };
enum class Result { Review, Installed, Declined, Invalid, DiskError };

struct Till
{
    Account Wallet;
    int Budget=0;
    Checkout Dialog;
    Job Pending=Job::Body;

    void Dismiss()
    {
        Dialog.Cancel();
        Offered.clear();
    }

    // Оплата требует повторной сверки всей сборки, включая наклейки и обе оси.
    // Запись на диск происходит до изменения живого каталога и кошелька.
    template<class Writer>
    Result Submit(Job What, bool Confirm,
                  PosadkaStyle::Catalog& C, PosadkaStickers::Editor& E,
                  PosadkaPerf::Editor& Engine, PosadkaStance::Editor& Suspension, Writer Store,
                  PosadkaLacquer::Studio* Paint=nullptr)
    {
        if (Budget<=0 || Dialog.Installing() || Confirm!=Dialog.Active() || (Confirm && Pending!=What))
            return Result::Invalid;
        auto Next=C;
        PosadkaStickers::Editor FilmState;
        const auto* Art=&E;
        Quote Q;
        switch (What)
        {
        case Job::Enamel:
            if (!Paint || !Paint->Matches(C) || !Paint->Pending() || C.Editing) break;
            Paint->Apply(Next);
            Q={Paint->Cost(),0,Next.WheelLacquer==C.WheelLacquer ? "Окраска кузова" :
                Next.Lacquer==C.Lacquer ? "Окраска дисков" : "Окраска кузова и дисков",{},true};
            break;
        case Job::Body:
            if (!C.Pending() || C.Comparing || C.Listing) break;
            Q=Style(Wallet,C);
            Next.Do(PosadkaStyle::Action::Apply);
            break;
        case Job::Motor:
            if (!Engine.Active || Engine.Comparing || Engine.Draft==C.Performance) break;
            Q=Motor(Wallet,C.Performance,Engine.Draft,Engine.KitLevel);
            Next.Performance=Engine.Draft;
            break;
        case Job::Vinyl:
            if (!E.Active || E.Previewing() || E.Comparing || E.Draft.Layers==E.Installed) break;
            Q=Film();
            FilmState.Stamps=E.Stamps;
            FilmState.Installed=E.Draft.Layers;
            Art=&FilmState;
            break;
        case Job::Ride:
            if (!Suspension.Active || Suspension.Comparing || Suspension.Draft==C.Ride || !Suspension.Draft.Valid()) break;
            Q.Valid=true;
            Q.Title="Посадка";
            Next.Ride=Suspension.Draft;
            break;
        }
        if (!Q.Valid) { Dismiss(); return Result::Invalid; }
        auto Paid=Wallet;
        if (Q.Cost>Wallet.Cash)
        {
            Dismiss();
            Pending=What;
            Dialog.Show(Q.Title,Wallet.Cash,Q.Cost,Q.Discount);
            return Result::Declined;
        }
        if (!Pay(Paid,Q)) { Dismiss(); return Result::Invalid; }
        auto Bytes=Encode(Budget,Paid,Next,*Art);
        if (Bytes.empty()) { Dismiss(); return Result::Invalid; }
        if ((Q.Cost || Confirm) && (!Confirm || Offered!=Bytes || CashBefore!=Wallet.Cash || Ticket!=Q))
        {
            Pending=What;
            CashBefore=Wallet.Cash;
            Ticket=Q;
            Offered=std::move(Bytes);
            Dialog.Show(Q.Title,Wallet.Cash,Q.Cost,Q.Discount);
            return Result::Review;
        }
        Dismiss();
        if (!Store(Bytes)) return Result::DiskError;
        Wallet=std::move(Paid);
        if (What==Job::Enamel)
        {
            C.Lacquer=Next.Lacquer;
            C.WheelLacquer=Next.WheelLacquer;
            Paint->Close(true);
        }
        if (What==Job::Body) { C.Do(PosadkaStyle::Action::Apply); C.Close(); }
        if (What==Job::Vinyl) E.Close(true);
        if (What==Job::Motor) Engine.Close(C,true);
        if (What==Job::Ride) Suspension.Close(C,true);
        Dialog.Install(Q.Title);
        return Result::Installed;
    }
private:
    std::string Offered;
    int CashBefore=0;
    Quote Ticket;
};
}
