#define P35_LOT_DIRECTIONS
#include "DawnDirections.cpp"
#include "PosadkaLotSound.h"
#include "LotHud.inl"

// У стрелки не должно быть рывка назад на петле у гаража.
static void ReturnTrip()
{
    namespace X=PosadkaLot;
    static_assert(X::Route.front().X==PosadkaSilence::Venue.X && X::Route.front().Y==PosadkaSilence::Venue.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
    double Metres=0.,Remaining=1.e6,Worst=0.;
    for (std::size_t I=1;I<X::Route.size();++I)
    {
        const auto A=X::Route[I-1],B=X::Route[I];
        const double DX=B.X-A.X,DY=B.Y-A.Y,Len=std::hypot(DX,DY);
        assert(Len>0.);
        for (int J=0;J<100;++J)
        {
            const double U=J*.01;
            const auto G=X::Guide(A.X+U*DX,A.Y+U*DY,DX/Len,DY/Len);
            assert(G.Metres<=Remaining+.001 && std::abs(G.Angle)<1.57);
            Worst=std::max(Worst,std::abs(G.Angle));
            Remaining=G.Metres;
        }
        Metres+=Len;
    }
    std::fprintf(stderr,"Route: %.3f m, %zu samples, max %.3f rad\n",Metres,100*(X::Route.size()-1),Worst);
    const auto Start=X::Route.front();
    assert(std::abs(X::Guide(Start.X,Start.Y).Metres-Metres)<.001);
    assert(!X::Guide(Start.X,Start.Y+30.).OnRoute && Remaining<X::Radius);
}

int main()
{
    ReturnTrip();
    namespace X=PosadkaLot;
    using P=X::Phase;
    std::puts("width,height,hz,frames,prompt_frames,muted_frames,heard_frames,choices");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.Motel.Lot;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
        int Frames=0,Prompt=0,Muted=0,Heard=0,Choices=0;
        const auto Draw=[&](const char* Expected)
        {
            Canvas.Reset();Canvas.LotDirection(M,V.Active() ? 0.f:Top,W,H);
            if (!Canvas.Has(Expected)) std::fprintf(stderr,"Frame %d, label %s\n",Frames,Expected);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Expected));
            assert(Canvas.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
            if (!V.Active()) assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЛОТ БЕЗ ЦЕНЫ"));
            else assert(Canvas.Has("Backspace") && Canvas.Has("R    С начала"));
            ++Frames;
        };
        Canvas.LotDirection(M,Top,W,H);assert(Canvas.Messages.empty());
        B={};
        while (B.Page<77) assert(B.Record(1,true));
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Гостиница «Север»"));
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
        Draw("Подняться");assert(Canvas.Lines.empty());
        M.LotOrder.Entered=true;Draw("Вернуться");M.LotOrder={};
        M.bLotMissing=true;Draw("Проверь");M.bLotMissing=false;
        for (int Prior:{1,2,3,4}) for (bool Hit:{false,true}) for (int Pick:{1,2})
        {
            B={};
            while (B.Page<77)
            {
                const int N=B.Page;
                if (N==76 && Prior==4) B.LastCall=true;
                assert(B.Record(N==71 && Prior==3 ? 2:N==76 ? std::min(3,Prior):1,true));
            }
            V.Begin(B,{});
            int Time=0;
            for (int I=0;!V.Ready();++I)
            {
                assert(I<40*Hz);
                int Digit=0;
                bool E=false;
                if (V.Now==P::Buzz)
                {
                    if (V.Window()) {Draw("Заглушить");++Prompt;}
                    else if (V.Muted) {Draw("Без звука");++Muted;}
                    else if (Time>=17*Hz/10) {Draw("услышали");++Heard;}
                    else Draw(V.Early>0. ? "Рано":"При вибрации");
                    assert(Canvas.Boxes.size()==(V.Window() ? 4u:3u));
                    E=Time==Hz/2 || (Hit && Time==17*Hz/10-1);
                    ++Time;
                }
                else if (V.Now==P::Choice)
                {
                    Draw(Hit ? "Утюг":"Покупатель");
                    assert(Canvas.Has("Предупредить Антона") && Canvas.Has("Дослушать разговор"));
                    Digit=Pick;++Choices;
                }
                else
                {
                    const auto Word=V.Say();
                    Draw(Word.Text);
                    if (Word.Actor==X::Voice::Anton) assert(Canvas.Has("По телефону"));
                    if (Word.Actor==X::Voice::Vika) assert(Canvas.Has("За дверью"));
                }
                V.Advance(1./Hz,Digit,E);
            }
            assert(V.Muted==Hit && V.Pick==Pick);
            Draw(Pick==1 ? "считалку":Hit ? "для Ромы":"Записи нет");
        }
        assert(Choices==16 && Prompt==16*7*Hz/10 && Muted==8*11*Hz/10 && Heard==Muted);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",W,H,Hz,Frames,Prompt,Muted,Heard,Choices);
    }
}
