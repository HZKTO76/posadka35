#include <string_view>
#include "Idle.inl"
#include "Gaze.inl"
// В свободном городе Утюг подходит к ожидающему Царёву и передаёт ему управление.
// Тревога может прервать разговор на любой реплике.
void CheckStreetReferences()
{
    using PosadkaStory::Hero;
    int Runs=0,Skipped=0;
    for (int Hz:{30,60,120}) for (int Site:{0,1,2,3}) for (int End:{1,4,6,-1,-2})
    {
        const bool Garage=Site==2,Club=Site==0,Shop=Site==1;
        if (End<0 && !Club && !Shop) continue;
        APosadkaMode M;
        M.bStory=End==-1;M.bFreeDuo=!M.bStory;
        M.bChapters=End==-2;
        if (M.bChapters) M.Chapters.Book.Page=59;
        M.Story.Lead=Hero::Utyug;
        M.A.Hero->bPartner=true;
        M.A.Here.X=1800.;M.B.Here.X=0.;
        M.Level.Hidden=true;
        M.Weather.Rain.Wet=Garage ? .5:0.;
        M.Downtime.Town.Points[Site].Valid=true;
        M.Downtime.Seed(875);
        const int Beat=Shop ? 1:Club ? 4:Garage ? 5:0;
        const float Dt=1.f/Hz;
        const auto& Action=M.Downtime.LastAction();
        int I=0;
        for (;I<600*Hz;++I)
        {
            M.TickReunion(Dt,false);
            if (I>=90*Hz && Action.Playing() && Action.Beat==Beat && Action.Elapsed>=.5) break;
        }
        assert(I<600*Hz && M.B.Hero->ActiveBeat()==Beat && !Action.Start.Utug);
        assert(Action.Start.ByCar && Action.Start.Rain==Garage);
        const auto Entry=Action.Elapsed;
        M.A.Here.X=232.;
        M.Level.Hidden=false;
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(Shot.Active() && Shot.Pair && Shot.Beat==Beat && Shot.Entry==Entry);
        assert(M.User.Pawn==&M.B && M.Walker==&M.B && M.Story.Lead==Hero::Tsarev);
        assert(!M.B.Hero->bPartner && M.A.Hero->bPartner);
        assert(Shot.Opening && Shot.Answer);
        const bool Bass=Shot.Detail==PosadkaReunion::Aside::ClubBass;
        assert(Bass==(Club && End>0));
        assert((Shot.Detail==PosadkaReunion::Aside::ShopTreat)==(Shop && End>0));
        if (End<0)
        {
            assert(std::string_view(Shot.Opening)==(Shop ? "Знаешь, чем тут руки грели до нас?":"Я эту сбивку со школы помню."));
            ++Skipped;
            continue;
        }
        assert(std::string_view(Shot.Opening)==(Shop ? "Каспер взял две шаурмы. Одну нам.":Club ? "Бас на двойке, а багажник сам открылся.":
            Garage ? "Утюг, тебе там нормально?":"Часы в Читырке сошлись с вокзальными."));
        assert(std::string_view(Shot.Answer)==(Shop ? "Ничоси! Это точно наш Каспер?":Club ? "Как тебе такое, Илон Маск?":
            Garage ? "Норма-а-ально. У меня в кедах Кубена.":"Вот это поворот! Там тоже встали?"));
        const auto Saved=M.Story.Encode();
        FMinimalViewInfo View;
        for (int Frame=0;Frame<End*Hz;++Frame)
        {
            const bool Reply=Frame>=3*Hz;
            assert(Shot.Active() && Shot.Reply()==Reply && Shot.SpeakerUtug()==Reply);
            assert(Shot.Words()==(Reply ? Shot.Answer:Shot.Opening));
            assert(M.B.MomentCamera(View));
            if (End<6 && Frame+1==End*Hz) M.Pursuit.Stars=1;
            M.TickReunion(Dt,false);
        }
        assert(!Shot.Active() && !Shot.Opening && !Shot.Answer && !M.B.MomentCamera(View));
        assert(M.B.Hero->ActiveBeat()<0 && M.A.Hero->ActiveBeat()<0);
        assert(M.B.Hero->Pose->Line==PosadkaFace::Cue{} && M.A.Hero->Pose->Line==PosadkaFace::Cue{});
        assert(M.User.Pawn==M.Walker && M.Story.Lead==Hero::Tsarev);
        assert(Saved==M.Story.Encode());
        ++Runs;
    }
    assert(Runs==36 && Skipped==12);
    std::printf("%d street exchanges: free duo, station, shop, club, garage, both lines, pursuit and release OK, %d story exclusions\n",Runs,Skipped);
}

// Встреча у ворот. В одном случае Утюг уже жестикулирует, в другом
// идёт за Царёвым и начинает жест только при передаче управления.
void CheckGarageJack()
{
    using PosadkaReunion::Aside;
    using PosadkaStory::Hero;
    constexpr std::string_view Opening="Вжух! И у нас пневма.",Answer="Домкрат верни, волшебник.";
    int Runs=0,Skipped=0;
    for (int Hz:{30,60,120})
    {
        const float Dt=1.f/Hz;
        const auto Meet=[&](APosadkaMode& M,int Frames)
        {
            M.Level.Hidden=true;
            M.Companion->Follow=true;
            for (int I=0;I<Frames;++I) M.TickReunion(Dt,false);
            assert(!M.Reunion.Now().Active() && M.Downtime.LastAction().Beat<0);
            M.Level.Hidden=false;
            M.Pass();
        };
        for (bool Idle:{false,true}) for (int End:{1,4,6,-4})
        {
            APosadkaMode M;
            M.bStory=false;M.bFreeDuo=true;
            M.Downtime.Town.Points[2].Valid=true;
            M.B.Here.X=232.;
            assert(M.Story.Lead==Hero::Tsarev && M.User.Pawn==&M.A);
            double Entry=0.;
            if (Idle)
            {
                M.Level.Hidden=true;
                M.Downtime.Seed(875);
                const auto& Action=M.Downtime.LastAction();
                int I=0;
                for (;I<600*Hz;++I)
                {
                    M.TickReunion(Dt,false);
                    if (I>=90*Hz && Action.Playing() && Action.Beat==2 && Action.Elapsed>=.5) break;
                }
                assert(I<600*Hz && Action.Start.Utug && Action.Start.ByCar && M.B.Hero->ActiveBeat()==2);
                Entry=Action.Elapsed;
                M.Level.Hidden=false;
                M.Pass();
            }
            else Meet(M,90*Hz);
            const auto& Shot=M.Reunion.Now();
            assert(Shot.Pair && Shot.Utug && Shot.Beat==2 && Shot.Entry==Entry);
            assert(Shot.Detail==Aside::GarageJack && !Shot.DroppedCar && Shot.Duration()==6.);
            assert(M.B.Hero->Pose->MomentTime==float(Entry) && M.B.Hero->bPartner && !M.A.Hero->bPartner);
            const auto Saved=M.Story.Encode();
            FMinimalViewInfo View;
            for (int Frame=0;Frame<std::abs(End)*Hz;++Frame)
            {
                const bool Reply=Frame>=3*Hz;
                assert(Shot.Active() && Shot.Reply()==Reply && Shot.SpeakerUtug()!=Reply);
                assert(Shot.Words() && Shot.Words()==(Reply ? Answer:Opening));
                assert(M.Story.Lead==Hero::Utyug && M.Walker==&M.B && M.User.Pawn==M.Walker);
                assert(M.B.MomentCamera(View) && (Reply ? View.Location.Y<0.:View.Location.Y>0.));
                const auto& Utug=M.B.Hero->Pose->Line;
                const auto& Tsarev=M.A.Hero->Pose->Line;
                assert(!(Reply ? Utug:Tsarev).Jaw);
                if (Frame==Hz*3/4) assert(Utug.Brow>.6f);
                if (Frame==2*Hz) assert(Tsarev.Squint>.3f && Tsarev.Brow<-.3f);
                if (Frame==7*Hz/2) assert(Utug.Tension>.15f && Tsarev.Brow>.4f);
                if (Frame==21*Hz/4) assert(Utug.Smile>.6f && Tsarev.Smile>.3f);
                if (Frame+1==std::abs(End)*Hz && End!=6)
                {
                    if (End<0) M.User.Key=EKeys::W;
                    else M.Pursuit.Stars=1;
                }
                M.TickReunion(Dt,false);
            }
            assert(!Shot.Active() && !Shot.Opening && !Shot.Answer && Shot.Detail==Aside::None);
            assert(!M.B.MomentCamera(View) && !M.B.bMomentVisible && !M.B.Hero->Seen);
            assert(M.A.Hero->ActiveBeat()<0 && M.B.Hero->ActiveBeat()<0);
            assert(M.A.Hero->Pose->Line==PosadkaFace::Cue{} && M.B.Hero->Pose->Line==PosadkaFace::Cue{});
            assert(M.User.Pawn==&M.B && M.Walker==&M.B && M.Story.Encode()==Saved);
            assert(M.A.Here.X==0. && M.B.Here.X==232.);
            // Пропускаем другой жест, чтобы повтор не скрывался запретом соседних одинаковых жестов.
            M.User.Key=EKeys::None;M.Pursuit.Stars=0;
            Meet(M,90*Hz);
            assert(Shot.Pair && !Shot.Utug && Shot.Beat!=2);
            for (int I=0;I<6*Hz;++I) M.TickReunion(Dt,false);
            Meet(M,90*Hz);
            assert(Shot.Pair && Shot.Utug && Shot.Beat==2 && Shot.Detail==Aside::None);
            assert(Shot.Opening && Shot.Answer && Shot.Opening!=Opening && Shot.Answer!=Answer);
            ++Runs;
        }
        enum class Skip {Early,Story,Chapter,Night,Rain,NoCar,Street,Reverse};
        for (Skip Why:{Skip::Early,Skip::Story,Skip::Chapter,Skip::Night,Skip::Rain,Skip::NoCar,Skip::Street,Skip::Reverse})
        {
            APosadkaMode M;
            M.bStory=Why==Skip::Story;M.bFreeDuo=!M.bStory;
            M.bChapters=Why==Skip::Chapter;M.Chapters.Book.Page=62;
            M.Downtime.Town.Points[2].Valid=Why!=Skip::Street;
            M.B.Here.X=232.;
            if (Why==Skip::Reverse) M.Story.Lead=Hero::Utyug;
            if (Why==Skip::NoCar) M.Car->Here.X=832.;
            if (Why==Skip::Night) M.Weather.Lamps=1.;
            if (Why==Skip::Rain) M.Weather.Rain.Wet=.5;
            Meet(M,90*Hz-int(Why==Skip::Early));
            const auto& Shot=M.Reunion.Now();
            if (Why==Skip::Early) assert(!Shot.Active());
            else
            {
                assert(Shot.Pair && Shot.Beat==2 && Shot.Detail!=Aside::GarageJack);
                assert(Shot.Opening && Shot.Answer && Shot.Opening!=Opening && Shot.Answer!=Answer);
                assert(Shot.DroppedCar==(Why==Skip::Night));
                if (Shot.DroppedCar)
                {
                    assert(std::string_view(Shot.Opening)=="Царёв, ты спишь? Мы тут всё уронили.");
                    assert(std::string_view(Shot.Answer)=="Читырку тоже? Ниже уже некуда.");
                }
            }
            ++Skipped;
        }
    }
    assert(Runs==24 && Skipped==24);
    std::printf("%d garage jack exchanges: both speakers, possession, pursuit, movement and no replay OK, %d exclusions\n",Runs,Skipped);
}

// Вокзал и привокзальная площадь. Меняем обстановку после начала
// жеста, чтобы адаптер повторно проверил её при передаче управления.
void CheckStationTicket()
{
    using PosadkaReunion::Aside;
    using PosadkaStory::Hero;
    enum class Case {Finish,Chase,Move,Turn,Story,Chapter,Rain,Night,Far,Car,Street,Hidden};
    int Runs=0,Skipped=0;
    for (int Hz:{30,60,120}) for (int Site:{3,4})
    for (Case Why:{Case::Finish,Case::Chase,Case::Move,Case::Turn,Case::Story,Case::Chapter,
                   Case::Rain,Case::Night,Case::Far,Case::Car,Case::Street,Case::Hidden})
    {
        const float Dt=1.f/Hz;
        APosadkaMode M;
        M.bStory=false;M.bFreeDuo=true;
        M.Level.Hidden=true;M.B.Here.X=232.;
        M.Downtime.Town.Points[Site].Valid=true;
        M.Downtime.Seed(875);
        for (int I=0;I<385*Hz/2;++I) M.TickReunion(Dt,false);
        const auto& Action=M.Downtime.LastAction();
        assert(Action.Start.Utug && Action.Playing() && Action.Beat==0 && std::abs(Action.Elapsed-.5)<.0001);
        M.Level.Hidden=Why==Case::Hidden;
        M.Downtime.Town.Points[Site].Valid=Why!=Case::Street;
        M.bStory=Why==Case::Story;M.bFreeDuo=!M.bStory;
        M.bChapters=Why==Case::Chapter;M.Chapters.Book.Page=63;
        if (Why==Case::Rain) M.Weather.Rain.Wet=.5;
        if (Why==Case::Night) M.Weather.Lamps=1.;
        if (Why==Case::Far) M.A.Here.X=-269.;
        if (Why==Case::Car) M.Car->Here.X=832.;
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(Shot.Active() && Shot.Utug && Shot.Beat==0);
        if (Why>=Case::Story)
        {
            assert(Shot.Detail==Aside::None && Shot.Pair==(Why!=Case::Far && Why!=Case::Hidden));
            ++Skipped;
            continue;
        }
        assert(Shot.Pair && Shot.Detail==Aside::StationTicket);
        assert(std::string_view(Shot.Opening)=="До поезда полминуты. Я — скорость!");
        assert(std::string_view(Shot.Answer)=="Ты дату глянь. Билет на завтра.");
        const auto Saved=M.Story.Encode();
        FMinimalViewInfo View;
        const int Stop=(Why==Case::Finish ? 6:Why==Case::Chase ? 1:4)*Hz;
        for (int I=0;I<Stop;++I)
        {
            const bool Reply=I>=3*Hz;
            assert(Shot.Active() && Shot.Reply()==Reply && Shot.SpeakerUtug()!=Reply);
            assert(M.B.MomentCamera(View) && (Reply ? View.Location.Y<0.:View.Location.Y>0.));
            if (I==Hz) assert(M.B.Hero->Pose->Line.Tension>.35f);
            if (2*I==5*Hz) assert(M.A.Hero->Pose->Line.Squint>.3f);
            if (I+1==Stop)
            {
                if (Why==Case::Chase) M.Pursuit.Stars=1;
                if (Why==Case::Move) M.User.Key=EKeys::W;
                if (Why==Case::Turn) M.User.X=3.f;
            }
            M.TickReunion(Dt,false);
        }
        assert(!Shot.Active() && !M.B.MomentCamera(View) && M.Story.Encode()==Saved);
        assert(M.User.Pawn==&M.B && M.Story.Lead==Hero::Utyug);
        assert(M.A.Hero->Pose->Line==PosadkaFace::Cue{} && M.B.Hero->Pose->Line==PosadkaFace::Cue{});
        ++Runs;
    }
    assert(Runs==24 && Skipped==48);
    std::printf("%d station tickets: camera, date, both roles, release OK, %d exclusions\n",Runs,Skipped);
}

// У моста передаём управление Царёву посреди жеста. Подмена режима,
// дождь или уход от машины в последний момент должны отменить отсылку.
void CheckSleeve(bool Square)
{
    using PosadkaReunion::Aside;
    using PosadkaReunion::Place;
    using PosadkaStory::Hero;
    const auto Site=Square ? Place::Square:Place::Bridge;
    const auto Detail=Square ? Aside::SquareDog:Aside::BridgeCatch;
    const std::string_view Opening=Square ? "На фанере для полки морда пса!":"Я наш колпак из Кубены выудил!";
    const std::string_view Answer=Square ? "Дратути! Уши-то не отпили.":"Рыба моей мечты! На тринадцать?";
    enum class Case {Finish,Chase,Move,Turn,Story,Chapter,Rain,Dried,Far,Car,Street,Hidden,Reverse,Early,Late};
    int Runs=0,Skipped=0;
    for (int Hz:{30,60,120}) for (bool Night:{false,true})
    for (Case Why:{Case::Finish,Case::Chase,Case::Move,Case::Turn,Case::Story,Case::Chapter,Case::Rain,Case::Dried,
                   Case::Far,Case::Car,Case::Street,Case::Hidden,Case::Reverse,Case::Early,Case::Late})
    {
        const float Dt=1.f/Hz;
        APosadkaMode M;
        M.bStory=Why==Case::Story;M.bFreeDuo=!M.bStory;
        M.bChapters=Why==Case::Chapter;M.Chapters.Book.Page=65;
        M.Weather.Rain.Wet=Why==Case::Dried ? .5:0.;
        M.Story.Place=PosadkaStory::Stop::Projector;M.Story.Film=true;
        M.Story.Lead=Why==Case::Reverse ? Hero::Tsarev:Hero::Utyug;
        M.A.Hero->bPartner=M.Story.Lead==Hero::Utyug;
        M.B.Hero->bPartner=!M.A.Hero->bPartner;
        M.Weather.Lamps=Night ? 1.:0.;
        auto& Point=M.Downtime.Town.Points[Square ? 6:5];
        assert(std::string_view(Point.Name())==(Square ? "площадь":"мост") && Point.Label==Site);
        Point.Valid=true;
        Point.X=Square ? -22880.731134:-103130.;
        Point.Y=Square ? -6026.843796:-38580.;
        if (Square) M.Car->Here={-23364.9958,-3644.0749,89.};
        else M.Car->Here={-104560.,-39030.,89.};
        M.B.Here=M.Car->Here+FVector(232.,0.,0.);
        M.A.Here=M.B.Here+FVector(213.,0.,0.);
        M.Downtime.Seed(875);
        const auto Wait=[&](double Entry)
        {
            M.Level.Hidden=true;
            const auto& Action=M.Downtime.LastAction();
            int I=0;
            for (;I<600*Hz;++I)
            {
                M.TickReunion(Dt,false);
                if (I>=90*Hz && Action.Beat==3 && Action.Playing() && Action.Elapsed<Dt) break;
            }
            assert(I<600*Hz && M.B.Hero->ActiveBeat()==3);
            assert(Action.Start.Near==(M.bStory || M.bChapters ? Place::Street:Site));
            assert(Action.Start.Rain==(Why==Case::Dried));
            assert(Action.Start.Utug==(Why==Case::Reverse) && Action.Start.ByCar && Action.Start.Night==Night);
            // На 30 Гц границы 0,35 и 1,95 с приходятся между кадрами.
            while (Action.Elapsed+Dt<Entry) M.TickReunion(Dt,false);
            if (Action.Elapsed<Entry) M.TickReunion(float(Entry-Action.Elapsed),false);
            assert(Action.Playing() && std::abs(Action.Elapsed-Entry)<1.e-6);
            M.Level.Hidden=false;
            return (I+1)*double(Dt)+Entry;
        };
        const double Entry=Why==Case::Early ? .35-Dt:Why==Case::Late ? 1.95+Dt:
            Why==Case::Move ? .35:Why==Case::Chase ? 1.95:.5;
        const double Handover=Wait(Entry);
        if (Why==Case::Finish) std::printf("%s seed 875, %d Hz, night %d, handover %.3f s\n",Square ? "square":"bridge",Hz,int(Night),Handover);
        M.Level.Hidden=Why==Case::Hidden;
        Point.Valid=Why!=Case::Street;
        M.Weather.Rain.Wet=Why==Case::Rain ? .5:0.;
        if (Why==Case::Far) M.A.Here.X=M.B.Here.X+501.;
        if (Why==Case::Car) M.Car->Here.X=M.B.Here.X-600.;
        auto Expected=M.Story;
        Expected.Lead=M.Story.Partner();
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(M.Story.Encode()==Expected.Encode() && M.Chapters.Book.Page==65);
        assert(M.User.Pawn==&M.B && M.Walker==&M.B && Shot.Active() && Shot.Beat==3);
        assert(Shot.Utug==(Why==Case::Reverse) && std::abs(Shot.Entry-Entry)<1.e-6);
        if (Why>=Case::Story)
        {
            assert(Shot.Detail==Aside::None && Shot.Pair==(Why!=Case::Hidden && Why!=Case::Far));
            assert(Shot.Opening && Shot.Opening!=Opening && (!Shot.Answer || Shot.Answer!=Answer));
            ++Skipped;
            continue;
        }
        assert(Shot.Pair && Shot.Detail==Detail && Shot.Duration()==6.);
        assert(Shot.Opening==Opening && Shot.Answer==Answer);
        FMinimalViewInfo View;
        const int Stop=(Why==Case::Finish ? 6:Why==Case::Chase ? 1:4)*Hz;
        for (int I=0;I<Stop;++I)
        {
            const bool Reply=I>=3*Hz;
            assert(Shot.Active() && Shot.Reply()==Reply && Shot.SpeakerUtug()==Reply);
            assert(Shot.Words()==(Reply ? Answer:Opening));
            assert(M.B.MomentCamera(View) && (Reply ? View.Location.Y<M.A.Here.Y:View.Location.Y>M.B.Here.Y));
            const auto& Tsarev=M.B.Hero->Pose->Line;
            const auto& Utug=M.A.Hero->Pose->Line;
            assert(!(Reply ? Tsarev:Utug).Jaw);
            if (I==Hz) assert(Tsarev.Squint>.2f && Tsarev.Brow<-.15f);
            if (I==7*Hz/2) assert(Utug.Brow>.75f && Utug.Smile>.25f);
            if (I==5*Hz) assert(Utug.Squint>.25f && Utug.Brow<-.25f);
            if (I==11*Hz/2) assert(Tsarev.Smile>.6f && Utug.Smile>.15f);
            if (I+1==Stop)
            {
                if (Why==Case::Chase) M.Pursuit.Stars=1;
                if (Why==Case::Move) M.User.Key=EKeys::W;
                if (Why==Case::Turn) M.User.X=3.f;
            }
            M.TickReunion(Dt,false);
        }
        assert(!Shot.Active() && !Shot.Opening && !Shot.Answer && Shot.Detail==Aside::None);
        assert(!M.B.MomentCamera(View) && !M.B.bMomentVisible && !M.B.Hero->Seen);
        assert(M.A.Hero->Pose->Line==PosadkaFace::Cue{} && M.B.Hero->Pose->Line==PosadkaFace::Cue{});
        assert(M.User.Pawn==&M.B && M.Story.Encode()==Expected.Encode() && M.Chapters.Book.Page==65);
        // Сначала передаём управление Утюгу с другим жестом. Иначе запрет двух
        // одинаковых жестов подряд замаскирует повторную выдачу шутки.
        M.Pursuit.Stars=0;M.User.Key=EKeys::None;M.User.X=0.f;
        M.Level.Hidden=true;M.A.Follow=true;
        for (int I=0;I<90*Hz;++I) M.TickReunion(Dt,false);
        M.Level.Hidden=false;
        M.Pass();
        assert(Shot.Pair && Shot.Utug && Shot.Beat!=3);
        for (int I=0;I<6*Hz;++I) M.TickReunion(Dt,false);
        Wait(.5);
        M.Pass();
        assert(Shot.Pair && !Shot.Utug && Shot.Beat==3 && Shot.Detail==Aside::None);
        assert(Shot.Opening && Shot.Answer && Shot.Opening!=Opening && Shot.Answer!=Answer);
        assert(M.Story.Encode()==Expected.Encode() && M.Chapters.Book.Page==65);
        ++Runs;
    }
    assert(Runs==24 && Skipped==66);
    std::printf("%d %s: day, night, both shots, release and no replay OK, %d exclusions\n",
        Runs,Square ? "square dogs":"bridge catches",Skipped);
}

// Короткая помеха на исходной стороне. На следующем кадре открыты
// оба плеча, затем помеха возвращается. На ответе ось зеркальна.
void CheckMomentShoulder()
{
    int Wrong=0;
    for (int Hz:{30,60,120})
    {
        double Peak=0.;
        for (bool Reverse:{false,true})
        {
            APosadkaMode M;
            if (Reverse) M.Story.Lead=M.Story.Partner();
            const float Dt=1.f/Hz;
            M.Level.Hidden=true;
            for (int I=0;I<90*Hz;++I) M.TickReunion(Dt,false);
            M.B.Here.X=232.;
            M.Level.Hidden=false;
            M.Pass();
            const auto& Shot=M.Reunion.Now();
            assert(Shot.Active() && Shot.Pair && Shot.Utug!=Reverse);
            for (int Side:{1,-1})
            {
                FVector Prev;
                for (int I=0;I<3*Hz;++I)
                {
                    assert(Shot.Active() && Shot.Reply()==(Side<0));
                    M.Level.Obstacle=(I==1 || I==3 || I==2*Hz) ? Side:I==Hz ? -Side:0;
                    FMinimalViewInfo View;
                    assert(M.B.MomentCamera(View) && View.FOV==66);
                    const bool Mirrored=(I>0 && I<Hz) || I>=2*Hz;
                    if ((View.Location.Y*Side<0)!=Mirrored) ++Wrong;
                    // Не считать вынужденный переход на свободное плечо.
                    if (I>1 && I!=Hz && I!=2*Hz)
                        Peak=std::max(Peak,std::sqrt((View.Location-Prev).SizeSquared()));
                    Prev=View.Location;
                    M.TickReunion(Dt,false);
                }
            }
            assert(!Shot.Active());
        }
        std::fprintf(stderr,"Reunion %d Hz: peak unforced camera travel %.4f cm/frame\n",Hz,Peak);
        // Проезд (22, 28, 6) см за три секунды со smoothstep, пик 18.06 см/с.
        if (Peak*Hz>18.1) ++Wrong;
    }
    assert(!Wrong);
}

int main()
{
    CheckMomentShoulder();
    using PosadkaStory::Phase;
    CheckIdle();
    CheckStreetReferences();
    CheckGarageJack();
    CheckStationTicket();
    CheckSleeve(false);
    CheckSleeve(true);
    for (int Page:{16,17,18,19,20,21})
    {
        APosadkaMode M;
        M.bChapters=true;
        M.Chapters.Book.Page=Page;
        M.Level.Hidden=true;
        for (int I=0;I<90*30;++I) M.TickReunion(1.f/30,false);
        M.B.Here.X=232;
        M.Level.Hidden=false;
        M.Pass();
        assert(!M.Reunion.Now().Active() && !M.Downtime.LastAction().Playing());
    }
    // No earlier idle action. The successful switch supplies the location.
    for (int Hz:{30,60,120}) for (bool Garage:{false,true})
    {
        APosadkaMode M;
        M.Weather.Lamps=1;
        M.Downtime.Town.Points[2].Valid=Garage;
        M.B.Follow=true;
        M.Level.Hidden=true;
        for (int I=0;I<90*Hz;++I) M.TickReunion(1.f/Hz,false);
        assert(M.Downtime.LastAction().Beat<0);
        M.B.Here.X=232;
        M.Level.Hidden=false;
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(Shot.Pair && Shot.SpeakerUtug() && Shot.Beat==2);
        assert((std::string_view(Shot.Words()).find("уронили")!=std::string_view::npos)==Garage);
        for (int I=0;I<3*Hz;++I)
        {
            M.TickReunion(1.f/Hz,false);
            if (Garage)
            {
                const auto& Lead=M.B.Hero->Pose->Line;
                const auto& Friend=M.A.Hero->Pose->Line;
                assert(!Lead.Smile && !Friend.Smile && !Friend.Jaw);
                if (I+1==Hz) assert(Lead.Brow>.6f && Friend.Brow<-.3f);
                if (I+1==5*Hz/2) assert(Lead.Brow<-.3f && Friend.Tension>.4f);
            }
        }
        assert(Shot.Active() && !Shot.SpeakerUtug());
        assert((std::string_view(Shot.Words()).find("Ниже")!=std::string_view::npos)==Garage);
        assert(Shot.DroppedCar==Garage);
        if (Garage)
        {
            for (int I=0;I<3*Hz;++I)
            {
                M.TickReunion(1.f/Hz,false);
                const auto& Lead=M.B.Hero->Pose->Line;
                const auto& Friend=M.A.Hero->Pose->Line;
                assert(!Lead.Jaw);
                if (I+1==Hz) assert(!Lead.Smile && Friend.Smile>.2f);
                if (I+1==2*Hz) assert(Lead.Smile>.7f && Friend.Smile>.45f);
                if (I+1==3*Hz) assert(Lead==PosadkaFace::Cue{} && Friend==PosadkaFace::Cue{});
            }
        }
    }
    CheckGaze();
    int Cases=0;
    for (int Hz:{30,60,120}) for (bool Free:{false,true}) for (bool Reverse:{false,true})
    {
        for (int Reason=0;Reason<18;++Reason)
        {
            APosadkaMode M;
            M.bFreeDuo=Free;
            M.bStory=!Free;
            if (Reverse) M.Story.Lead=M.Story.Partner();
            const float Dt=1.f/Hz;
            M.Level.Hidden=Reason!=0;
            if (Reason==1) {M.Level.Hidden=false;M.A.Facing.X=-1;}
            for (int I=0;I<90*Hz;++I) M.TickReunion(Dt,false);
            assert(!M.Reunion.Now().Active());
            M.B.Here.X=232;
            M.Level.Hidden=Reason==2;
            const auto Pending=M.Downtime.LastAction();
            M.Pass();
            const auto& Shot=M.Reunion.Now();
            ++Cases;
            if (!Reason) {assert(!Shot.Active());continue;}
            assert(Shot.Active() && Shot.Pair==(Reason!=2) && Shot.Utug!=Reverse);
            assert(M.B.Hero->Pose->bFirst && Pending.Beat>=0 && M.B.Hero->ActiveBeat()==Shot.Beat && !M.A.Hero->Pose->bFirst);
            assert((Shot.Beat==Pending.Beat)==Pending.Playing());
            assert(Shot.Entry==(Pending.Playing() ? Pending.Elapsed:0.));
            assert(M.B.Hero->Pose->MomentTime==float(Shot.Entry));
            FMinimalViewInfo Camera;
            assert(M.B.MomentCamera(Camera) && Camera.Location.Y>0 && Camera.FOV==66 && M.B.Hero->Seen);
            M.Level.Obstacle=1;
            assert(M.B.MomentCamera(Camera) && Camera.Location.Y<0);
            M.Level.Obstacle=2;
            assert(!M.B.MomentCamera(Camera));
            M.Level.Obstacle=0;
            if (Reason==1 || Reason==2)
            {
                for (int I=0,Count=int(std::ceil((Reason==2 ? Shot.Duration():3.)*Hz));I<Count;++I) M.TickReunion(Dt,false);
                if (Reason==1)
                {
                    assert(Shot.Reply() && M.B.MomentCamera(Camera) &&
                        FVector::DotProduct(Camera.Location-M.A.Here,M.A.GetActorRightVector())<0. && Camera.Location.X<0.);
                    for (int I=0;I<3*Hz;++I) M.TickReunion(Dt,false);
                }
            }
            else
            {
                if (Reason==3)
                {
                    int Talk[2]{};
                    for (int I=0;I<4*Hz;++I)
                    {
                        M.TickReunion(Dt,false);
                        const auto& Opening=M.B.Model.Current.Line;
                        const auto& Answer=M.A.Model.Current.Line;
                        assert((Shot.Reply() ? Opening:Answer).Jaw==0.f);
                        if ((Shot.Reply() ? Answer:Opening).Jaw>0.f) ++Talk[Shot.Reply()];
                    }
                    assert(Talk[0]>Hz/4 && Talk[1]>Hz/6);
                }
                const int Looks=M.A.Model.Looks;
                assert(Looks==(Reason==3 ? 4*Hz+1:1) && M.B.Model.Looks==Looks);
                switch (Reason)
                {
                    case 3: M.User.Key=EKeys::W; break;
                    case 4: M.User.Key=EKeys::BackSpace; break;
                    case 5: M.User.X=8; break;
                    case 6: M.Pursuit.Stars=1; break;
                    case 7: M.User.Wheel=1; break;
                    case 8: M.Story.Mode=Phase::Brake; break;
                    case 9: M.Kros=M.Car; break;
                    case 10: M.bMap=true; break;
                    case 11: M.B.Motion.Y=10; break;
                    case 12: M.A.Alive=false; break;
                    case 13: M.Car->Overturned=true; break;
                    case 14: M.Story.Mode=Phase::Scene; break;
                    case 15: M.Level.Hidden=true; break;
                    case 16: M.User.Key=EKeys::F; break;
                    case 17: M.Pass(); break;
                }
                M.TickReunion(Dt,false);
                assert(M.A.Model.Looks==Looks && M.B.Model.Looks==Looks);
            }
            assert(M.A.Model.Current.Line==PosadkaFace::Cue{} && M.B.Model.Current.Line==PosadkaFace::Cue{});
            assert(!Shot.Active() && !M.B.MomentCamera(Camera) && M.B.Hero->ActiveBeat()<0);
            assert(M.B.Hero->Seen==(Reason==17) && M.User.Pawn==M.Walker);
            assert(!M.A.bMomentMirrored && !M.B.bMomentMirrored);
            assert(M.A.Here.X==0 && M.B.Here.X==232);
            if (Reason==3) CheckRelease(M,Hz);
        }
    }
    std::printf("%d adapter runs: sight, both camera sides, cancellation and restoration OK\n",Cases);
}
