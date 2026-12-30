// Проверка связанных развилок и сохранений. Номера 8–10 предварительные.
#include "../Source/Posadka35/PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
void Next(Reading& R,int Pick=1)
{
    assert(R.Record(Pick,true));
    Reading B;
    assert(B.Decode(R.Encode()) && B.Encode()==R.Encode() && B.WestPass==R.WestPass);
    assert(B.Page==R.Page && B.Choice==R.Choice);
    R=B;
}
void Offer(const Reading& R,bool Expected)
{
    Reading B=R;
    assert((B.OptionsNow().Count()==3)==Expected);
    assert(B.Record(3,true)==Expected);
    if (Expected) assert(B.Undo());
    assert(B.Encode()==R.Encode());
    if (!Expected)
    {
        assert(B.Record(1,true));
        auto Forged=B.Encode();
        Forged[Forged.size()-2]='3';
        assert(!B.Decode(Forged) && B.Choice[R.Page]==1);
    }
}

int Endings(const Reading& Prior)
{
    int Mask=0;
    for (bool Split:{false,true}) for (bool Violent:{false,true})
    for (bool Money:{false,true}) for (int Deal:{1,2})
    {
        auto R=Prior;
        while (R.Page<93)
        {
            const int P=R.Page;
            const bool Loss=Split && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
            Next(R,P==92 ? Deal:(Loss || (P==44 && Violent) || (P==59 && !Money)) ? 2:1);
        }
        for (int Pick=1;Pick<=R.OptionsNow().Count();++Pick)
        {
            Reading Done=R;
            Next(Done,Pick);
            assert(Done.Finished() && Done.Result());
            Mask|=1<<(int(Done.Result()->Id)-1);
            assert(Done.Undo() && !Done.Result());
        }
    }
    return Mask;
}
}
int main()
{
    int Trials=0,Notes=0,Medicines=0,Kitchen=0,KitchenEnds=0,LiftEnds=0;
    std::puts("pass,choice12,reply,voice24,radio25,count29,save31,option28,option33");
    for (int Flags:{0,8,9,10,11,12,13,14,15})
    for (int Early:{1,2}) for (int Reply:{1,2,3}) for (int Radio:{1,2}) for (int Voice:{1,2}) for (int Aid:{1,2,3})
    {
        Reading A;
        while (A.Page<22) Next(A,A.Page==18 ? 2:A.Page==12 ? Early:1);
        Next(A,Reply);
        A.WestPass=Flags;
        Next(A);
        const bool Note=(Flags&5)==5;
        Offer(A,Note);
        for (int Pick=1;Pick<=A.OptionsNow().Count();++Pick)
        {
            auto R=A;
            Next(R,Pick);
            Next(R,Radio);
            Next(R);Next(R);
            const bool Lift=Pick==3 && Reply!=2 && (Flags&2);
            Offer(R,Lift);
            Next(R,Lift ? 3:1);
            Next(R,Voice);Next(R);Next(R,Aid);Next(R);
            const bool Escape=(Flags&5)==4 && Voice==1 && Aid!=2;
            Offer(R,Escape);
            Next(R,Escape ? 3:1);
            if (Escape) assert(std::string_view(R.Recall()).find("Вики")!=std::string_view::npos);
            if (Escape || Lift)
            {
                const int Reached=Endings(R);
                // Шесть будущих ссор при балансе +4 приводят только к −2.
                assert(Reached==(R.Friendship()==4 ? 127:1023));
                if (Escape) KitchenEnds|=Reached;
                if (Lift) LiftEnds|=Reached;
            }
            while (R.Page>22) assert(R.Undo());
            assert(!R.WestPass && R.Encode().starts_with("P35C1/"));
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Flags,Early,Reply,Pick,Radio,Voice,Aid,Lift,Escape);
            ++Trials;Notes+=Pick==3;Medicines+=Lift;Kitchen+=Escape;
        }
    }
    assert(KitchenEnds==1023 && LiftEnds==1023);
    std::fprintf(stderr,"WestChoices: %d histories, %d notes, %d deliveries, %d kitchen escapes. 7+3 endings reached\n",
        Trials,Notes,Medicines,Kitchen);
}
