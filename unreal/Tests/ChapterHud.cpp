// Из unreal/ через bash Tests/ChapterHud.sh <временный каталог>.
// Проверка команд игрового HUD. Шрифты и растеризация Canvas требуют UE.
#include "PosadkaChapters.h"
#include "PosadkaLotCues.h"
#include "PosadkaCafe.h"
#include "PosadkaDebt.h"
#include "PosadkaFreight.h"
#include "PosadkaDitch.h"
#include "PosadkaGate.h"
#include "PosadkaSoundcheck.h"
#include "PosadkaBoxRide.h"
#include "PosadkaRow.h"
#include "PosadkaGarageTake.h"
#include "PosadkaEncore.h"
#include "PosadkaRiver.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaSmoke.h"
#include "PosadkaWard.h"
#include "PosadkaWestDrive.h"
#include "PosadkaStarlet.h"
#include "PosadkaStepsDisplay.h"
#include "PosadkaDelightsDisplay.h"
#include "PosadkaVerse.h"
#include "PosadkaBendSound.h"
#include "PosadkaFirstCamera.h"
namespace PosadkaLineup { constexpr int Torp=3; }
#include "PosadkaTwoKeys.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

using int32=int;
#define TEXT(x) (x)
#define UTF8_TO_TCHAR(x) (x)

// Карточки используют символы BMP. Len, Left и Mid в UE считают
// позиции в строке, а не байты UTF-8.
struct FString:std::string
{
    using std::string::string;
    FString(std::string s):std::string(std::move(s)) {}
    static bool Start(char c) {return (static_cast<unsigned char>(c)&0xc0)!=0x80;}
    bool IsEmpty() const {return empty();}
    int Len() const {return int(std::count_if(begin(),end(),Start));}
    size_t Offset(int index) const
    {
        assert(index>=0);
        for (size_t i=0;i<size();++i)
            if (Start(at(i)) && index--==0) return i;
        assert(index==0);
        return size();
    }
    char operator[](int i) const {return at(Offset(i));}
    FString Left(int n) const {return substr(0,Offset(n));}
    FString Mid(int i) const {return substr(Offset(i));}
    static FString FromInt(int n) {return std::to_string(n);}
    static FString Printf(const char* fmt,...) __attribute__((format(printf,1,2)));
};
FString FString::Printf(const char* fmt,...)
{
    char text[2048];
    va_list args;
    va_start(args,fmt);
    const int n=std::vsnprintf(text,sizeof(text),fmt,args);
    va_end(args);
    assert(n>=0 && n<int(sizeof(text)));
    return text;
}

namespace FMath {int RoundToInt32(double n) {return int(std::round(n));}}
using uint8=unsigned char;
struct FColor {uint8 r,g,b;};
struct FLinearColor
{
    static FLinearColor FromSRGBColor(FColor C){return {C.r/255.f,C.g/255.f,C.b/255.f,1.f};}
    static const FLinearColor Black;
    float r,g,b,a=1;
    bool operator==(const FLinearColor&) const=default;
};
inline const FLinearColor FLinearColor::Black{0,0,0};
struct APosadkaMode
{
    PosadkaBeat::Drive BeatRide;
    PosadkaSmoke::Yard AshYard;
    PosadkaWard::Rescue WardRun;
    PosadkaWest::Escape WestRun;
    PosadkaWest::Memory WestNote;
    PosadkaStarlet::Night Motel;
    bool MotelAccess=true;
    bool CanEnterStarlet() const {return MotelAccess;}
    PosadkaRiver::Visit River;
    PosadkaStory::Encore Remix;
    PosadkaChapters::GarageTake GarageTake;
    PosadkaRow::Visit RowScene;
    PosadkaBox::Run BoxRun;
    bool bBoxMenu=false;
    PosadkaSoundcheck::Set CheckSet;
    PosadkaGate::Visit Gate;
    PosadkaDitch::Search Ditch;
    PosadkaFreight::Trip Freight;
    PosadkaVerse::Recording Verse;
    PosadkaDebt::Session Debt;
    PosadkaCafe::Take Cafe;
    PosadkaCafe::Trip CafeRoad;
    PosadkaCafe::Ignition Starter;
    bool bCafeMenu=false,Walker=false;
    int CafeHandoff=0;
    int Variant=3;
    bool Steady=true;
    bool CanPassKey() const {return Steady;}
    PosadkaChapters::Rehearsal Chapters;
    PosadkaStory::Campaign Story;
    FString ChapterWarning;
    double Range=-1.;
    double ChapterDistance() const {return Range;}
    bool ChapterRole() const;
};

struct Rect
{
    float x,y,w,h;
    bool inside(Rect outer) const
    {
        return w>=0 && h>0 && x>=outer.x-.01f && x+w<=outer.x+outer.w+.01f &&
            y>=outer.y-.01f && y+h<=outer.y+outer.h+.01f;
    }
    bool overlaps(Rect p) const
    {
        return x<p.x+p.w && x+w>p.x && y<p.y+p.h && y+h>p.y;
    }
};
struct APosadkaHud
{
    struct Draw {Rect bounds; FLinearColor color; FString text;};
    Rect screen;
    std::vector<Draw> boxes,labels;
    bool Film=false;
    void BoxDirection(const APosadkaMode&,float);
    void DrawRiver(const APosadkaMode&,float,float);
    void RiverDirection(const APosadkaMode&,float);
    void BeatDirection(const APosadkaMode&,float);
    void AshDirection(const APosadkaMode&,float);
    void WardDirection(const APosadkaMode&,float);
    void WestDirection(const APosadkaMode&,float);
    void DelightsDirection(const APosadkaMode&,float,float,float);
    void StepsDirection(const APosadkaMode&,float,float,float);
    void StarletDirection(const APosadkaMode&,float);
    void DrawGarageTake(const APosadkaMode& Mode,float W,float H);
    void TakeDirection(const APosadkaMode& Mode,float Top);
    void DrawEncore(const APosadkaMode& Mode,float W,float H);
    void DrawRow(const APosadkaMode&,float,float);
    void RowDirection(const APosadkaMode&,float);
    void DrawBoxMenu(const APosadkaMode&,float,float);
    void GateDirection(const APosadkaMode&,float);
    void DrawGate(const APosadkaMode&,float,float);
    void DitchDirection(const APosadkaMode&,float);
    void DrawFreight(const APosadkaMode&,float,float);
    void FreightDirection(const APosadkaMode&,float,float,float);
    void DrawDebt(const APosadkaMode&,float,float);
    void DebtDirection(const APosadkaMode&,float);
    void DrawCafe(const APosadkaMode&,float,float);
    void CafeDirection(const APosadkaMode&,float);
    void DrawChapters(const APosadkaMode&,float,float);
    void Box(float x,float y,float w,float h,FLinearColor color)
    {
        const Rect b{x,y,w,h};
        // Ширина индикатора равна нулю на первом кадре.
        assert(b.inside(screen) && (Film || boxes.empty() || b.inside(boxes.front().bounds)));
        for (const auto& r:labels) assert(!r.bounds.overlaps(b));
        boxes.push_back({b,color,{}});
    }
    void Label(const FString& s,float x,float y,float size,FLinearColor color,float limit,bool middle=false)
    {
        if (s.empty()) return;
        const Rect b{x-(middle ? limit*.5f:0.f),y-size*.5f,limit,size};
        assert(limit>0 && !boxes.empty() && b.inside(Film ? screen:boxes.front().bounds));
        if (!Film) for (size_t i=1;i<boxes.size();++i) assert(!b.overlaps(boxes[i].bounds));
        for (const auto& r:labels) assert(!b.overlaps(r.bounds));
        labels.push_back({b,color,s});
    }
    const Draw* find(std::string_view needle) const
    {
        for (const auto& l:labels) if (l.text.find(needle)!=std::string::npos) return &l;
        return nullptr;
    }
};
#include "ChapterHud.inl"

namespace
{
using namespace PosadkaChapters;
using PosadkaStory::Hero;
struct Coverage
{
    std::set<int> pages,third,optional,finals,timed;
    int renders=0,locked=0,wrongHero=0;
};
void Draw(const APosadkaMode& m,int width,int height,Coverage& seen)
{
    const float unit=std::min(width/1280.f,height/720.f);
    APosadkaHud hud{{0,0,width/unit,height/unit},{},{}};
    hud.DrawChapters(m,hud.screen.w,hud.screen.h);
    ++seen.renders;
    const auto& run=m.Chapters;
    const auto& r=run.Book;
    assert(hud.boxes.size()>=4 && !hud.labels.empty());
    const auto& head=hud.labels.front().text;
    assert(head.find(PosadkaStory::Name(m.Story.Lead))!=std::string::npos);
    assert(head.find("$"+std::to_string(r.History().GarageDollars))!=std::string::npos);
    assert(hud.find("Backspace") && (m.ChapterWarning.empty() || hud.find(m.ChapterWarning)));
    assert(std::abs(hud.boxes[3].bounds.w/hud.boxes[2].bounds.w-float(r.Page)/std::size(Cards))<1.e-6);
    if (const auto end=r.Result())
    {
        seen.finals.insert(int(end->Id));
        assert(hud.find(Title(end->Id)) && hud.find(Epilogue(*end)) && hud.find(r.Place()));
        assert(hud.find(end->Adapted ? "Предварительная ветка":"Эпилог"));
        assert(hud.boxes.size()==4);
        return;
    }

    const auto& c=Cards[r.Page];
    seen.pages.insert(r.Page);
    assert(bool(hud.find("В читке оттиска не будет"))==(r.Page==39));
    if ((r.Page==44 || r.Page==46) && m.ChapterRole())
    {
        if (run.Tape<0.) assert(hud.find(r.ShortCut ? "Послушать копию без Дюши":"Послушать весь дубль"));
        else if (run.Tape<2.) assert(hud.find("Вайпер     С неё за охрану"));
        else assert(hud.find(r.ShortCut ? "Пауза     Здесь":"Дюша     Вайпер"));
    }
    assert(bool(hud.find("Для сравнения дорожек"))==(r.Page==64));
    assert(bool(hud.find("заверить лист"))==(r.Page==49));
    const bool saved=r.Page==54 && r.Waiver && !r.BusCall();
    const bool offer=r.Page==91 && r.HasLawyerCall();
    assert(hud.find(c.Name) && hud.find(saved ? "показывать ли Вике":offer ? "Потребуй защиты для Царёва":c.Action) && hud.find(r.Place()));
    assert(hud.find(c.Chapter==0 ? "ПРОЛОГ":c.Chapter==6 ? "ФИНАЛ":"ГЛАВА"));
    if (*r.Recall()) assert(hud.find(r.Recall()));
    // Обе строки сцены вместе должны воспроизвести исходный текст без потерь.
    const auto& lines=hud.labels;
    assert(lines.size()>5);
    const FString beat=c.Beat;
    if (saved) assert(hud.find("предъяви оттиск") && hud.find("50 тысяч"));
    else if (r.Page==52 && r.HallOffer())
    {
        assert(hud.find(r.CoinMix() ? "авторов «Сдачи»":"концерта по заявкам"));
        assert(hud.find("инструмент"));
    }
    else if (beat.Len()>80) assert(lines[4].text+" "+lines[5].text==beat);
    else assert(lines[4].text==beat);
    const auto opts=r.OptionsNow();
    const bool role=c.Role=='B' || c.Role==(m.Story.Lead==Hero::Tsarev ? 'T':'U');
    assert(role==m.ChapterRole());
    if (!role)
    {
        ++seen.wrongHero;
        assert(hud.find(c.Role=='U' ? "Передай руль Утюгу":"Передай руль Царёву"));
        assert(!hud.find("Начать дубль") && !hud.find("Сейчас!"));
        for (const auto& l:lines)
            for (auto key:{"1     ","2     ","3     ","Enter     "}) assert(!l.text.starts_with(key));
        return;
    }

    assert(!hud.find("Передай руль"));
    if (offer && run.Tape>=0.)
    {
        assert(hud.find("Стоп") && !hud.find(run.Reply.Prompt()));
        assert(hud.find(run.Tape<3. ? "Диск в обмен":run.Tape<6. ? "Там две фамилии":"Обе. В окошко"));
    }
    else if (r.Page==91)
    {
        if (r.CanReply()) assert(hud.find(run.Reply.Prompt()));
        assert(bool(hud.find("Проверить запись"))==(offer && !run.Reply.Active()));
    }
    if (r.Page==82 && r.LotTape)
        assert(hud.find(run.Tape<0. ? "Сравнить запись":run.Tape<2.8 ? "Антона — Вите":"двойной звон"));
    if (r.Page==48)
        assert(hud.find(run.Tape>=0. ? "Пятак и два стука":r.CoinTake ? "Назвать обоих":"назвать обоих"));
    if (r.Page==75)
    {
        assert(hud.find(r.First(74) ? "Утюг держится на воде":run.NeedsRing() ? "Плечо повреждено":"Утюг в круге"));
        if (run.NeedsRing())
        {
            assert(hud.boxes.size()==7 && hud.find("До Утюга"));
            for (const auto& l:lines)
                for (auto key:{"1     ","2     ","Enter     "}) assert(!l.text.starts_with(key));
            const auto& band=hud.boxes[5].bounds;
            const auto& pin=hud.boxes[6].bounds;
            const auto centre=pin.x+.5f*pin.w;
            if (run.Ring.Now==PosadkaLifebuoy::Phase::Aim)
            {
                const bool in=centre>=band.x && centre<=band.x+band.w;
                assert(in==bool(hud.find("Бросить круг сейчас")));
                assert(in==run.Ring.InReach(r.First(72)));
            }
            else
            {
                const bool flying=run.Ring.Now==PosadkaLifebuoy::Phase::Air;
                assert(hud.find(flying ? "летит":"Выбираю линь"));
                assert(hud.find(flying ? "Высота":"До броска"));
                assert(!hud.find("До броска 0.0 с"));
                assert(std::abs(pin.y-band.y+7.f+12.f*float(run.Ring.Elevation()))<.001f);
            }
            return;
        }
    }
    if (r.BeatTest())
    {
        if (r.Page==72)
        {
            assert(hud.find("В ангар за Утюга"));
            assert(bool(hud.find("Талон даёт фору"))==r.FlightStub);
            assert(bool(hud.find("Канал найден"))==(!r.FlightStub && r.RadioMark));
            assert(bool(hud.find("дубль без троса"))==!run.Running());
        }
        seen.timed.insert(r.Page);
        if (!run.Running()) assert(hud.find("Начать дубль") && hud.boxes.size()==4);
        else
        {
            assert(hud.find(run.Window() ? "Сейчас!":"Жди сигнала") && hud.boxes.size()==6);
            const auto& progress=hud.boxes[5];
            assert(progress.bounds.inside(hud.boxes[4].bounds));
            assert(std::abs(progress.bounds.w/hud.boxes[4].bounds.w-run.Elapsed/1.45)<1.e-6);
            assert((progress.color==hud.boxes[1].color)==run.Window());
        }
        return;
    }

    for (int i=1;i<=opts.Count();++i)
    {
        const std::string key=opts.Count()==1 ? "Enter":std::to_string(i);
        const auto* line=hud.find(key+"     "+opts.Label(i));
        assert(line);
        if (r.Page==67 && i==2)
            assert(hud.find("Только после замера") && line->color==hud.boxes[2].color);
        if (i!=3) continue;
        seen.third.insert(r.Page);
        const bool locked=opts.MapId && !(m.Range>=0. && m.Range<=45.);
        if (opts.MapId) seen.optional.insert(r.Page);
        assert((line->color==hud.boxes[2].color)==locked);
        if (locked)
        {
            ++seen.locked;
            if (m.Range<0.) assert(hud.find("Точка недоступна") && !hud.find("-1 м"));
            else assert(hud.find(opts.Spot) && hud.find(std::to_string(int(std::round(m.Range)))+" м"));
        }
    }
    if (opts.Count()<3) for (const auto& l:lines) assert(!l.text.starts_with("3     "));
}

// Четыре маршрута охватывают разрыв дружбы, нехватку денег, жестокость
// и спасение обоих. Последние два решения перебираем во всех сочетаниях.
void Check(int w,int h,Coverage& seen)
{
    APosadkaMode m;
    m.Chapters.Open=true;
    const auto show=[&]()
    {
        for (auto who:{Hero::Tsarev,Hero::Utyug})
        {
            m.Story.Lead=who;
            m.ChapterWarning=who==Hero::Utyug ? "Журнал изменился. Дальше без записи.":"";
            Draw(m,w,h,seen);
        }
    };
    auto& r=m.Chapters.Book;
    while (r.Page<79) assert(r.Record(1,true));
    r.RailMark=true;show();
    assert(r.Record(3,true));show();
    while (r.Page<91) assert(r.Record(1,true));
    auto& Tap=m.Chapters.Reply;
    for (auto Phase:{WallReply::State::Idle,WallReply::State::Example,WallReply::State::Ready,
                     WallReply::State::First,WallReply::State::Matched,WallReply::State::Miss})
        for (double T:{0.,.25,.37,.51}) {Tap.Now=Phase;Tap.T=T;show();}
    Tap={};r.PardonClock=true;
    for (bool Mark:{true,false})
    {
        r.RailMark=Mark;
        for (double T:{-1.,0.,2.999,3.,5.999,6.,8.999}) {m.Chapters.Tape=T;show();}
    }
    m.Chapters.Tape=-1.;r={};
    while (r.Page<82)
    {
        const int N=r.Page;
        assert(r.Record(N==77 ? 2:1,true));
        if (N==77) r.LotTape=true;
    }
    for (double T:{-1.,0.,2.799,2.8,3.99}) {m.Chapters.Tape=T;show();}
    m.Chapters.Tape=-1.;
    assert(r.Record(3,true));show();r={};
    // Подсказки №69 и №71 не должны скрывать маршрут и цену пропуска сцены.
    for (bool Stub:{false,true}) for (bool Tuned:{false,true})
    {
        while (r.Page<72) assert(r.Record(1,true));
        r.FlightStub=Stub;r.RadioMark=Tuned;
        show();
        for (int Strap:{1,2}) for (int Hit:{1,2})
        {
            auto Before=r;
            assert(r.Record(Hit,true));r.TowStrap=Strap;
            assert(r.Record(1,true) && r.Record(2,true));
            show();
            auto& cast=m.Chapters.Ring;
            using Buoy=PosadkaLifebuoy::Cast;
            for (double sign:{-1.,1.}) for (double delta:{-.0001,0.,.0001})
            {
                const double at=Buoy::Target(r.First(72))+sign*(Buoy::Reach+delta);
                const double angle=std::acos(1.-2.*(at-Buoy::NearM)/(Buoy::FarM-Buoy::NearM));
                cast.Elapsed=Buoy::Period*angle/(2.*std::acos(-1.));
                assert(cast.InReach(r.First(72))==(delta<=0.));
                show();
                cast.Elapsed=Buoy::Period-cast.Elapsed;
                show();
            }
            cast={};
            for (int i=0;i<190;++i)
            {
                cast.Advance(1./30.,i==0,r.First(72));
                show();
            }
            for (int i=0;i<180 && !cast.InReach(r.First(72));++i) cast.Advance(1./30.,false,r.First(72));
            assert(cast.InReach(r.First(72)));
            cast.Advance(1./30.,true,r.First(72));
            for (int i=0;i<30;++i) cast.Advance(1./30.,false,r.First(72));
            assert(cast.Caught());
            show();cast={};
            assert(r.Record(r.OptionsNow().Count(),true));
            show();
            r=Before;
        }
        r={};
    }
    // У обеих ролей в кинозале один итог. Старый «3» тоже означает дуэт.
    while (r.Page<62) assert(r.Record(1,true));
    assert(r.Record(1,true));r.TicketStub=true;
    std::set<std::string> Echoes;
    for (int Pick:{1,2,3}) for (bool Shared:{false,true})
    {
        assert(r.Record(Pick,true));
        r.SharedMic=Shared;
        assert(r.Decode(r.Encode()) && r.Page==64 && *r.Recall());
        Echoes.insert(r.Recall());show();
        assert(r.Undo() && !r.SharedMic && r.TicketStub);
    }
    assert(Echoes.size()==5);
    r={};
    // Путь через просьбы зала не должен требовать записи пятака.
    for (bool coin:{false,true})
    {
        while (r.Page<48)
        {
            const int n=r.Page;
            assert(r.Record(n==42 ? 2:1,true));
            if (n==45) r.CoinTake=coin;
        }
        show();
        if (coin) {m.Chapters.Tape=0.;show();m.Chapters.Tape=-1.;}
        assert(r.Record(coin ? 2:1,true));
        r.BothNamed=true;
        show();
        assert(r.Record(3,true));
        show();
        assert(r.Record(coin ? 2:1,true));
        show();
        assert(r.Record(coin ? 3:1,true) && r.HallOffer());
        show();
        assert(r.Record(3,true));
        show();
        r={};
    }
    // Отдельно проходим путь со скрытыми голосами, письмом и контактом с переезда.
    while (r.Page<80)
    {
        if (r.Page>=39) show();
        if (r.Page==44 || r.Page==46)
        {
            for (double t:{0.,2.}) {m.Chapters.Tape=t;show();}
            m.Chapters.Tape=-1.;
        }
        const int n=r.Page;
        assert(r.Record(n==42 || n==46 || n==78 ? 3:1,true));
        if (n==40) r.MaskedVoices=true;
        if (n==41) r.JointCall=true;
        if (n==43) r.ShortCut=true;
    }
    for (int path=0;path<4;++path)
    {
        r={};
        while (r.Page<FinaleIndex)
        {
            const auto opts=r.OptionsNow();
            m.Range=45.;
            show();
            if (r.Page==54)
            {
                r.Waiver=true;
                show();
                r.Waiver=false;
            }
            if (r.Page==44 || r.Page==46)
            {
                for (double t:{0.,2.}) {m.Chapters.Tape=t;show();}
                m.Chapters.Tape=-1.;
            }
            if (opts.MapId) for (double d:{-1.,0.,45.01,19037.})
            {
                m.Range=d;
                show();
            }
            if (r.BeatTest())
            {
                for (double t:{0.,.64,.65,1.449})
                {
                    m.Chapters.Elapsed=t;
                    show();
                }
                m.Chapters.Elapsed=-1.;
            }
            int pick=1;
            if (path==1) pick=std::min(opts.Count(),2);
            if (path==2 && r.Page==26) pick=2;
            if (path==3 && (r.Page==18 || r.Page==32 || r.Page==53 || r.Page==59 || r.Page==71)) pick=2;
            else if (path==3 && opts.Count()==3) pick=3;
            assert(r.Record(pick,true));
        }
        show();
        const auto convoy=r;
        for (int pick:{1,2})
        {
            r=convoy;
            assert(r.Record(pick,false));
            show();
            const auto last=r;
            for (int branch=1;branch<=last.OptionsNow().Count();++branch)
            {
                r=last;
                assert(r.Record(branch,false) && r.Result());
                show();
            }
        }
    }
}
}

void CafeChecks(int Width,int Height)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    const auto Draw=[&](const APosadkaMode& M,bool Film)
    {
        APosadkaHud Hud{Screen,{},{},Film};
        if (Film) Hud.DrawCafe(M,Screen.w,Screen.h); else Hud.CafeDirection(M,145);
        return Hud;
    };
    APosadkaMode M;
    M.bCafeMenu=true;
    assert(Draw(M,true).find("Записать для него"));
    M.bCafeMenu=false;
    int Count=0;
    M.Story.Lead=Hero::Utyug;
    M.Range=45.;
    for (int Pick:{1,2,3})
    {
        M.CafeHandoff=Pick;
        const auto H=Draw(M,false);
        assert(H.find("Tab   Повторить передачу Царёву") && H.find("Backspace"));
        assert(!H.find("Начать сцену") && !H.find("читке"));
        ++Count;
    }
    M.CafeHandoff=0;
    assert(Draw(M,false).find("Начать сцену"));
    for (bool Return:{false,true}) for (int Pick:{1,2,3}) for (bool Hit:{false,true})
    {
        for (int I=0;I<300;++I)
        {
            M.Cafe={true,Return,false,Hit && I>=82,Pick,I/30.};
            auto H=Draw(M,true);
            assert(H.find("Backspace") && H.find("Повтор"));
            assert(bool(H.find(M.Cafe.Action()))==M.Cafe.Window());
            if (*M.Cafe.Subtitle()) assert(H.find(M.Cafe.Subtitle()));
            ++Count;
        }
    }
    M.Cafe={};
    for (int P=0;P<4;++P) for (double D:{-1.,0.,35.,35.01,45.,45.01,4200.})
        for (auto Driver:{Hero::Utyug,Hero::Tsarev})
        {
            M.CafeRoad.Next=static_cast<PosadkaCafe::Stop>(P);
            M.Story.Lead=Driver;
            M.Range=D;
            M.ChapterWarning=D==0. ? "Журнал изменился":"";
            auto H=Draw(M,false);
            assert(H.find(P ? "Backspace":"читке"));
            if (D<0) assert(H.find("недоступна"));
            else if (D>(P ? 35.:45.)) assert(H.find("отметку"));
            else if ((P==0 || P==2)!=(Driver==Hero::Utyug)) assert(H.find("Tab"));
            else assert(H.find("E"));
            ++Count;
        }
    M.Story.Lead=Hero::Utyug;
    M.CafeRoad.Next=PosadkaCafe::Stop::Lot;
    M.Range=0.;
    for (bool Paid:{false,true}) for (double T:{.5,.75,1.1,1.6})
    {
        M.Starter={T,Paid,false};
        assert(Draw(M,false).find(M.Starter.Window() ? "Отпусти":"Держи"));
        ++Count;
    }
    std::printf("Cafe HUD %dx%d %d checks\n",Width,Height,Count+1);
}

#include "DebtPanel.inl"
#include "LifebuoyPanels.inl"
#include "OfferPanels.inl"
#include "BendHud.inl"
#include "FreightPanel.inl"
#include "DitchPanel.inl"
#include "GatePanel.inl"
#include "BoxPanel.inl"
#include "RowPanel.inl"
#include "GarageTakePanel.inl"
#include "RiverPanel.inl"
#include "BeatPanels.inl"
#include "SmokePanels.inl"
#include "WardPanels.inl"
#include "WestPanels.inl"
#include "StarletPanels.inl"
#include "StepsPanels.inl"

void DelightsPanels(int W,int H)
{
    const float Scale=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Scale,H/Scale};
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    while (B.Page<30) assert(B.Record(1,true));
    auto& V=M.Motel.Show;
    const auto Paint=[&]()
    {
        APosadkaHud Hud{Screen,{},{},V.Active()};
        Hud.DelightsDirection(M,145.f,Screen.w,Screen.h);
        return Hud;
    };
    M.Story.Lead=Hero::Tsarev;
    assert(Paint().find("Утюгу"));
    M.Story.Lead=Hero::Utyug;
    M.Variant=0;
    assert(Paint().find("Читырку"));
    M.Variant=PosadkaLineup::Torp;
    M.MotelAccess=false;
    assert(Paint().find("Остановись"));
    M.MotelAccess=true;
    M.ChapterWarning="Журнал изменился. Дальше без записи.";
    assert(Paint().find("Дилайтс") && Paint().find(M.ChapterWarning));
    V.Begin(B);
    assert(Paint().find("ВИКИ") && Paint().find(M.ChapterWarning));
    using PosadkaDelights::Phase;
    V.Cut(Phase::Ready);
    assert(Paint().find("Запусти") && Paint().find("шестую"));
    V.Cut(Phase::Show);
    V.T=.92;
    assert(Paint().find("СЕЙЧАС"));
    V.Advance(1./60.,{true});
    assert(Paint().find("Точно") && !Paint().find("СЕЙЧАС"));
    V.Cut(Phase::Choose);
    assert(Paint().find("Повторить") && !Paint().find("Соло Леры"));
    V.Together=true;V.Hits=0x27;
    assert(Paint().find("Соло Леры"));
    V.Advance(1./60.,{false,3});
    assert(Paint().find("УТЮГ"));
    V.Cut(Phase::Review);
    assert(Paint().find("Подтвердить") && Paint().find("прачечной"));
}

int main(int argc,char** argv)
{
    if (argc==3 && std::string_view(argv[1])=="--bend") {BendPlayback(argv[2]);return 0;}
    assert(argc<=6);
    if (argc>=3) LifebuoyPanels(argv[2]);
    if (argc>=4) OfferPanels(argv[3]);
    if (argc>=5) BendPanels(argv[4]);
    for (auto [w,h]:{std::pair{1280,720},{1024,768},{1920,1080},{2560,1080},{3840,1080}})
    {
        BendChecks(w,h);
        CafeChecks(w,h);
        FreightChecks(w,h);
        DitchChecks(w,h);
        GateChecks(w,h);
        BoxChecks(w,h);
        RowChecks(w,h);
        GarageTakeChecks(w,h,argc==6 ? argv[5]:nullptr);
        BeatPanels(w,h);
        SmokePanels(w,h);
        WardPanels(w,h);
        WestPanels(w,h);
        StarletPanels(w,h);
        StepsPanels(w,h);
        DelightsPanels(w,h);
        RiverPanels(w,h);
        DebtChecks(w,h,argc>=2 ? argv[1]:nullptr);
        Coverage c;
        Check(w,h,c);
        assert(c.pages.size()==std::size(Cards) && c.timed.size()==5 && c.finals.size()==10);
        assert(c.wrongHero && c.locked && c.optional.size()==11);
        for (int i:{19,20,34,42,44,46,49,50,51,78,31,33,37,38,52,54,68,76,81,89,91,93}) assert(c.third.count(i));
        std::printf("%dx%d layouts=%d pages=%zu qte=%zu endings=%zu third=%zu locked=%d handovers=%d\n",
                    w,h,c.renders,c.pages.size(),c.timed.size(),c.finals.size(),c.third.size(),c.locked,c.wrongHero);
    }
}
