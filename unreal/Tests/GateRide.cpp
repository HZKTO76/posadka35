// Feed the actual gate clock from the approaching car instead of just checking ETA.
#include "../Source/Posadka35/PosadkaGate.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>

int main(int argc,char** argv)
{
    assert(argc==2);
    PosadkaGate::Visit Bay;
    Bay.Aim(375.,387.,1.,0.);
    assert(std::string_view(Bay.Side())=="Впереди");
    Bay.Aim(375.,387.,-1.,0.);
    assert(std::string_view(Bay.Side())=="Позади");
    Bay.Aim(375.,387.,0.,1.);
    assert(std::string_view(Bay.Side())=="Слева");
    Bay.Aim(375.,387.,0.,-1.);
    assert(std::string_view(Bay.Side())=="Справа");
    std::ifstream File(argv[1]);
    std::string Row;
    assert(std::getline(File,Row) && Row.starts_with("profile,hz,frame,"));
    PosadkaGate::Visit Run;
    int Index=0,Runs=0,Stops=0,Hz=0,Kmh=0;
    double First=-1.;
    std::puts("kmh,hz,elapsed_s,margin_s,bay_m,offered");
    while (std::getline(File,Row))
    {
        std::replace(Row.begin(),Row.end(),',',' ');
        std::istringstream Fields(Row);
        int Speed,Rate,Frame,Key;
        double X,Y,Metres,V;
        assert(Fields>>Speed>>Rate>>Frame>>X>>Y>>Metres>>V>>Key);
        if (!Frame)
        {
            Run={};
            Hz=Rate; Kmh=Speed; Index=0; First=-1.;
            ++Runs;
        }
        assert(Hz==Rate && Kmh==Speed && Frame==Index++);
        assert(std::abs(std::hypot(X-400.19675,Y-396.20748)-Metres)<.0001);
        if (First<0. && Metres<=300.) First=Frame;
        const bool WasMissed=Run.Missed;
        const bool Departed=Run.Ride(1./Hz,Metres,X,Y);
        assert(Departed==(!WasMissed && Run.Missed));
        if (!Key) continue;
        const double Seconds=(Frame-First)/Hz;
        assert(First>=0. && V<.01 && Run.Bay<.01 && WasMissed==(Kmh==16));
        assert(Run.Boarding()==(Seconds<Run.Limit));
        std::printf("%d,%d,%.4f,%.4f,%.4f,%d\n",Kmh,Hz,Seconds,Run.Limit-Seconds,Run.Bay,int(Run.Boarding()));
        ++Stops;
    }
    assert(Runs==9 && Stops==9);
}
