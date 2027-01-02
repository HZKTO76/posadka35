#define P35_SILENCE_DIRECTIONS
#include "DawnDirections.cpp"
#include "PosadkaSilenceSound.h"
#include "SilenceHud.inl"

// У стрелки не должно быть рывка назад на петле у гаража.
static void ReturnTrip()
{
    namespace X=PosadkaSilence;
    static_assert(X::Route.size()==std::size(PosadkaRelay::Route));
    static_assert(X::Route.front().X==PosadkaPier::Venue.X && X::Route.front().Y==PosadkaPier::Venue.Y);
    static_assert(X::Venue.X==PosadkaSpot::Road::Garage.X && X::Venue.Y==PosadkaSpot::Road::Garage.Y);
    double Metres=0.,Remaining=1.e6;
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],B=X::Route[I],Source=PosadkaRelay::Route[X::Route.size()-1-I];
        assert(B.X==Source.X && B.Y==Source.Y);
        const double DX=B.X-A.X,DY=B.Y-A.Y,Len=std::hypot(DX,DY);
        assert(Len>0.);
        for (int J=0;J<100;++J)
        {
            const double U=J*.01;
            const auto G=X::Guide(A.X+U*DX,A.Y+U*DY,DX/Len,DY/Len);
            assert(G.Metres<=Remaining+.001 && std::abs(G.Angle)<.5);
            Remaining=G.Metres;
        }
        Metres+=Len;
    }
    const auto Start=X::Route.front();
    assert(std::abs(X::Guide(Start.X,Start.Y).Metres-Metres)<.001);
    assert(!X::Guide(Start.X,Start.Y+30.).OnRoute && Remaining<X::Radius);
}

int main()
{
    ReturnTrip();
    namespace X=PosadkaSilence;
    using P=X::Phase;
    std::puts("width,height,hz,frames,listen_frames,lit_frames,warn_frames,choices");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Silence;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Listen=0,Flashes=0,Warning=0,Choices=0,Overlaps=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.SilenceDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ТИШИНА В ЭФИРЕ"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    С начала"));
            ++Frames;
        };
        Canvas.SilenceDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B={};
        while (B.Page<76) assert(B.Record(1,true));
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Гараж БПАН"));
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
        Draw("Встать");assert(Canvas.Lines.empty());
        M.SilenceOrder.Entered=true;Draw("Вернуться");M.SilenceOrder={};
        M.bSilenceMissing=true;Draw("Проверь");M.bSilenceMissing=false;
        for (bool Family:{false,true}) for (bool Last:{false,true}) for (bool Tow:{false,true})
        {
            B={};
            while (B.Page<76)
            {
                const int N=B.Page;
                assert(B.Record((N==71 && Family) || (N==74 && Last) || (N==75 && Tow) ? 2:1,true));
                if (N==72) B.TowStrap=2;
                if (N==73) B.LastCall=Last;
            }
            assert(B.FamilyTake()==Family && B.LastCall==Last);
            for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
            {
                V.Begin(B,{});
                int Time=0,Pulses=0;
                bool Previous=false;
                for (int I=0;!V.Ready();++I)
                {
                    assert(I<40*Hz);
                    int Digit=0;
                    bool E=false;
                    if (V.Now==P::Listen)
                    {
                        ++Listen;
                        const bool Motor=V.Monitor==V.Motor;
                        if (V.Warning>0. && V.MarkWindow()) ++Overlaps;
                        Draw(V.Warning>0. && !V.MarkWindow() ? "Ключи оставь":!V.Monitor ? "Выбери дорожку":
                            Motor ? "Удерживай E":V.Marked ? "Третий удар отмечен":
                            V.MarkWindow() ? "Запомнить удар сейчас":V.Miss>0. ? "Мимо":"Отметить третий удар");
                        assert(Canvas.Has(Tow ? "2    Гул мотора":"1    Гул мотора"));
                        assert(Canvas.Has(Tow ? "1    Стук ключей":"2    Стук ключей"));
                        assert(Canvas.Has("В наушниках")==bool(V.Monitor));
                        assert(Canvas.Boxes.size()==8);
                        const auto& Bar=Canvas.Boxes[6];const auto& Slider=Canvas.Boxes[7];
                        assert(std::abs(Slider.X+.5*Slider.W-Bar.X-Bar.W*(1.-V.Fade))<.001);
                        const bool Lit=Canvas.Boxes[Tow ? 3:5].W>10.;
                        assert((Canvas.Boxes[Tow ? 5:3].W>10.)==Motor);
                        assert(Lit==(V.Monitor && !Motor && X::Foley::Keys(int(V.T*1000.+1.e-6))));
                        if (Lit && !Previous) ++Pulses;
                        Previous=Lit;Flashes+=Lit;Warning+=V.Warning>0.;
                        // Слушаем стук до повтора петли. Проверяем неверный канал и коррекцию.
                        if (!Time) Digit=3-V.Motor;
                        if (Time==Hz || (Pick!=2 && Time==1+Hz*17/10)) Digit=3;
                        if (Time==3*Hz) assert(V.Marked==(Pick!=2));
                        // После пропуска стука ошибиться с E перед повторным окном.
                        if (Time==(Pick==2 ? 13*Hz/2:6*Hz)) E=true;
                        if (Time==8*Hz) Digit=V.Motor;
                        if (Time>8*Hz) E=true;
                        ++Time;
                    }
                    else if (V.Now==P::Choice)
                    {
                        const auto Options=B.OptionsNow();
                        Draw(Options.Label(Pick));
                        for (int J=1;J<=Options.Count();++J) assert(Canvas.Has(Options.Label(J)));
                        assert(Canvas.Has("3    ")==(Family || Last));
                        assert(Canvas.Has("E    Передать отцу")==(Family && Last));
                        if (Family) assert(Canvas.Has("пробного дубля"));
                        if (!Family && Last) assert(Canvas.Has("наедине"));
                        Digit=Pick;++Choices;
                    }
                    else
                    {
                        const auto Cue=V.Say();
                        assert(*Cue.Text);
                        Draw(Cue.Text);
                        assert(Canvas.Has(Cue.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                            Cue.Actor==X::Voice::Utug ? "УТЮГ":"ЗВУК"));
                        assert(!Canvas.Has("Подтвердить"));
                    }
                    V.Advance(1./Hz,Digit,E);
                }
                Draw("Подтвердить");
                assert(V.Pick==Pick && Pulses==6 && Canvas.Has("Tab"));
                assert(Canvas.Has("узнал стук")==V.Marked);
                assert(Canvas.Has(Pick==1 ? "Мама":Pick==2 ? "колонки":Family ? "концовку":"наедине"));
            }
        }
        assert(Choices==22 && Flashes>0 && Warning==Choices*6*Hz/5 && Overlaps>0);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Listen,Flashes,Warning,Choices);
    }
}
