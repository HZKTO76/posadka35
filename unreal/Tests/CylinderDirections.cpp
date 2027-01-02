// №61. Команды карты и кадры подсказок на контролируемых скоростях.
#define P35_CYLINDER_DIRECTIONS
#include "DawnDirections.cpp"
#include "CylinderHud.inl"

int main()
{
    namespace X=PosadkaCylinder;
    std::puts("width,height,hz,draws,ready,meters,shutter");
    for (const auto& [W,H]:{std::pair{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}})
    for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud Canvas(W,H);
        auto& B=M.Chapters.Book;
        auto& V=M.CylinderRun;
        auto& O=M.CylinderOrder;
        auto& C=M.Auto;
        const float Top=Hz==120 ? 176.f:145.f;
        if (Hz==120) M.ChapterWarning="Новый журнал";
        int Frames=0,Ready=0,Checked=0;
        const auto Draw=[&](const char* Word)
        {
            Canvas.Reset();Canvas.CylinderDirection(M,Top);
            if (!Canvas.Has(Word)) std::fprintf(stderr,"Cylinder HUD frame %d, missing %s\n",Frames,Word);
            assert(!Canvas.Boxes.empty() && Canvas.Has(Word));
            assert(Canvas.Has("Новый журнал")==!M.ChapterWarning.IsEmpty());
            assert(Canvas.Boxes.front().Y==Top && Canvas.Has("ЦИЛИНДРОВ"));++Frames;
        };
        Canvas.CylinderDirection(M,Top);assert(Canvas.Messages.empty());
        B.Page=61;
        Canvas.Map(M,W,H);
        assert(Canvas.Messages.size()==1 && Canvas.Has("Север"));
        assert(Canvas.Lines.size()==X::Size && Near(Canvas.Lines.front().A,Canvas.Lines.back().A));
        for (size_t I=1;I<X::Size;++I) assert(Near(Canvas.Lines[I-1].B,Canvas.Lines[I].A));
        M.Chapters.Open=true;Canvas.Map(M,W,H);assert(Canvas.Lines.empty());M.Chapters.Open=false;
        Draw("Карта");assert(Canvas.Lines.size()==3 && Canvas.Has("Читка"));
        M.Walker=&M.Foot;Draw("Вернись");M.Walker=nullptr;
        M.Pursuit.Stars=2;Draw("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Draw("В гараже");M.Car=&C;
        C.Overturned=true;Draw("колёса");
        M.CylinderOwn=&C;M.Pursuit.Stars=3;Draw("Поднять Тройку");
        M.CylinderOwn=nullptr;M.Pursuit.Stars=0;C.Overturned=false;
        M.RightHero=false;Draw("Передай руль");M.RightHero=true;
        C.Location={100.*X::Home.X,100.*X::Home.Y,0.};
        C.Speed.X=29.;Draw("Остановись");C.Speed.X=0.;
        Draw("Сравнить");assert(Canvas.Lines.empty());
        V.Desk=true;Draw("бесплатный");
        V.Left=2.;V.Playing=X::Event::Intro;Draw("Восемь на двоих");
        assert(Canvas.Has("с Утюгом") && !Canvas.Has("Выбери машину"));
        V.Start(1,X::Home);C.Speed.X=1000.;
        for (int I=0;I<=int(std::ceil(X::Arc().back()*Hz/10.));++I)
        {
            const auto P=X::Along(10.*I/Hz);C.Location={P.X*100.,P.Y*100.,0.};
            if (I)
            {
                // Точка на экране до шага соответствует E именно в этом кадре.
                // Команда, поданная ещё до открытия зоны, в неё не переносится.
                auto Test=V;
                const bool Visible=Canvas.Has("Снимай сейчас");
                Test.Observe(1./Hz,P,36.,true);
                assert(Test.Running() && bool(Test.Good)==Visible);
                ++Checked;
            }
            V.Observe(1./Hz,P,36.,false);
            assert(V.Running());
            Draw(V.Framed() ? "Снимай сейчас":"до отеля");
            assert(Canvas.Boxes.size()==6);
            if (V.Framed())
            {
                const auto& Zone=Canvas.Boxes[2+V.Next()];const auto& Mark=Canvas.Boxes.back();
                assert(Mark.X+2>=Zone.X-.001 && Mark.X+2<=Zone.X+Zone.W+.001);
                if (Ready==0)
                {
                    V.Observe(1./Hz,P,43.,false);Draw("Сбавь");
                    V.Observe(1./Hz,P,13.,false);Draw("Разгонись");
                    V.Observe(1./Hz,P,36.,false);Draw("Снимай сейчас");
                }
                ++Ready;
            }
        }
        assert(Checked==int(std::ceil(X::Arc().back()*Hz/10.)));
        C.Speed.X=0.;V.ReturnFailed=true;Draw("Повтори возврат");V.ReturnFailed=false;
        Draw("Завершить");assert(Ready>0 && V.Park(X::Home,O));
        Draw("Осталась Тройка");O.Keep(2,7);
        V.Desk=true;V.Playing=X::Event::Done;V.Left=2.8;V.Blooper=true;Draw("Это фиаско, оператор");assert(!Canvas.Has("братан"));
        V.Left=0.;Draw("К монтажу");assert(!Canvas.Has("фиаско"));
        V.Desk=true;Draw("К монтажу");V.Compare=true;Draw("Кого снимаем");
        V.Shot=1;Draw("двор");V.Shot=2;Draw("отражение");assert(Canvas.Has("100 тыс."));
        V.Left=1.;V.Playing=X::Event::Vintage;V.Reconsider=true;Draw("К выбору после ответа");
        assert(Canvas.Has(X::Say(V.Playing)));
        V={};M.CylinderOwn=&C;V.ReturnFailed=true;Draw("Повтори возврат");M.CylinderOwn=nullptr;
        // Границы скорости включительны. Изменение скорости в следующем кадре
        // не должно влиять на уже показанную возможность съёмки.
        for (int J=1;J<=3;++J)
        for (double Kmh:{13.999,14.,42.,42.001,-35.})
        for (double Next:{13.999,14.,42.,42.001,-35.})
        {
            V.Start(1,X::Home);V.S=X::Arc().back()*J*.25;V.Last=X::Along(V.S);
            V.Seen=(1<<(J-1))-1;
            V.Observe(1./Hz,V.Last,Kmh,false);
            Draw(Kmh<14. ? "Разгонись":Kmh>42. ? "Сбавь":"Снимай сейчас");
            V.Observe(1./Hz,V.Last,Next,true);
            assert((V.Good==(1<<(J-1)))==Canvas.Has("Снимай сейчас"));
        }
        std::printf("%d,%d,%d,%d,%d,%.3f,%d\n",W,H,Hz,Frames,Ready,X::Arc().back(),O.Frames(2));
    }
}
