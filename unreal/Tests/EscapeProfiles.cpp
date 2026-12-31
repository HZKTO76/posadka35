// №58. В отдельную тестовую копию Win64 переносится только поле journal.
// Из unreal/ при включённых проверках:
// c++ -std=c++20 -O2 -ISource/Posadka35 Tests/EscapeProfiles.cpp -o Saved/EscapeProfiles
// Saved/EscapeProfiles > Saved/escape-profiles.csv
#include "PosadkaEscape.h"
#include "PosadkaEightRun.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace PosadkaEscape;

struct Previous
{
    bool Load(std::string_view Bytes,Reading& B){return B.Decode(Bytes);}
};

void Snapshot(const char* Scene,int Guard,int Anton,int First,Order Saved={})
{
    Reading Book;
    while (Book.Page<58)
    {
        const int Pick=Book.Page==55 ? Guard:Book.Page==57 ? Anton:1;
        if (!Book.Record(Pick,true)) std::abort();
        if (Book.Page==57) Book.ExitedFirst=static_cast<unsigned char>(First);
    }
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    Previous Older;
    PosadkaEight::Order Eight;
    if (Text.size()>128 || !O.Load(Text,B,Eight,Older)) std::abort();
    assert(!Eight.Active() && B.Page==58 && B.Encode()==Book.Encode() && !B.ExchangeYard);
    assert(B.GuardStatement()==(Guard==1) && B.First(57)==(Anton==1) && B.ExitedFirst==First);
    assert(O.Route==Saved.Route && O.Stars==Saved.Stars && O.Swapped==Saved.Swapped);
    assert(O.Save(B,B.Encode())==Text);

    // Журнал не хранит позицию машины. Проверяем именно цель после загрузки.
    Run V;
    const bool Enter=!O.Active() || O.Stars;
    const auto Goal=V.Goal(O);
    const auto Target=!Enter ? Road::Finish:O.Swapped ? Road::Yard(O.Route):Road::Start;
    assert(Road::Distance(Goal,Target)==0. && V.Pending(O)==(O.Stars!=0));
    if (Enter)
    {
        const Order Active=O.Active() ? O:Order{1,3,false};
        V.Start(Active,B);
        if (O.Swapped) assert(!V.Speaking() && V.Introduced);
        else
        {
            assert(V.Playing==(Anton==1 ? Event::Start:Event::Keys));
            for (int I=0;I<60*DurationMs/1000+1;++I) V.Tick(1./60.,Active,B);
            assert(V.Playing==(Guard==1 ? Event::Witness:Event::All));
        }
    }
    std::printf("%s,%s,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%s\n",Scene,O.Swapped ? "Utug":"Tsarev",
        int(B.GuardStatement()),int(B.First(57)),int(B.ExitedFirst),O.Route,O.Stars,int(Enter),
        Goal.X,Goal.Y,Text.c_str());
}
}

int main()
{
    std::puts("scene,lead,guard,wait_anton,exited_first,route,stars,press_e,x_m,y_m,journal");
    Snapshot("bank_guard_wait",1,1,1);
    Snapshot("bank_guard_leave",1,2,2);
    Snapshot("bank_all_wait",2,1,2);
    Snapshot("bank_all_leave",2,2,1);
    Snapshot("bank_legacy",2,2,0);
    Snapshot("resume_bank",1,2,2,{2,3,false});
    Snapshot("resume_lenin",1,1,1,{1,3,true});
    Snapshot("resume_kalinin",2,2,2,{2,5,true});
    Snapshot("clear_lenin",1,1,1,{1,0,true});
    Snapshot("clear_kalinin",2,2,2,{2,0,true});
}
