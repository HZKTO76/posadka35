#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickLine(float Dt,bool Map)
{
    namespace X=PosadkaLine;
    using X::Beat,X::Pass;
    auto& O=LineOrder;
    auto& V=LineRun;
    auto& B=Chapters.Book;
    const auto Key=[this,Map](const FKey& K){return !Map && Driver->WasInputKeyJustPressed(K);};
    const bool Tab=Key(EKeys::Tab),E=Key(EKeys::E),Back=Key(EKeys::BackSpace);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int Count=int(One)+int(Two)+int(Three)+int(Tab)+int(E)+int(Back);
    const bool Restart=Key(EKeys::R),Next=Key(EKeys::PageDown);
    const int Other=int(Key(EKeys::M))+int(Key(EKeys::F))+int(Key(EKeys::G))+int(Key(EKeys::I))+
        int(Key(EKeys::F6))+int(Key(EKeys::Enter))+int(Restart)+int(Next);
    const bool Conflict=Count+Other>1;
    const bool Solo=Count==1 && !Conflict;
    const int Pick=Solo ? (One ? 1:Two ? 2:Three ? 3:0):0;
    const auto End=[&](){StopLineSound();V={};O={};SaveChapters();};
    const auto Mute=[&](){StopLineSound();V.Speak(Beat::None);V.Next=Beat::None;V.Tap=-1.;};
    if (!Conflict && (Restart || Next)) return false; // GoToStart переводит заезд в ожидание
    if (Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp || Car->TyreState().Overturned)
    {
        if (O.Active()) Mute();
        return false;
    }
    const auto P=Car->GetActorLocation();
    const X::Node At{.01*P.X,.01*P.Y};
    const bool Park=AtRestForKey();
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    if (O.Active() && Solo && Back && Park && !Pursuit.Stars)
    {
        End();return true;
    }
    if (!O.Active())
    {
        if (Conflict) return true;
        if (Tab) {if (CanPassKey()) PassKey();return true;}
        if (!Pick || Pick>B.OptionsNow().Count() || !Park || Pursuit.Stars || !(X::Gap(At,X::Start)<=X::Radius))
            return false;
        O={Pick,0,Friend,false,Pass::None};V={};V.Live=true;V.Speak(Beat::Start);
        LineSound(V.Playing,Pick);SaveChapters();return true;
    }
    if (Friend!=O.Partner)
    {
        if (Solo && Tab && CanPassKey()) PassKey();
        return Conflict || Tab;
    }
    if (V.Pending(O))
    {
        if (!Solo || !E || !Park || Pursuit.Stars ||
            !(X::Gap(At,O.Anchor())<=X::Radius)) return Conflict || Tab || Key(EKeys::I);
        // До развилки сохраняем уже объявленный уровень. Вызов диспетчера
        // повторится на развилке, не создавая патруль у стоящей Читырки.
        if (O.Past() && O.Stars && !Pursuit.StartBank(O.Stars,false,At.X,At.Y)) return true;
        V={};V.Live=true;V.Turned=O.Past();
        if (!O.Past()) {V.Speak(Beat::Start);LineSound(V.Playing,O.Pick);}
        return true;
    }
    const auto Before=O;
    const auto Old=V.Playing;
    int Sound=0;
    V.Live=true;
    const bool Overlay=Map || (!Conflict && Key(EKeys::M));
    if (Overlay && (V.Speaking() || V.Tap>=0.)) Mute();
    // Резерв звуковой очереди не продлевает окно проезда и стука.
    V.Advance(Dt,V.Speaking() ? VoiceTail.Step(V.Time,Dt):Dt);
    if (!O.Started && Pick && Pick<=B.OptionsNow().Count()) O.Pick=Pick;
    if (!O.Past() && !V.Turned && X::Gap(At,X::Turn(O.Pick))<=X::ForkRange)
    {
        const int Heat=O.Started ? O.Stars:(O.Pick==1 && B.ExitOrder ? 2:3);
        if (Heat && !Pursuit.Stars && !Pursuit.StartBank(Heat,false,At.X,At.Y)) return false;
        // При самостоятельном нарушении игрока до развилки не сбрасываем контакт.
        if (Pursuit.Stars<Heat) Pursuit.SetStars(Heat);
        O.Started=true;V.Turned=true;V.Elapsed=O.Closed ? X::Deadline:0.;
        if (!Overlay) V.Offer(O.Closed ? Beat::Detour:O.Pick==1 ? Beat::Highway:O.Pick==2 ? Beat::Yard:Beat::Garage);
    }
    // Сохраняем только переход, даже когда игрок открыл карту или пережидает погоню.
    if (V.Turned && !O.Past() && O.Pick==1 && B.ExitOrder && !O.Closed && !V.Shortcut(B))
    {
        O.Closed=true;
        if (!Overlay) V.Offer(Beat::Detour);
    }
    if (V.Turned || O.Past()) O.Stars=Pursuit.Stars;
    const bool Free=X::Clear(Pursuit.Stars,Pursuit.InSight,Pursuit.Lost);
    const bool Near=X::Gap(At,X::Gate(O.Pick))<=(O.Pick==3 ? X::Radius:X::StopRange);
    if (V.Turned && !O.Past() && Near && Car->bGrounded)
    {
        if (O.Pick==1)
        {
            // На открытой дороге нет укрытия. Обмен допустим и дальше,
            // когда сами нашли место, где патруль потерял машину.
            O.Result=V.Shortcut(B) ? Pass::Early:Pass::Layby;
            O.Closed=false;
        }
        else if (O.Pick==2 && Car->ContactPatch[0] && Car->ContactPatch[1] &&
                 Car->ContactPatch[2] && Car->ContactPatch[3])
        {
            O.Result=Car->GetVelocity().Size()*.036<=X::Pace(B,Car->Ride.Clearance())+1.e-6 ?
                Pass::Clean:Pass::Scrape;
        }
        else if (O.Pick==3 && Park && Free && !Overlay)
        {
            if (V.Signal(B,Solo && E,Dt)) O.Result=Pass::Box;
            if (Solo && E)
                Sound=B.FatherRow() ? (O.Through() ? 4:V.Tap==0. ? 3:0):B.Extra(45) ? 2:1;
        }
        else V.Tap=-1.;
    }
    else V.Tap=-1.;
    if (O.Result==Pass::Layby && Tab && Solo && Park && Free && SwapStoppedDriver())
    {
        O.Partner=!Friend;O.Result=Pass::Swap;
    }
    if (O.Started && !O.Stars && !V.Settled && (V.Turned || O.Past()) && !Overlay)
    {
        V.Settled=true;V.Offer(Beat::Lost);
    }
    if (O.Stars) V.Settled=false;
    const bool Stop=O.Through() && !O.Stars && Park && X::Gap(At,X::Venue)<=X::Radius;
    if (!Stop)
    {
        if (V.Playing==Beat::Call) Mute();
        V.Answered=false;
    }
    else if (Solo && E && !V.Speaking() && Old==Beat::None)
    {
        if (!V.Answered) V.Speak(Beat::Call);
        else if (O.Valid(B) && B.Record(O.Pick,true))
        {
            B.Road81=int(O.Result);
            End();return true;
        }
    }
    if (Before!=O) SaveChapters();
    if (Old!=V.Playing) LineSound(V.Playing,O.Pick);
    if (Sound) LineSignal(Sound);
    // Разовые команды остаются в миссии. В обычном кадре движется вся улица.
    return Conflict || Tab || Key(EKeys::I);
}
