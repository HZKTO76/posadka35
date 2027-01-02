// Читка сценария на остановке. Обе роли проходят через обычную передачу ключа.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaTwoKeys.h"

void APosadkaHud::DrawChapters(const APosadkaMode& Mode,float W,float H)
{
    using namespace PosadkaChapters;
    const auto& Play=Mode.Chapters;
    const auto& R=Play.Book;
    const auto Past=R.History();
    const auto Options=R.OptionsNow();
    const auto* Bond=Past.Bond==Trust::Split ? TEXT("Врозь"):Past.Bond==Trust::InSync ? TEXT("Спелись"):TEXT("Напарники");
    const FLinearColor Background(.006f,.012f,.018f,.97f),Paper(.88f,.91f,.91f),Cool(.1f,.77f,.89f),
        Warm(1.f,.56f,.16f),Muted(.57f,.63f,.66f);
    const float X=(W-1060.f)*.5f,Y=(H-600.f)*.5f;
    Box(X,Y,1060,600,Background);
    Box(X,Y,4,600,Cool);
    auto Row=[&](const FString& Words,float Top,float Size,FLinearColor Color)
    {
        Label(Words,X+36,Y+Top,Size,Color,988);
    };
    Row(FString::Printf(TEXT("НА ДВОИХ     /     ЧИТКА     •     %s     /     %s     •     %s     •     $%lld"),
        UTF8_TO_TCHAR(PosadkaStory::Name(Mode.Story.Lead)),Bond,Past.Record==Profile::Clean ?
            TEXT("Без жестокости"):TEXT("Была драка"),static_cast<long long>(Past.GarageDollars)),36,18,Cool);
    Box(X+36,Y+64,988,2,Muted);
    Box(X+36,Y+64,988*float(R.Page)/float(std::size(Cards)),2,Cool);
    if (const auto End=R.Result())
    {
        Row(UTF8_TO_TCHAR(Title(End->Id)),131,36,Paper);
        Row(UTF8_TO_TCHAR(Epilogue(*End)),203,22,Paper);
        Row(UTF8_TO_TCHAR(R.Place()),269,20,Cool);
        Row(End->Adapted ? TEXT("Предварительная ветка") : TEXT("Эпилог"),316,18,Warm);
        if (const auto* Note=R.TrackNote()) Row(UTF8_TO_TCHAR(Note),371,19,Paper);
    }
    else
    {
        const auto& C=Cards[R.Page];
        const auto Part=C.Chapter==0 ? FString(TEXT("ПРОЛОГ")):C.Chapter==6 ? FString(TEXT("ФИНАЛ")):
            FString::Printf(TEXT("ГЛАВА %d     /     %02d из 91"),C.Chapter,C.Number);
        Row(Part+TEXT("     •     ")+UTF8_TO_TCHAR(R.Place()),98,18,Muted);
        Row(UTF8_TO_TCHAR(C.Name),143,32,Paper);
        using BendPhase=PosadkaBend::Phase;
        const auto& Escape=Play.Bend;
        if (R.Page==92 && Escape.Active())
        {
            // Пока фургон в движении, не выдаём исход и не предлагаем ответ Вите.
            const auto Now=Escape.Now;
            const int Step=Now==BendPhase::Brace ? 0:Now==BendPhase::Pass ? 1:
                Now==BendPhase::Pull || Now==BendPhase::Jam ? 2:Now==BendPhase::Door ? 3:4;
            const bool Aim=Now==BendPhase::Brace || Now==BendPhase::Pull;
            const bool Spent=Now==BendPhase::Brace && (Escape.Tried || Escape.T>=Escape.End());
            const bool StrikeNow=Escape.Window();
            Row(UTF8_TO_TCHAR(Escape.Event()),191,23,Paper);
            Row(UTF8_TO_TCHAR(R.Recall()),232,18,Warm);
            const auto Stages=std::array{TEXT("Поручень"),TEXT("Напарник"),TEXT("Скоба"),TEXT("Дверь"),TEXT("Обочина")};
            for (int I=0;I<5;++I)
            {
                const auto Tint=I==Step ? Cool:I<Step ? Paper:Muted;
                const float Left=X+36+200.f*I;
                Box(Left,Y+274,188,4,Tint);
                Label(FString::Printf(TEXT("%02d    %s"),I+1,Stages[I]),Left,Y+298,17,Tint,188);
            }
            Row(UTF8_TO_TCHAR(Escape.Action()),356,25,
                StrikeNow || Now==BendPhase::Pass || (Escape.Caught && Spent) ? Cool:
                Now==BendPhase::Jam || Spent ? Warm:Paper);
            if (Aim)
            {
                constexpr float Width=968.f;
                const float Left=X+46,Scale=Width/float(Escape.Span());
                const float A=Left+Scale*float(Escape.Start()),B=Left+Scale*float(Escape.End());
                const float Cursor=Left+Scale*float(std::clamp(Escape.T,0.,Escape.Span()));
                Box(Left,Y+405,Width,6,Muted);
                Box(A,Y+399,B-A,18,Spent ? Muted:Paper);
                Box(Cursor-5,Y+389,10,38,StrikeNow || (Spent && Escape.Caught) ? Cool:Warm);
                Row(Spent ? (Escape.Caught ? TEXT("Зацепился за поручень"):TEXT("Напарник страхует")):
                    StrikeNow ? TEXT("Нажми E сейчас"):TEXT("Нажми E, когда метка войдёт в светлую полосу"),
                    458,17,StrikeNow ? Cool:Muted);
            }
            Row(Mode.ChapterWarning,514,17,Warm);
            Row(TEXT("I    Закрыть      •      Backspace    К решению о Вите"),558,17,Muted);
            return;
        }
        const bool Signed=R.Page==54 && R.Waiver && !R.BusCall();
        const char* Task=R.Page==92 && Escape.Now==BendPhase::Done ? Escape.Event():
            Signed ? "Дождись отъезда детей. Реши, показывать ли Вике лист из бокса Антона.":
            R.Page==91 && R.HasLawyerCall() ?
            "Потребуй защиты для Царёва. У тебя есть запись с обещанием адвоката.":
            R.Page==28 && Options.Count()==3 ?
            "Реши, как привезти лекарства Царёву. На связи Данк и ребята со сходки.":C.Action;
        Row(UTF8_TO_TCHAR(Task),191,R.Page==92 && Escape.Now==BendPhase::Idle ? 20:23,Paper);
        // У длинной сцены две строки, разрыв по пробелу.
        FString Beat=Signed ? TEXT("За ожидание Вика вычтет 50 тысяч. Чтобы сохранить долю, предъяви оттиск."):
            R.Page==52 && R.HallOffer() && !R.CoinMix() ?
            TEXT("Бокс закрыт. Виктория открыла ДК для концерта по заявкам. Аванс спасёт саб и инструмент."):
            R.Page==52 && R.HallOffer() ?
            TEXT("Бокс закрыт. Виктория ждёт авторов «Сдачи» в ДК. Сыграйте вживую, чтобы сохранить саб и инструмент."):
            UTF8_TO_TCHAR(C.Beat);
        int32 BreakAt=Beat.Len();
        if (BreakAt>80)
        {
            BreakAt=70;
            while (BreakAt>0 && Beat[BreakAt]!=TEXT(' ')) --BreakAt;
            if (!BreakAt) BreakAt=Beat.Len();
        }
        Row(Beat.Left(BreakAt),232,20,Muted);
        if (BreakAt<Beat.Len()) Row(Beat.Mid(BreakAt+1),262,20,Muted);
        Row(UTF8_TO_TCHAR(R.Recall()),310,20,Warm);
        if (R.Page==74) Row(R.Choice[73]==2 ?
            TEXT("Колонна помогла. Ранний сигнал.    I    На борт за Утюга.") :
            TEXT("Антон уводит борт к воде.    I    На борт за Утюга."),352,18,Cool);
        if (R.Page==75) Row(R.First(74) ? TEXT("Утюг держится на воде. Подтяни лодку к крылу.") :
            Play.NeedsRing() ? TEXT("Плечо повреждено. Утюг держится за крыло одной рукой.") :
            TEXT("Утюг в круге. Теперь подтяни лодку к нему."),352,18,Cool);
        if (R.Page==73) Row(TEXT("I    К пульту за Царёва. Только там услышишь просьбу Бпанчика."),352,18,Cool);
        if (R.Page==72 && !R.FlightStub && !R.RadioMark) Row(TEXT("I    В ангар за Утюга. Только там решишь, кому отдать трос."),352,18,Cool);
        if (R.Page==72 && R.FlightStub)
            Row(FString::Printf(TEXT("Рейс %d. Талон даёт фору.    I    В ангар за Утюга, к тросу."),350+int(R.Choice[67])),352,18,Cool);
        if (R.Page==72 && R.RadioMark && !R.FlightStub)
            Row(TEXT("Канал найден. Окликни раньше.    I    В ангар за Утюга, к тросу."),352,18,Cool);
        if (R.Page==71) Row(TEXT("Для проверки связи закрой читку и за Царёва доедь до проходной «Сосен»."),352,18,Cool);
        if (R.Page==70) Row(TEXT("Для совместного эфира закрой читку и за Утюга вернись в гараж БПАН."),352,18,Cool);
        if (R.Page==69) Row(TEXT("Чтобы забрать Бпанчика, закрой читку и доедь до автобазы за Утюга."),352,18,Cool);
        if (R.Page==68) Row(TEXT("Чтобы услышать эфир, закрой читку и доедь до ДК за Царёва."),352,18,Cool);
        if (R.Page==67) Row(TEXT("Закрой читку. За Утюга доедь до сходки на Ворошилова."),352,18,Cool);
        if (R.Page==66) Row(TEXT("Чтобы осмотреть улики, закрой читку и за Утюга доедь до бокса Антона."),352,18,Cool);
        if (R.Page==65) Row(TEXT("Для встречи с Ромой закрой читку и доедь до съезда у моста."),352,18,Cool);
        if (R.Page==64) Row(TEXT("Для сравнения дорожек закрой читку и нажми E у ДК."),352,18,Cool);
        if (R.Page==39) Row(TEXT("В читке оттиска не будет. Чтобы снять номер, нажми I и зайди в лавку."),352,18,Cool);
        if (R.Page==40) Row(TEXT("Для монтажа без имён выйди из читки и зайди в зал ожидания."),352,18,Cool);
        if (R.Page==41) Row(TEXT("В читке Утюг ответит один. Для общего звонка сыграй встречу в ДК."),352,18,Cool);
        if (R.Page==43) Row(TEXT("Enter оставит весь дубль. Для монтажа выйди из читки у шиномонтажа."),352,18,Cool);
        if (R.Page==49) Row(TEXT("Чтобы заверить лист без штрафа, выйди из читки у бокса Антона."),352,18,Cool);
        if (R.Page==45) Row(TEXT("Для записи пятака выйди из читки и подойди к столу у бокса."),352,18,Cool);
        if (!Mode.ChapterRole())
            Row(C.Role=='T' ? TEXT("Tab     Передай руль Царёву"):TEXT("Tab     Передай руль Утюгу"),395,22,Cool);
        else if (Play.NeedsRing())
        {
            using Buoy=PosadkaLifebuoy::Cast;
            using Motion=PosadkaLifebuoy::Phase;
            const auto& CastLine=Play.Ring;
            const double To=Buoy::Target(R.First(72));
            const bool Ready=CastLine.InReach(R.First(72));
            Row(CastLine.Now==Motion::Haul ? (CastLine.RangeM<To ?
                TEXT("Не добросил. Выбираю линь…"):TEXT("Перебросил. Выбираю линь…")) :
                CastLine.Now==Motion::Air ? TEXT("Круг летит. Держись!") :
                Ready ? TEXT("E     Бросить круг сейчас!") :
                TEXT("E     Брось круг, когда метка войдёт в светлую полосу"),395,21,Ready ? Cool:Paper);
            constexpr float Width=966.f;
            constexpr float Scale=Width/float(Buoy::FarM);
            const float BandLeft=X+46+Scale*float(To-Buoy::Reach);
            const float BandRight=X+46+Scale*float(To+Buoy::Reach);
            const float Mark=X+46+Scale*float(CastLine.Distance());
            const float Centre=Ready ? std::clamp(Mark,BandLeft,BandRight):Mark;
            const float Lift=CastLine.Now==Motion::Aim ? 0.f:12.f*float(CastLine.Elevation());
            Box(X+46,Y+449,Width,5,Muted);
            Box(BandLeft,Y+445,BandRight-BandLeft,13,Paper);
            Box(Centre-5,Y+438-Lift,10,27,Ready ? Cool:Warm);
            if (CastLine.Now==Motion::Aim)
                Row(FString::Printf(TEXT("До Утюга %.1f м     •     Дальность броска %.1f м"),To,CastLine.Distance()),475,18,Muted);
            else if (CastLine.Now==Motion::Air)
                Row(FString::Printf(TEXT("До Утюга %.1f м     •     До круга %.1f м     •     Высота %.1f м"),
                    To,CastLine.Travel(),CastLine.Elevation()),475,18,Muted);
            else
                Row(FString::Printf(TEXT("До Утюга %.1f м     •     До круга %.1f м     •     До броска %.1f с"),
                    To,CastLine.Travel(),.1*std::ceil(10.*(CastLine.HaulTime()-CastLine.Elapsed))),475,18,Muted);
        }
        else if (R.BeatTest())
        {
            if (!Play.Running())
                Row(R.Page==72 ? TEXT("Enter     Начать дубль без троса. По сигналу нажми E."):
                    TEXT("Enter     Начать дубль. Нажми E, когда загорится полоса."),395,21,Paper);
            else
            {
                Row(Play.Window() ? (R.Page==74 ? TEXT("E     Сейчас! Сгруппируйся!"):TEXT("E     Сейчас!")) :
                    TEXT("Жди сигнала…"),395,24,Cool);
                Box(X+36,Y+433,982,6,Muted);
                Box(X+36,Y+433,982.f*float(Play.Elapsed/CueEnd),6,Play.Window() ? Cool:Warm);
            }
        }
        else
        {
            if (R.Page==93) Row(TEXT("I    Закрыть журнал. На стоянке E. Царёв — вылет, Утюг — оцепление."),352,18,Cool);
            else if (R.Page==92) Row(UTF8_TO_TCHAR(Escape.Action()),352,19,Cool);
            else if (R.Page==91 && R.HasLawyerCall() && Play.Tape>=0.)
            {
                const int Slot=std::min(2,int((Play.Tape+1.e-6)/PosadkaPardon::Seconds));
                const auto Quote=PosadkaPardon::Cue(PosadkaPardon::Phase::Call,PosadkaPardon::OfferFirst+Slot,1,false,false,0);
                const FString Name=Quote.Actor==PosadkaPardon::Voice::Tsarev ? TEXT("Царёв"):TEXT("Черемных");
                Row(Name+TEXT("     ")+UTF8_TO_TCHAR(Quote.Text)+TEXT("     /     Enter   Стоп"),352,18,Cool);
            }
            else if (R.Page==91)
            {
                if (R.CanReply())
                    Row(UTF8_TO_TCHAR(Play.Reply.Prompt()),352,18,Play.Reply.Window() ? Paper:Cool);
                if (R.HasLawyerCall() && !Play.Reply.Active())
                    Row(TEXT("Enter     Проверить запись перед допросом"),R.CanReply() ? 374:352,17,Cool);
            }
            if (R.Page==82 && R.LotTape)
            {
                if (Play.Tape<0.) Row(TEXT("E     Сравнить запись из «Севера» со звуком за дверью"),352,18,Cool);
                else if (Play.Tape<PosadkaLot::Seconds)
                    Row(FString::Printf(TEXT("Вика     %s"),UTF8_TO_TCHAR(PosadkaLot::Cue(
                        PosadkaLot::Phase::After,0,false,false,true,2).Text)),352,18,Cool);
                else Row(TEXT("Кафе «Привал»     Тот же двойной звон ключа"),352,18,Cool);
            }
            if (R.Page==48)
                Row(!R.CoinTake ? TEXT("Чтобы назвать обоих со сцены, выйди из читки у эстрады."):
                    Play.Tape<0. ? TEXT("E     Послушать «Сдачу»      •      Назвать обоих можно только со сцены"):
                    TEXT("Утюг     Пятак и два стука у ворот"),352,18,Cool);
            if (R.Page==44 || R.Page==46)
            {
                if (Play.Tape<0.) Row(R.ShortCut ? TEXT("E     Послушать копию без Дюши"):TEXT("E     Послушать весь дубль"),352,18,Cool);
                else if (Play.Tape<2.) Row(TEXT("Вайпер     С неё за охрану. Потом ворота открою."),352,18,Cool);
                else Row(R.ShortCut ? TEXT("Пауза     Здесь Царёв убрал ответ Дюши."):TEXT("Дюша     Вайпер, я за свой бокс уже отдал."),352,18,Cool);
            }
            if (R.Page==12 && Mode.GarageTake.NoStage)
                Row(TEXT("Дубль не начался.    1, 2    Выбрать без съёмки      3    Повторить у гаража"),352,18,Warm);
            if (R.Page==30) Row(TEXT("E     Снова послушать запись Царёва"),352,18,Cool);
            for (int I=1;I<=Options.Count();++I)
            {
                if (R.Page==5 && Mode.Ditch.Called && I<3) continue;
                if (R.Page==7 && Mode.Gate.Missed && I==3) continue;
                const FString Key=Options.Count()==1 ? FString(TEXT("Enter")):FString::FromInt(I);
                const double D=Mode.ChapterDistance();
                const bool Locked=I==3 && Options.MapId && !(D>=0. && D<=45.);
                FString Text=Key+TEXT("     ")+UTF8_TO_TCHAR(Options.Label(I));
                if (R.Page==67 && I==2)
                {
                    Row(Text+TEXT("    ·    Только после замера на сходке"),359.f+float(I)*38,20,Muted);
                    continue;
                }
                if (R.Page==15 && I==3 && !Locked) Text+=TEXT("    ·    Встань за автобусом");
                if (Locked && D<0.) Text+=TEXT("    ·    Точка недоступна");
                else if (Locked) Text+=FString::Printf(TEXT("    ·    M   %s   %d м"),UTF8_TO_TCHAR(Options.Spot),FMath::RoundToInt32(D));
                Row(Text,359.f+float(I)*38,20,Locked ? Muted:Paper);
            }
        }
    }
    Row(Mode.ChapterWarning,514,17,Warm);
    Row(TEXT("I    К дороге      •      Tab    Смена героя      •      Backspace    Назад      •      M    Карта"),558,17,Muted);
}
