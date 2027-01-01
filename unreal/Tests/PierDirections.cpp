#define P35_PIER_DIRECTIONS
#include "DawnDirections.cpp"
#include "PierHud.inl"
#include "BackwaterReview.h"

int main()
{
    namespace X=PosadkaPier;
    using P=X::Phase;
    using Motion=PosadkaLifebuoy::Phase;
    std::puts("width,height,hz,frames,cast_frames,ready_frames,flight_frames,haul_frames,boat_choices");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Pier;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Casts=0,Green=0,Flight=0,Haul=0,Choices=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.PierDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ДЫШИ, БРАТ"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    С начала"));
            ++Frames;
        };
        Canvas.PierDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B=BackwaterReview::Book(1);
        assert(B.Record(2,true) && B.Page==75);
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Старый причал"));
        const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
        const FVector2D End{(W-314.)*.5+(19200.-100.*X::Venue.Y)*Scale,(H+8.)*.5+(12115.+100.*X::Venue.X)*Scale};
        assert(Canvas.Lines.size()==std::size(X::Route) && Near(Canvas.Lines.back().A,End));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        M.Story.Lead=PosadkaStory::Hero::Utyug;Draw("Царёву");M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");C.Overturned=false;
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        C.Location={100.*X::Route[0].X,100.*X::Route[0].Y,0.};
        Draw("Карта");assert(Canvas.Lines.size()==3);
        C.Location={100.*X::Venue.X,100.*X::Venue.Y,0.};
        C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
        Draw("Выйти");assert(Canvas.Lines.empty() && Canvas.Has("ранен"));
        M.PierOrder.Entered=true;Draw("Вернуться");M.PierOrder={};
        M.bPierMissing=true;Draw("Проверь");M.bPierMissing=false;
        const auto ShowRing=[&]()
        {
            const auto& R=V.Ring;
            const bool Aim=R.Now==Motion::Aim,Air=R.Now==Motion::Air;
            const bool Ready=R.InReach(V.Mechanic);
            Draw(Aim ? (Ready ? "сейчас":"светлую полосу"):Air ? "летит":
                R.RangeM<5. ? "Не добросил":"Перебросил");
            assert(Canvas.Boxes.size()==5 && Canvas.Has(V.Mechanic ? "5.4 м":"6.4 м"));
            assert(Canvas.Has("Дальность")==Aim && Canvas.Has("Высота")==Air);
            assert(Canvas.Has("До броска")==(!Aim && !Air) && !Canvas.Has("Тянуть лодку"));
            const auto& Bar=Canvas.Boxes[2];
            const auto& Band=Canvas.Boxes[3];
            const auto& Pin=Canvas.Boxes[4];
            const double Xc=Pin.X+.5*Pin.W;
            if (Aim) assert((Xc>=Band.X && Xc<=Band.X+Band.W)==Ready);
            assert(std::abs(Xc-Bar.X-Bar.W*R.Distance()/9.)<.001);
            const double Lift=Bar.Y+.5*Bar.H-Pin.Y-.5*Pin.H;
            assert(std::abs(Lift-(Aim ? 0.:12.*R.Elevation()))<.001);
            ++Casts;Green+=Ready;Flight+=Air;Haul+=!Aim && !Air;
        };
        for (int Plan=1;Plan<=4;++Plan) for (bool Hurt:{false,true})
        {
            B=BackwaterReview::Book(Plan);
            assert(B.Record(Hurt ? 2:1,true));
            for (int Pick=1;Pick<=(B.RopeAtPier() ? 2:1);++Pick)
            {
                V.Begin(B,{});
                int Throws=0;
                for (int I=0;V.Now!=P::Review;++I)
                {
                    assert(I<55*Hz);
                    int Digit=0;
                    bool E=false;
                    if (V.Now==P::Cast)
                    {
                        assert(Hurt);
                        ShowRing();
                        if (V.Ring.Now==Motion::Aim)
                        {
                            E=!Throws || (Throws==1 ? V.Ring.Distance()>8.99:V.Ring.InReach(V.Mechanic));
                            Throws+=E;
                        }
                    }
                    else if (V.Now==P::Boat)
                    {
                        Draw(Hurt ? "Утюг в круге":"держится на воде");
                        assert(Canvas.Has("2    ")==B.RopeAtPier() && Canvas.Has("E    Тянуть")==!B.RopeAtPier());
                        if (B.RopeAtPier()) {Draw(B.TowStrap==2 ? "из-под причала":"у механика");Digit=Pick;}
                        else E=true;
                        ++Choices;
                    }
                    else
                    {
                        const auto Cue=V.Say();
                        assert(*Cue.Text);
                        Draw(Cue.Text);
                        assert(Canvas.Has(Cue.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Cue.Actor==X::Voice::Utug ?
                            "УТЮГ":Cue.Actor==X::Voice::Anton ? "АНТОН":"ЗВУК"));
                        assert(!Canvas.Has("Подтвердить"));
                    }
                    V.Advance(1./Hz,Digit,E);
                }
                assert(Throws==(Hurt ? 3:0) && V.Pick==Pick);
                Draw("Подтвердить");
                assert(Canvas.Has("Tab") && Canvas.Has(Pick==1 ? "за борт":B.TowStrap==2 ? "из-под причала":"механика"));
            }
        }
        assert(Green>0 && Flight>0 && Haul>0 && Choices==14);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Casts,Green,Flight,Haul,Choices);
    }
}
