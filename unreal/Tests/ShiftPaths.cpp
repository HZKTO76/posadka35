// №26–33. При одной и той же невыплате в №30 сравниваем старый журнал,
// помощь без выезда и выезд за медсестрой. Проверяем все десять продолжений.
#include "../Source/Posadka35/PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Loads=0;
void Reload(Reading& R)
{
    const auto Disk=R.Encode();
    Reading Loaded;
    assert(Disk.size()<=128 && Loaded.Decode(Disk) && Loaded.Encode()==Disk);
    assert(Loaded.ShiftHelp==R.ShiftHelp && Loaded.BackDoor()==R.BackDoor());
    assert(Loaded.WestPass==R.WestPass && Loaded.DemoDamaged==R.DemoDamaged);
    R=Loaded;
    ++Loads;
}

void Finish(Reading R,int End)
{
    // В исходных партиях одна ссора в №12. Сохраняем возможность как
    // примирения, так и трёх предварительных развязок после шести ссор.
    assert(R.Friendship()==2);
    while (R.Page<92)
    {
        const int P=R.Page;
        const bool Fall=End>=8 && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
        const int Pick=P==59 ? (End==6 ? 2:3):(Fall || (P==44 && End==5)) ? 2:1;
        assert(R.Record(Pick,true));
    }
    Reload(R);
    assert(R.Record(End<=3 ? 1:2,true));
    const int Action=End<=3 ? End:End>=8 ? End-7:End==4 ? 1:2;
    assert(R.Record(Action,true));
    Reload(R);
    assert(R.Result() && int(R.Result()->Id)==End && Provisional(R.Result()->Id)==(End>=8));
    const auto Done=R.Encode();
    assert(R.Undo() && !R.Result() && R.Record(Action,true) && R.Encode()==Done);
}
}

int main()
{
    int Paths[3]{},Bus=0,Kitchen=0,Both=0,Foundry=0;
    std::puts("format,news25,reply26,help26,door27,medicine28,voice29,cashier31,horn32,pick33,bus,kitchen,endings");
    for (int Format:{1,2,3}) for (int News:{1,2,3}) for (int Reply:{1,3})
    {
        if (Format==2 && News==3) continue;
        Reading Before;
        Before.DemoDamaged=Format==2;
        while (Before.Page<23)
        {
            const int P=Before.Page;
            assert(Before.Record(News==3 && (P==4 || P==5) ? 3:P==12 ? 2:1,true));
        }
        if (Format==3) Before.WestPass=12; // Сирена и целая сумка.
        assert(Before.Record(2,true) && Before.Record(1,true) && Before.Record(News,true));
        for (int Route:{0,1,2}) for (int Medicine:{1,2,3}) for (int Voice:{1,2})
        {
            Reading Fair=Before;
            assert(Fair.Record(Reply,true));
            Fair.ShiftHelp=Route!=0;
            Reload(Fair);
            const int Door=Route==2 ? 2:1;
            assert(Fair.Record(Door,true));
            const bool Lift=Door==2 && Reply==3 && News==3;
            assert(Fair.FoundryRide()==Lift && Fair.OptionsNow().Count()==2+int(Lift));
            if (Medicine==3 && !Lift) {assert(!Fair.Record(3,true));continue;}
            assert(Fair.Record(Medicine,true));
            if (Medicine==3)
            {
                assert(std::string_view(Fair.Recall()).find("проходной")!=std::string_view::npos);
                const auto Slot=Fair.Encode();
                for (int Changed:{25,26,27})
                {
                    auto Broken=Slot;
                    Broken[Broken.size()-1-(29-Changed)]='1';
                    assert(!Fair.Decode(Broken) && Fair.Encode()==Slot);
                }
            }
            assert(Fair.Record(Voice,true));
            assert(Fair.Record(2,true) && Fair.Page==31);
            Reload(Fair);
            assert((Fair.OptionsNow().Count()==3)==(Route==2));
            assert((std::string_view(Fair.Recall()).find("медсестра")!=std::string_view::npos)==(Route==2));
            // Подмена №27 на обычный выход не должна оставлять спасение
            // обоих в №31 без возвращённой доли танцовщицы.
            if (Route==2)
            {
                Reading Test=Fair;
                assert(Test.Record(3,true));
                auto Text=Test.Encode();
                Text[Text.size()-6]='1';
                assert(!Test.Decode(Text) && Test.Extra(31));
            }
            for (int Save=1;Save<=Fair.OptionsNow().Count();++Save)
            for (int Signal=1;Signal<=1+int(News==3 && Voice==1);++Signal)
            {
                Reading Escape=Fair;
                assert(Escape.Record(Save,true) && Escape.Record(Signal,true));
                Reload(Escape);
                const bool Possible=Voice==1 && Save!=2;
                const bool Horn=Possible && Signal==2;
                const bool Siren=Possible && Format==3;
                assert(Escape.HornExit()==Horn && Escape.SoundCheck()==Siren);
                const auto Menu=Escape.OptionsNow();
                assert(Menu.Count()==2+int(Horn || Siren));
                if (Menu.C) assert(std::string_view(Menu.C).find(Horn ? "автобус":"кухню")!=std::string_view::npos);
                for (int Leave=1;Leave<=Menu.Count();++Leave)
                {
                    auto R=Escape;
                    assert(R.Record(Leave,true));
                    Reload(R);
                    for (int End=1;End<=10;++End) Finish(R,End);
                    if (Medicine==3) ++Foundry;
                    else {++Paths[Route];Both+=Save==3;}
                    Bus+=Leave==3 && Horn;Kitchen+=Leave==3 && !Horn;
                    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,10\n",Format,News,Reply,
                        int(R.ShiftHelp),Door,Medicine,Voice,Save,Signal,Leave,Leave==3 && Horn,Leave==3 && !Horn);
                    while (R.Page>27) assert(R.Undo());
                    Reload(R);
                    assert(!R.BackDoor() && R.ShiftHelp==(Route!=0));
                    assert(R.Undo() && !R.ShiftHelp && R.Encode()==Before.Encode());
                }
            }
        }
    }
    const int Count=Paths[0]+Paths[1]+Paths[2]+Foundry;
    assert(Paths[0]==Paths[1] && Paths[2]-Paths[1]==Both && Both && Bus && Kitchen && Foundry);
    std::fprintf(stderr,"ShiftPaths: %d old, %d reception, %d back door, %d added double rescues, "
        "%d foundry, %d bus, %d kitchen, %d loads, %d routes to 7+3 endings OK\n",
        Paths[0],Paths[1],Paths[2],Both,Foundry,Bus,Kitchen,Loads,Count*10);
}
