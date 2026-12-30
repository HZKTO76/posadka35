// Выгрузка команд HUD для сравнения. Текст выводит внешний рендерер по SVG,
// совпадение растеризации с Canvas не предполагается.
#include "PosadkaDebtSound.h"
#include <fstream>

void DebtChecks(int Width,int Height,const char* Snapshot)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    int Counter=0;
    using PosadkaDebt::Phase;
    APosadkaMode M;
    auto& D=M.Debt;
    auto Draw=[&]()
    {
        APosadkaHud H{Screen,{},{},false};
        if (D.Active()) H.DrawDebt(M,Screen.w,Screen.h); else H.DebtDirection(M,145);
        ++Counter;
        return H;
    };
    for (int Intro:{1,2,3}) for (int Page:{1,2})
    {
        auto& Book=M.Chapters.Book;
        Book={};
        assert(Book.Record(Intro,true));
        if (Page==2) assert(Book.Record(3,true));
        D={};
        for (auto Who:{PosadkaStory::Hero::Tsarev,PosadkaStory::Hero::Utyug})
        {
            M.Story.Lead=Who;
            for (double Range:{-1.,45.,45.01,300.})
            {
                M.Range=Range;
                M.ChapterWarning=Range>45. ? "Без записи.":"";
                auto H=Draw();
                assert(H.find("Перейти к читке"));
                assert(bool(H.find("Tab"))==(Range==45. && Who==PosadkaStory::Hero::Utyug));
            }
        }
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        M.Range=0.;
        M.ChapterWarning="";
        D.Begin(Book);
        assert(Draw().find("Backspace"));
        D.Waveform(D.Kiosk ? PosadkaDebt::Station():PosadkaDebt::Garage());
        assert(*std::max_element(D.Peaks.begin(),D.Peaks.end())==1.f);
        for (int Hz:{30,60,120}) for (bool Hit:{false,true})
        {
            D.Replay();
            for (int I=0;I<6*Hz;++I)
            {
                auto H=Draw();
                assert(H.find("Backspace") && D.Now==Phase::Listen);
                assert(bool(H.find(D.Kiosk ? "Гудок!":"Щелчок!"))==(D.Window()>=0));
                D.Listen(1./Hz,Hit && D.Window()>=0);
            }
            if (!Hit) assert(Draw().find("ещё раз"));
            else if (!D.Kiosk) assert(Draw().find("Отдать заставку"));
            else
            {
                assert(Draw().find("Миха прислал"));
                for (int Answer:{1,2})
                {
                    D.Now=Phase::Check;
                    D.Check(Answer);
                    assert(Draw().find(D.Match(Answer) ? "Отдать Касперу":"Нужен первый"));
                }
            }
        }
    }
    std::printf("Debt HUD %dx%d %d checks\n",Width,Height,Counter);
    if (!Snapshot || Width!=1280) return;
    for (bool Before:{false,true})
    {
        std::ofstream Out(Before ? std::string(Snapshot)+".reader.svg":std::string(Snapshot));
        if (Before)
            Out<<R"(<svg xmlns="http://www.w3.org/2000/svg" width="1100" height="1320" viewBox="0 0 1100 1320">
    <rect width="1100" height="1320" fill="#172733"/>
    <g xml:space="preserve" font-family="DejaVu Sans, sans-serif">
    <text x="25" y="39" fill="#d2ddeb" font-size="18">ПОСАДКА 35     /     Команды HUD из C++      ·      Читка до игровых заданий      ·      Вне UE</text>
    )";
        else Out<<"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"900\" height=\"884\" viewBox=\"0 0 900 884\">\n"
              "<rect width=\"900\" height=\"884\" fill=\"#172733\"/>\n"
              "<g xml:space=\"preserve\" font-family=\"DejaVu Sans, sans-serif\">\n"
              "<text x=\"25\" y=\"39\" fill=\"#d2ddeb\" font-size=\"18\">ПОСАДКА 35     /     Команды HUD из C++      ·      Два задания Царёва      ·      Вне UE</text>\n";
        auto Ink=[&](FLinearColor C)
        {
            auto Byte=[](float V){return int(std::round(255.*std::pow(double(V),1./2.2)));};
            Out<<" fill=\"rgb("<<Byte(C.r)<<","<<Byte(C.g)<<","<<Byte(C.b)<<")\"";
        };
        for (int Page:{1,2})
        {
            auto& B=M.Chapters.Book;
            B={}; assert(B.Record(3,true));
            if (Page==2) assert(B.Record(3,true));
            D.Begin(B);
            D.Replay();
            D.Waveform(D.Kiosk ? PosadkaDebt::Station():PosadkaDebt::Garage());
            for (int I=0;I<(Page==1 ? 176:360);++I)
                D.Listen(1./60.,I==78 || I==168);
            APosadkaHud H{Screen,{},{},false};
            if (Before)
            {
                M.Chapters.Open=true;
                H.DrawChapters(M,Screen.w,Screen.h);
                M.Chapters.Open=false;
                Out<<"<g transform=\"translate(-90 "<<(Page==1 ? 4:624)<<")\">\n";
            }
            else
            {
                H=Draw();
                Out<<"<g transform=\"translate(-190 "<<(Page==1 ? -240:160)<<")\">\n";
            }
            for (const auto& V:H.boxes)
            {
                auto R=V.bounds;
                Out<<"<rect x=\""<<R.x<<"\" y=\""<<R.y<<"\" width=\""<<R.w<<"\" height=\""<<R.h<<"\"";
                Ink(V.color);
                Out<<"/>\n";
            }
            for (const auto& V:H.labels)
            {
                auto R=V.bounds;
                assert(V.text.find_first_of("&<>")==std::string::npos);
                Out<<"<text x=\""<<R.x<<"\" y=\""<<R.y+.84f*R.h<<"\" font-size=\""<<R.h<<"\"";
                Ink(V.color);
                Out<<">"<<V.text<<"</text>\n";
            }
            Out<<"</g>\n";
        }
        Out<<"</g></svg>\n";
        assert(Out.flush());
    }
}
