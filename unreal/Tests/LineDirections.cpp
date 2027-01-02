// Сетка команд игрового Canvas, настоящий обработчик карты и подсказки.
#define P35_LINE_DIRECTIONS
#include "DawnDirections.cpp"
#include "LineHud.inl"
#include "PosadkaLineFace.h"
int main()
{
    namespace X=PosadkaLine;
    std::puts("width,height,hz,draws,points,mouth_samples,phone_samples");
    for (auto Size:{std::pair{1024,576},std::pair{1280,720},std::pair{1920,1080},
                   std::pair{3440,1440},std::pair{3840,1080}}) for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);APosadkaHud H(Size.first,Size.second);
        auto& O=M.LineOrder;auto& V=M.LineRun;auto& B=M.Chapters.Book;
        int Frames=0,Points=0,Talk=0,Listen=0;
        const auto At=[&](X::Node P){M.Auto.Location={P.X*100.,P.Y*100.,0.};};
        const auto Draw=[&](const char* S)
        {
            H.Reset();H.LineDirection(M,104.f);
            if (!H.Has(S)) std::fprintf(stderr,"missing %s\n",S);
            assert(H.Has(S) && !H.Boxes.empty());
            assert(H.Has("Журнал")==!M.ChapterWarning.IsEmpty());++Frames;
        };
        const auto Map=[&](const char* S,std::size_t N)
        {
            H.Map(M,H.W0,H.H0);
            assert(H.Has(S) && H.Lines.size()==N);
            const auto Goal=V.Target(O);
            const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
            const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
            assert(H.Occupied.Intersects(P,{0.,0.}) && Near(H.Lines.back().A,P));
        };
        B.Page=81;At(X::Start);Draw("Объездная");Map("Старт у ДК",1);
        for (int Pick:{1,2,3}) for (bool Flag:{false,true})
        {
            B.ExitOrder=B.LetterIntact=B.KeyEcho=Flag;B.Choice[76]=1;
            M.ChapterWarning=Flag ? "Журнал изменился":"";
            const auto Path=X::Route(Pick);
            O={Pick,0,false,false,X::Pass::None};V={};At(X::Start);
            Draw("Возобновить");O.Partner=true;Draw("передай руль Утюгу");O.Partner=false;
            V.Live=true;Map("Поворот",Path.size());
            if (Pick==1 && !Flag) Draw("30 км/ч");
            for (size_t I=1;I<Path.size();++I)
            {
                const auto A=Path[I-1],Z=Path[I];
                const int N=int(std::ceil(X::Gap(A,Z)*Hz/13.));
                for (int J=1;J<=N;++J)
                {
                    const double U=double(J)/N;
                    X::Node P{A.X+(Z.X-A.X)*U,A.Y+(Z.Y-A.Y)*U};
                    At(P);M.Auto.Forward={Z.X-A.X,Z.Y-A.Y,0.};
                    if (X::Gap(P,X::Turn(Pick))<=X::ForkRange) {V.Turned=true;O.Started=true;}
                    const auto D=X::Directions(V,O,P);
                    assert(std::isfinite(D.Metres) && D.Metres>=0.);
                    assert(std::isfinite(D.Ahead.X) && std::isfinite(D.Ahead.Y));
                    Draw("РАЙОНА");++Points;
                }
            }
            At(X::Gate(Pick));
            Map(Pick==1 ? "Пост":Pick==2 ? "Двор":"Гаражи",Path.size());
            if (Pick==1)
            {
                Draw(Flag ? "До перекрытия":"30 км/ч");V.Elapsed=X::Deadline;Draw("30 км/ч");
                if (Flag)
                {
                    V.Turned=false;O.Closed=true;Draw("Пост закрыт");
                    V.Turned=true;Draw("в укрытии");O.Closed=false;
                }
                O.Result=X::Pass::Layby;M.Pursuit.Stars=2;M.Pursuit.InSight=true;Draw("видят");
                M.Pursuit.InSight=false;M.Pursuit.Lost=1.98;Draw("две секунды");
                M.Pursuit.Lost=2.;Draw("Сменить");M.Pursuit={};
            }
            if (Pick==2) Draw("км/ч");
            if (Pick==3)
            {
                B.Choice[45]=Flag ? 1:3;
                assert(!V.Signal(B,true,1.f/Hz));
                for (int I=0;V.Tap>=0.;++I)
                {
                    assert(I<2*Hz);
                    const bool Lit=V.Window(B);
                    Draw(Lit ? (Flag ? "Третий":"второй короткий"):"Дождись");
                    auto Press=V;
                    assert(Press.Signal(B,true,1.f/Hz)==Lit);
                    assert(!V.Signal(B,false,1.f/Hz));
                }
                Draw(Flag ? "Слушать стук":"Два коротких");
            }
            At(X::Venue);
            O.Result=Pick==1 ? X::Pass::Swap:Pick==2 ? X::Pass::Clean:X::Pass::Box;
            Map("Окраина",Path.size());Draw("Ответить");
            V.Speak(X::Beat::Call);
            for (int I=0;I<12*Hz;++I)
            {
                V.Time=double(I)/Hz;
                Draw(V.Slot()==1 ? "ЦАРЁВ":V.Slot()==3 ? "УТЮГ":"БАТЯ");
                for (bool Partner:{false,true})
                {
                    const auto F=X::Expression(V,O,B,Partner);
                    assert(F.Smile==0.f && std::isfinite(F.Tension) && std::isfinite(F.Jaw));
                    if (V.Slot()==(Partner ? 3:1)) Talk+=F.Jaw>.01f;
                    else {assert(F.Jaw==0.f);++Listen;}
                }
            }
            V.Speak(X::Beat::None);V.Answered=true;Draw("К кафе");
            assert(X::Expression(V,O,B,true).Jaw==0.f);
        }
        B.Page=82;H.Reset();H.LineDirection(M,104.f);assert(H.Boxes.empty());
        assert(Talk>0 && Listen==108*Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Size.first,Size.second,Hz,Frames,Points,Talk,Listen);
    }
}
