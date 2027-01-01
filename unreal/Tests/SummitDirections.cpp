// Команды интерфейса и видимость всех состояний.
#define P35_CLASH_DIRECTIONS
#include "DawnDirections.cpp"
#include "DeskReview.h"
#ifndef UTF8_TO_TCHAR
#define UTF8_TO_TCHAR(X) (X)
#endif
#include "SummitHud.inl"

int main()
{
    using P=PosadkaSummit::Phase;
    std::puts("width,height,hz,frames,spoken,lock,beat,apart,years,shore,offered");
    for (int Hz:{30,60,120})
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    {
        APosadkaMode M(1);
        APosadkaHud C(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Summit;
        int Frames=0,Lines=0,Lock=0,Beat=0,Apart=0,Years=0,Shore=0,Offered=0,Orders=0;
        int Tape[3]{};
        const auto Draw=[&]()
        {
            C.Reset();C.SummitDirection(M,104.f,W,H);++Frames;
        };
        for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
        {
            M.Motel={};
            B=DeskReview::Book(Plan);
            // Последние шесть профилей покрывают все предложения Царёва
            // при распаде, по одному разу на каждой площадке.
            if (Plan==1 || Plan==3 || Plan==5) {B.Choice[26]=1;B.Choice[59]=Plan==1 ? 1:2;}
            if (Plan>=19) for (int Page:{4,12,22,24,45,49,66,76}) B.Choice[Page]=2;
            assert(B.Record(DeskReview::Path(Plan).Pick,true) && B.Record(Plan%2+1,false));
            if (Plan==5) B.Answered=true;
            const bool Cassette=Plan==4 || Plan==6 || Plan==8;
            B.BothNamed=Plan==8;
            M.Chapters.Open=true;Draw();assert(C.Boxes.empty());
            M.Chapters.Open=false;Draw();assert(C.Has("ДВА ОГНЯ"));
            M.Motel.Number=93;M.Motel.Now=PosadkaStarlet::Step::Bed;
            V.Begin(B);
            while (V.Now!=P::Done)
            {
                assert(V.Clock<70.);
                Draw();assert(C.Has("Backspace"));
                if (V.Speak().Actor>=0) {assert(C.Has(V.Speak().Text));++Lines;}
                if (V.Now==P::Hold)
                {
                    assert(C.Has("Скорость") && C.Has("Снос"));
                    if (V.Ready()) {++Lock;assert(C.Has("Посадить"));}
                }
                if (V.Now==P::Relay)
                {
                    assert(C.Has("Утюгу"));V.Handover(true);continue;
                }
                if (V.Now==P::Listen)
                {
                    assert(C.Has("старому коду")==bool(V.Known && !V.Taps));
                    if (V.OnBeat()) {++Beat;assert(C.Has("Сейчас"));}
                }
                if (V.Interior())
                {
                    if (V.Now==P::Choice)
                    {
                        assert(C.Has("Кивнуть") && C.Has("2    ")==V.CanDistract());
                        if (V.Protocol) assert(C.Has("протокол"));
                    }
                    if (V.Now==P::Chime && V.OnSignal() && !V.Pressed) assert(C.Has("сейчас"));
                    if (V.Speak().Actor==4) assert(C.Has("ГОША"));
                    V.Advance(1./Hz,V.Now==P::Choice && V.CanDistract() ? 1:-1,
                              V.Now==P::Chime && !V.Pressed && V.T>=1.65,false);
                    continue;
                }
                const double Offset=V.Offset+V.Speed*.31;
                V.Advance(1./Hz,Offset>16. ? -1:Offset< -16. ? 1:0,
                    V.Ready() || (V.Now==P::Listen && V.T>=V.BeatAt()),V.Known);
                if (V.Now==P::End) assert(V.EnterOffice());
            }
            assert(V.Arrive());
            while (V.Now!=P::LastFrame)
            {
                assert(V.Clock<(V.AtStay() || V.AtTape() ? 134.:V.AtYears() ? 137.:V.AtShore() ? 131.:125.));
                Draw();
                if (V.Speak().Actor>=0) {assert(C.Has(V.Speak().Text));++Lines;}
                if (V.AtStay())
                {
                    assert(!V.AtStairs() && V.Pass && V.Speak().Actor==-1);
                    assert(C.Has("МЕСЯЦ СПУСТЯ")== (V.StayTime()<2.6));
                    assert(C.Has("Пропусти")==V.CanShare());
                    if (V.CanShare())
                    {
                        ++Orders;assert(C.Has("Роме")==V.Known);
                        V.ShareRun=true;Draw();assert(!C.Has("Пропусти") && C.Has(V.Known ? "Отправлю":"Оставлю"));
                        V.ShareRun=false;
                    }
                }
                if (V.AtTape())
                {
                    assert(Cassette && V.Now==P::Tape && !V.AtStairs() && V.Pass);
                    assert(C.Boxes.empty() && V.Speak().Actor<0 && V.TapeCue()==(Plan==4 ? 49:Plan==6 ? 50:51));
                    ++Tape[V.TapeCue()-49];
                }
                if (V.Now==P::Stairs || V.Now==P::Bog)
                {
                    assert(V.DealMade && !V.Split && V.Speak().Actor==-1);
                    assert(C.Boxes.empty());
                }
                if (V.Now==P::Apart)
                {
                    assert(V.Split && !V.Pass && V.Speak().Actor==-1 && C.Boxes.empty());
                    ++Apart;
                }
                if (V.AtShore())
                {
                    ++Shore;
                    assert(V.Pass && V.Reached() && !V.AtWave() && V.Speak().Actor==-1);
                    assert(C.Boxes.empty()==!V.CanKnock());
                    if (V.CanKnock())
                    {
                        ++Offered;
                        assert(C.Has("Дать знак") && C.Has("через стену")==V.Answered);
                        V.Knocked=true;Draw();
                        assert(C.Has("Два удара") && !C.Has("Дать знак"));
                        V.Knocked=false;
                    }
                }
                if (V.Now==P::Years)
                {
                    ++Years;
                    assert(V.Reunited() && !V.AtWave() && V.Speak().Actor==-1);
                    assert(C.Has("ДВА ГОДА СПУСТЯ")== (V.T<2.6));
                    assert(C.Boxes.empty()==(V.T>=2.6));
                }
                if (V.Now==P::Wave)
                {
                    assert(V.AtBridge() && V.Speak().Actor==-1);
                    assert(C.Boxes.empty()==(V.T>=2.42));
                    if (V.Rhythm && V.T<2.42) assert(C.Has("В такт"));
                    if (V.OnWaveBeat() && !V.TriedBeat)
                    {
                        assert(C.Has("Сейчас"));
                        V.TriedBeat=true;Draw();
                        assert(!C.Has("Сейчас") && C.Has("Догоняй"));
                        V.TriedBeat=false;
                    }
                }
                if (V.Now==P::Select)
                {
                    if (V.SwitchBack())
                    {
                        assert(C.Has("Дальше решает Царёв") && C.Has("Tab"));
                        V.Blocked=true;Draw();assert(C.Has("Повтори передачу"));
                        V.Blocked=false;
                        V.Pass=false;V.Cut(P::Select);continue;
                    }
                    if (V.Split) assert(C.Has("Каждый за себя"));
                    for (const auto D:V.Options()) assert(C.Has(PosadkaChapters::Prompt(D)));
                    assert(V.Decide(V.Split ? (Plan-19)/2+1:Cassette ? 3:(Plan==1 || Plan==2 || Plan==3 || Plan==5 || Plan==14) ? 2:1,false,false));
                    continue;
                }
                if (V.Now==P::Confirm)
                {
                    assert(C.Has("Передумать") && C.Has("Enter"));
                    assert(C.Has("Передать звук")==V.CanFeed());
                    assert(V.CanCopy()==Cassette && C.Has("Сторона Б")==Cassette);
                    if (Cassette)
                    {
                        if (!V.CopyTape) assert(C.Has("останется в боксе") && C.Has("Разрешить БПАН"));
                        else
                        {
                            assert(C.Has("Оставить кассету") && C.Has("БПАН выпустит"));
                            assert(C.Has("Две подписи")==B.BothNamed && C.Has("Одна подпись")!=B.BothNamed);
                        }
                    }
                    if (V.CanFeed())
                    {
                        V.Feed=true;Draw();assert(C.Has("Идёт запись") && C.Has("Отключить"));
                        V.Feed=false;
                    }
                    if (V.CanAgree()) {assert(V.Decide(0,true,false));continue;}
                }
                V.Advance(1./Hz,0,V.OnWaveBeat() || (V.CanCopy() && !V.CopyTape && Plan!=4),false);
            }
        }
        for (int Count:Tape) assert(Count==6*Hz);
        assert(Orders>0);
        assert(Beat>0 && Lock==DeskReview::Plans && Lines>100);
        assert(Apart==6*9*Hz && Years==12*Hz && Shore==12*Hz && Offered==23*Hz/5+2);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Lines,Lock,Beat,Apart,Years,Shore,Offered);
    }
}
