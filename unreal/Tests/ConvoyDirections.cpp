#define P35_CONVOY_DIRECTIONS
#include "DawnDirections.cpp"
#include "PosadkaConvoyLines.h"
#include "ConvoyHud.inl"

int main()
{
    namespace C=PosadkaConvoy;
    using C::Leg;
    std::puts("width,height,hz,crew,lead,draws");
    for (int W:{1024,1280,1920,2560}) for (int Hz:{30,60,120}) for (int Crew:{0,1}) for (int Lead:{1,2})
    {
        const int H=W==1024 ? 768:W==2560 ? 1080:W*9/16;
        APosadkaMode M(1);
        auto& B=M.Chapters.Book;
        B={};
        while (B.Page<47) assert(B.Record(B.Page==35 && !Crew ? 2:1,true));
        APosadkaHud Hud(W,H);
        if (Hz==60) M.ChapterWarning="Журнал недоступен";
        int Draws=0;
        auto& V=M.Convoy;
        for (int I=0;I<=int(Leg::Review);++I)
        {
            const Leg L=Leg(I);
            const int Pick=L==Leg::Hook || L==Leg::Haul ? 3:L==Leg::Return || L>=Leg::Finish ? 1:0;
            if (Pick==3 && !Crew) continue;
            V.Resume(L);
            M.ConvoyOrder={L,Lead,Pick};
            M.Story.Lead=M.ConvoyOrder.Driver()==1 ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
            const auto Q=V.Target();
            M.Auto.Location={100.*Q.X,100.*Q.Y,0.};
            Hud.Occupied.Areas.clear();
            Hud.Map(M,W,H);
            assert(Hud.Has(I ? "Проверка звука":"Фургон БПАН"));
            const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
            assert(Hud.Lines.size()==1 && Near(Hud.Lines.front().A,{(W-314.)*.5+(19200.-100.*Q.Y)*Scale,
                (H+8.)*.5+(12115.+100.*Q.X)*Scale}));
            const auto Draw=[&](){
                Hud.Reset();
                Hud.ConvoyDirection(M,Hz==60 ? 176.f:145.f);
                assert(Hud.Has("ПРОВЕРКА ЗВУКА") && Hud.Has("Журнал недоступен")==(Hz==60));
                ++Draws;
            };
            Draw();
            if (L==Leg::Decide) assert(Hud.Has("3    Бпанчик")==bool(Crew));
            if (L==Leg::Change) assert(Hud.Has("Tab    Передать"));
            if (L==Leg::Review) assert(Hud.Has("К выступлению"));
            M.Auto.Location.X+=1200.;Draw();
            assert(Hud.Lines.size()==3);
            for (int K=1;K<=int(C::Cue::Finish);++K)
            {
                V.Sound(C::Cue(K));Draw();
                V.T=K==int(C::Cue::Finish) ? 1.2:2.6;
                Draw();
                if (K==int(C::Cue::Breakdown)) assert(Hud.Has("Стоим. Хорошо стоим."));
                if (K==int(C::Cue::Rescue)) assert(Hud.Has("Так. Никому ни слова."));
                V.Recorded=true;Draw();
                if (K==int(C::Cue::Rescue)) assert(Hud.Has("Садись, брат."));
                if (K==int(C::Cue::Swap)) assert(Hud.Has(M.ConvoyOrder.Driver()==1 ? "Дай ключ.":"Утюг, рули."));
            }
        }
        M.Pursuit.Stars=2;Hud.Reset();Hud.ConvoyDirection(M,145.f);assert(Hud.Has("Уйди"));
        std::printf("%d,%d,%d,%d,%d,%d\n",W,H,Hz,Crew,Lead,Draws);
    }
}
