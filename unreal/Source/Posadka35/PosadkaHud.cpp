// Рисуем в координатах макета 1280×720. На широком экране карта занимает всю доступную ширину.
#include "PosadkaHud.h"
#include "PosadkaFundGuide.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaDawnRoad.h"
#include "PosadkaReelRoad.h"

#include "PosadkaCar.h"
#include "PosadkaCard.h"
#include "PosadkaStickerPanel.h"
#include "PosadkaFilmPanel.h"
#include "PosadkaRidePanel.h"
#include "PosadkaLacquerPanel.h"
#include "PosadkaPerfPanel.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "PosadkaMode.h"
#include "PosadkaWharfRoad.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaPardonGuide.h"
#include "PosadkaLandingGuide.h"
#include "PosadkaRotorGuide.h"
#include "PosadkaRoccoRoad.h"
#include "PosadkaTwoKeys.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaFinale.h"
#include "PosadkaProofLines.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

namespace
{
FString DuoHint(const APosadkaMode& Mode)
{
    const FString Other=UTF8_TO_TCHAR(PosadkaStory::Name(Mode.Story.Partner()));
    if (Mode.Pursuit.Stars) return TEXT("Сначала уйди от погони");
    if (Mode.Car->TyreState().Overturned) return TEXT("Верни машину на колёса");
    if (Mode.bChapters && Mode.Chapters.Book.Page>=1 && Mode.Chapters.Book.Page<=7 &&
        Mode.Story.Lead==PosadkaStory::Hero::Tsarev) return TEXT("Утюг под арестом");
    if (Mode.bChapters && !Mode.Chapters.Open && Mode.Chapters.Book.Page>=6 &&
        Mode.Chapters.Book.Page<=8 && !Mode.Gate.Handoff && Mode.Story.Lead==PosadkaStory::Hero::Tsarev)
        return TEXT("До встречи у ворот");
    if (Mode.bChapters && Mode.Chapters.Book.Page>=19 && Mode.Chapters.Book.Page<=21)
        return Mode.ChapterRole() ? TEXT("Царёв в больнице"):TEXT("Передай руль Утюгу");
    if (Mode.bChapters && Mode.Familiar.Active())
        return Mode.Familiar.Now==PosadkaFamiliar::Phase::Pass ? TEXT("Tab    Передать руль"):TEXT("На связи с мотелем");
    if (Mode.bChapters && Mode.Fair.Pilot && Mode.Fair.Pilot!=(Mode.Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2))
        return TEXT("E    Верни руль водителю рейса");
    if (Mode.bChapters && Mode.Fair.Pilot && (Mode.Fair.Local() || Mode.Fair.Now==PosadkaFair::Phase::Review))
        return TEXT("Сначала закончи передачу");
    if (Mode.bChapters && Mode.Motel.Trip.Route && Mode.ChapterRole()) return TEXT("Царёв ждёт в мотеле");
    if (Mode.bChapters && Mode.LineOrder.Active()) return Mode.LineOrder.Result==PosadkaLine::Pass::Layby ?
        TEXT("Найди укрытие для смены водителя"):TEXT("Уход к окраине");
    if (Mode.bChapters && Mode.EscapeOrder.Active()) return Mode.EscapeOrder.Swapped ?
        TEXT("Утюг везёт к Роме"):TEXT("Передай ключи во дворе");
    if (Mode.bChapters && Mode.YardOrder.Active() && Mode.ChapterRole()) return TEXT("Утюг за рулём до банка");
    if (Mode.bChapters && Mode.ConvoyOrder.Active() &&
        Mode.ConvoyOrder.Driver()==(Mode.Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2))
        return Mode.Convoy.Phase==PosadkaConvoy::Leg::Change ? TEXT("Tab   На метке смены"):TEXT("В паре с фургоном");
    if (Mode.bChapters && Mode.Delivery.Active() && Mode.Delivery.Now!=PosadkaDelivery::Phase::Drive)
        return TEXT("Закончите погрузку или сдачу");
    if (Mode.bChapters && Mode.WardRun.Ready && Mode.Chapters.Book.Page>21 && Mode.Chapters.Book.Page<35)
        return TEXT("Утюг у приёмного покоя");
    if (Mode.bChapters && Mode.Motel.Airlift.Road()) return TEXT("Разговор с Бпанчиком");
    if (Mode.bChapters && Mode.BoxRun.Running()) return TEXT("Напарник у съезда");
    if (IsValid(Mode.Walker))
    {
        if (!IsValid(Mode.Companion)) return TEXT("Смени героя в салоне");
        const float Range=Mode.Walker->GetDistanceTo(Mode.Companion);
        if (Range>3000.f)
            return FString::Printf(TEXT("Подойди ближе   ·   %s   %d м"),*Other,FMath::RoundToInt(Range*.01f));
    }
    if (!Mode.CanPassKey()) return TEXT("На остановке   ·   Tab   ")+Other;
    return TEXT("Tab   ")+Other;
}

const FLinearColor Panel(.006f, .011f, .019f, .93f);
const FLinearColor Ink(.007f, .016f, .027f);
const FLinearColor White(.89f, .94f, 1.f);
const FLinearColor Grey(.51f, .62f, .72f);
const FLinearColor Cyan(.038f, .69f, .98f);
const FLinearColor Amber(1.f, .54f, .064f);

// В игровом мире +X направлен на юг, +Y на запад. Север карты всегда сверху.
FVector2D EastSouth(double X, double Y)
{
    return FVector2D(-Y, X);
}

FString PlaceName(const FString& Id, const FString& Fallback)
{
    static const TMap<FString, FString> Names = {
        {TEXT("гараж"), TEXT("Гараж и тюнинг")}, {TEXT("дк"), TEXT("Дом культуры")},
        {TEXT("админ"), TEXT("Администрация")}, {TEXT("полиция"), TEXT("Полиция")},
        {TEXT("црб"), TEXT("Районная больница")}, {TEXT("школа"), TEXT("Школа")},
        {TEXT("церковь"), TEXT("Церковь")}, {TEXT("леспром"), TEXT("Леспромхоз")},
        {TEXT("запчасти"), TEXT("Автозапчасти")}, {TEXT("продукты"), TEXT("Продукты «Кубена»")},
        {TEXT("дом"), TEXT("Дом")}, {TEXT("малярка"), TEXT("Малярная мастерская")},
        {TEXT("азс"), TEXT("АЗС")}, {TEXT("площадь"), TEXT("Октябрьская площадь")},
        {TEXT("стадион"), TEXT("Стадион")}, {TEXT("мост"), TEXT("Мост")},
        {TEXT("вокзал"), TEXT("Вокзал")}, {TEXT("привокзал"), TEXT("Привокзальная площадь")},
        {TEXT("двор"), TEXT("Двор")}
    };
    const FString* Name = Names.Find(Id);
    return Name ? *Name : Fallback;
}
}

void APosadkaHud::Box(float X, float Y, float W, float H, FLinearColor Color)
{
    DrawRect(Color, Unit*X, Unit*Y, Unit*W, Unit*H);
}

void APosadkaHud::Line(FVector2D A, FVector2D B, FLinearColor Color, float Thickness)
{
    DrawLine(A.X*Unit, A.Y*Unit, B.X*Unit, B.Y*Unit, Color, Thickness*Unit);
}

void APosadkaHud::Label(const FString& Text, float X, float Y, float Size, FLinearColor Color,
                        float MaxWidth, bool bCentered)
{
    UFont* Font = GEngine->GetMediumFont();
    float Width = 0, Height = 0;
    GetTextSize(Text, Width, Height, Font, 1.f);
    if (Width <= 0 || Height <= 0) return;
    const float Factor = FMath::Min(Size / Height, MaxWidth / Width);
    const float Left = bCentered ? X - Width*Factor*.5f : X;
    DrawText(Text, Color, Left*Unit, (Y-Height*Factor*.5f)*Unit, Font, Unit*Factor, false);
}

void APosadkaHud::DrawHUD()
{
    Super::DrawHUD();
    const APosadkaMode* Mode = GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (!Canvas || !Mode || Mode->TakingShots() || !GEngine || !Canvas->SizeX || !Canvas->SizeY) return;
    Unit = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f);
    const float W = Canvas->SizeX / Unit, H = Canvas->SizeY / Unit;
    if (!Mode->Error.IsEmpty())
    {
        Box(24, 24, W-48, 76, Panel);
        Label(TEXT("Посадка 35"), 44, 45, 20, Amber, W-88);
        Label(Mode->Error, 44, 76, 20, White, W-88);
        return;
    }
    if (Mode->bMap && Mode->Data.IsValid())
    {
        DrawMap(*Mode, W, H);
        return;
    }

    if (Mode->bGarage)
    {
        const auto& Menu=Mode->VehicleMenu();
        if (!Mode->Shop.Budget && Mode->SaveTimer>0 && !Menu.Editing && !Mode->Stickers.Active && !Mode->Suspension.Active && !Mode->Enamel.Active)
        {
            Box(372,31,384,40,Panel);
            Label(Mode->SaveStatus,564,51,17,Amber,366,true);
        }
        float MX = -1, MY = -1;
        if (PlayerOwner) PlayerOwner->GetMousePosition(MX,MY);
        const bool Custom=Mode->Selection==0;
        const int Charge=Custom ? Mode->OrderCost() : 0;
        const PosadkaStyle::Card Card{W,H,MX/Unit,MY/Unit,Mode->Car && Mode->Car->NeedsRepair(),
                                     Mode->bBenchEnabled,Mode->PartCursor.Active(),Charge,Mode->Variant,Mode->CanPaintBody(),Mode->Reveal.Part};
        auto Color = [](unsigned Value, float Opacity = 1.f)
        {
            auto C = FLinearColor::FromSRGBColor(FColor(uint8(Value>>16),uint8(Value>>8),uint8(Value)));
            C.A = Opacity;
            return C;
        };
        if (Mode->Shop.Dialog.Active())
        {
            Mode->Shop.Dialog.Draw(W,H,MX/Unit,MY/Unit,
                [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); });
            return;
        }
        if (Mode->Shop.Budget && !Mode->Typing())
        {
            const int Cash=Mode->Shop.Wallet.Cash;
            const float Y=Mode->Stickers.Active ? 111.f : Mode->Style.Gallery() ? 72.f : 24.f;
            const auto Rub=[](int Amount) { return FString(UTF8_TO_TCHAR(PosadkaShop::Checkout::Rub(Amount).c_str())); };
            const float Span=Charge>0 ? 335.f : 189.f;
            Box(W-36-Span,Y,Span,44,Color(0x0c1621,.94f));
            Box(W-36-Span,Y,3,44,Color(0x21ccff));
            Label(TEXT("Счёт  ")+Rub(Cash),W-36-Span+90,Y+22,18,White,156,true);
            if (Charge>0)
            {
                Box(W-192,Y+10,1,24,Color(0x657387));
                Label(TEXT("− ")+Rub(Charge),W-115,Y+22,18,Charge>Cash ? Color(0xff9287) : Amber,135,true);
            }
            if (Mode->SaveTimer>0)
            {
                Box(W-415,Y+48,379,36,Panel);
                Label(Mode->SaveStatus,W-225,Y+66,16,Amber,360,true);
            }
        }
        if (Mode->Enamel.Active)
        {
            PosadkaLacquer::Panel{W,H,MX/Unit,MY/Unit,Mode->Reveal.Paint,
                Mode->WheelMode.Active() && Mode->Enamel.Zone!=0}.Draw(Mode->Enamel,Charge,
                [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint,Mode->Reveal.Paint.Alpha),Limit,Centered); });
            return;
        }
        if (Mode->Performance.Active)
        {
            const auto& E=Mode->Performance;
            PosadkaPerf::Panel{W,H,MX/Unit,MY/Unit}.Draw(E.Visible(Mode->Style),E.Tab,E.Focus,E.First,
                E.Comparing,Mode->Dyno.Before,Mode->Dyno.After,
                [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); });
            if (Mode->MotorTour.Running)
            {
                Box(W-353,24,317,42,Color(0x0c1621,.92f));
                Label(TEXT("СЕВЕР 35    •    ЛКМ — взять управление"),W-194,45,16,Color(0xe1f2f8),295,true);
            }
            return;
        }
        if (Mode->Suspension.Active)
        {
            const auto& E=Mode->Suspension;
            const auto& Settings=E.Visible(Menu);
            const auto Guide=Mode->Car->ArchGuideFor(Menu,Settings);
            PosadkaStance::Panel{W,H,MX/Unit,MY/Unit,Guide}.Draw(Settings,E.Focus,E.Steer,E.Comparing,
                Mode->Car->Ride.Clearance(),
                [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); },170.-10.*Mode->Car->Ride.Limit);
            if (Mode->RideTour.Running)
            {
                Box(W-353,24,317,42,Color(0x0c1621,.92f));
                Label(TEXT("СЕВЕР 35    •    ЛКМ — взять управление"),W-194,45,16,Color(0xe1f2f8),295,true);
            }
            return;
        }
        if (Mode->Stickers.Active)
        {
            if (Mode->Typing()) return;
            if (Mode->Films.Active())
            {
                PosadkaFilms::Panel{W,H,MX/Unit,MY/Unit}.Draw(Mode->Films,Mode->Stickers,
                    [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                    [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                    { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); });
                return;
            }
            if (!StampIcons) StampIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_stamps.t_stamps"));
            PosadkaStickers::Panel{W,H,MX/Unit,MY/Unit,Mode->Films.Available()}.Draw(Mode->Stickers,
                [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); },
                [&](int I,float X,float Y,float B,float D)
                {
                    if (StampIcons) DrawTexture(StampIcons,X*Unit,Y*Unit,B*Unit,D*Unit,
                        (I%16)/16.f,(I/16)/8.f,1.f/16,1.f/8);
                });
            return;
        }
        if (Mode->BodyTour.Running)
        {
            Box(W-383,24,347,42,Color(0x0c1621,.92f));
            Label(TEXT("СЕВЕР 35    •    ЛКМ — взять управление"),W-210,45,16,Color(0xe1f2f8),322,true);
        }
        Card.Draw(Menu, TCHAR_TO_UTF8(*Mode->Model),
            [&](float X, float Y, float B, float D, unsigned Tint, float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
            [&](const std::string& S, float X, float Y, float Size, unsigned Tint, float Limit, bool Centered)
            { Label(UTF8_TO_TCHAR(S.c_str()), X,Y,Size,Color(Tint,Mode->Reveal.Part.Alpha),Limit,Centered); },
            [&](int I, float X, float Y, float B, float D, float U, float Len)
            {
                if (I>=PosadkaStyle::Card::FirstRim)
                {
                    constexpr int32 Cols=PosadkaStyle::RimCards::Columns, Rows=PosadkaStyle::RimCards::Rows;
                    const int32 Tile=I-PosadkaStyle::Card::FirstRim;
                    if (!RimAtlas) RimAtlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_rimcards.t_rimcards"));
                    if (RimAtlas && Tile<Cols*Rows)
                        DrawTexture(RimAtlas,X*Unit,Y*Unit,B*Unit,D*Unit,(Tile%Cols+U)/float(Cols),(Tile/Cols)/float(Rows),
                                    Len/Cols,1.f/Rows,FLinearColor(1,1,1,Mode->Reveal.Part.Alpha));
                    return;
                }
                if (I>=PosadkaStyle::Card::FirstRimBrand)
                {
                    if (!RimMarks) RimMarks=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_rimmarks.t_rimmarks"));
                    if (RimMarks) DrawTexture(RimMarks,X*Unit,Y*Unit,B*Unit,D*Unit,
                        (I-PosadkaStyle::Card::FirstRimBrand+U)*.5f,.0625f,Len*.5f,.875f,
                        FLinearColor(1,1,1,Mode->Reveal.Part.Alpha));
                    return;
                }
                if (I>=PosadkaStyle::Card::FirstWrap)
                {
                    const int32 Index=I-PosadkaStyle::Card::FirstWrap;
                    auto* Preview=WrapCards.FindRef(Index);
                    if (!Preview)
                    {
                        const auto& Key=Mode->Style.Find("wrap")->Options[Index].Thumb;
                        const FString Id(UTF8_TO_TCHAR(Key.c_str()));
                        const FString Path=FString::Printf(TEXT("/Game/Posadka/Textures/%s.%s"),*Id,*Id);
                        Preview=LoadObject<UTexture2D>(nullptr,*Path);
                        if (Preview) WrapCards.Add(Index,Preview);
                    }
                    if (Preview) DrawTexture(Preview,X*Unit,Y*Unit,B*Unit,D*Unit,0,0,1,1);
                    return;
                }
                if (!Brands) Brands = LoadObject<UTexture2D>(nullptr,TEXT("/Game/Posadka/Textures/t_brands.t_brands"));
                if (Brands) DrawTexture(Brands,X*Unit,Y*Unit,B*Unit,D*Unit,(I%4+U)*.25f,(I/4)*.125f,Len*.25f,.125f,
                                        FLinearColor(1,1,1,Mode->Reveal.Part.Alpha));
            });
        if (!Menu.Editing)
        {
            if (Menu.PinMode)
                Card.DrawPins(Menu, Mode->Marks,
                    [&](float X,float Y,float B,float D,unsigned Tint,float Alpha) { Box(X,Y,B,D,Color(Tint,Alpha)); },
                    [&](const std::string& S,float X,float Y,float Size,unsigned Tint,float Limit,bool Centered)
                    { Label(UTF8_TO_TCHAR(S.c_str()),X,Y,Size,Color(Tint),Limit,Centered); },
                    [&](double A,double B,double C,double D,unsigned Tint,double Thickness)
                    { Line({A,B},{C,D},Color(Tint),float(Thickness)); },
                    Mode->WheelMode.Active() ? &Mode->WheelMode.Pointer : &Mode->PartCursor,
                    Mode->WheelMode.Active() ? Mode->WheelMode.Name(Mode->WheelMode.Item) : nullptr);
            if (Menu.PinMode || Mode->BodyTour.Running) return;
            const bool Paid=Mode->Shop.Budget>0;
            const float Left=W-504-(Paid ? 205.f : 0.f);
            Box(Left,32,468,38,Panel);
            Label(TEXT("F8    ") + Mode->Quality,Left+16,51,17,White,436);
            Box(W/2-197,H-66,416,40,Panel);
            Label(Paid || !Custom ? TEXT("ЛКМ   Камера       Колесо   Зум") :
                         TEXT("T   Обвес       ЛКМ   Камера       Колесо   Зум"),W/2+11,H-46,17,White,390,true);
        }
        return;
    }

    if (Mode->bChapters && (Mode->Broadcast.Active() || Mode->Duty.Active() || Mode->BillRun.Active()))
    {
        DrawBulletin(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && Mode->Motel.Active())
    {
        if (Mode->Motel.Eight.Active()) EightDirection(*Mode,0,W,H);
        else if (Mode->Motel.Brace.Active()) BraceDirection(*Mode,0,W,H);
        else if (Mode->Motel.Courtesy.Active()) CourtesyDirection(*Mode,0,W,H);
        else if (Mode->Motel.BusStop.Active()) BusStopDirection(*Mode,0,W,H);
        else if (Mode->Motel.Fund.Active()) AdvanceDirection(*Mode,0,W,H);
        else if (Mode->Motel.Pool.Active()) FundDirection(*Mode,0,W,H);
        else if (Mode->Motel.Backwater.Active()) BackwaterDirection(*Mode,0,W,H);
        else if (Mode->Motel.Pier.Active()) PierDirection(*Mode,0,W,H);
        else if (Mode->Motel.Summit.Active()) SummitDirection(*Mode,0,W,H);
        else if (Mode->Motel.Clash.Active()) ClashDirection(*Mode,0,W,H);
        else if (Mode->Motel.Desk.Active()) DeskDirection(*Mode,0,W,H);
        else if (Mode->Motel.Pardon.Active()) PardonDirection(*Mode,0,W,H);
        else if (Mode->Motel.Landing.Active()) LandingDirection(*Mode,0,W,H);
        else if (Mode->Motel.Rotor.Active()) RotorDirection(*Mode,0,W,H);
        else if (Mode->Motel.Rocco.Active()) RoccoDirection(*Mode,0,W,H);
        else if (Mode->Motel.Roof.Active()) RoofDirection(*Mode,0,W,H);
        else if (Mode->Motel.Grace.Active()) GraceDirection(*Mode,0,W,H);
        else if (Mode->Motel.Price.Active()) PriceDirection(*Mode,0,W,H);
        else if (Mode->Motel.Wharf.Active()) WharfDirection(*Mode,0,W,H);
        else if (Mode->Motel.Gift.Active()) GiftDirection(*Mode,0,W,H);
        else if (Mode->Motel.Reel.Active()) ReelDirection(*Mode,0,W,H);
        else if (Mode->Motel.Halt.Active()) HaltDirection(*Mode,0,W,H);
        else if (Mode->Motel.Spool.Active()) SpoolDirection(*Mode,0,W,H);
        else if (Mode->Motel.Lot.Active()) LotDirection(*Mode,0,W,H);
        else if (Mode->Motel.Silence.Active()) SilenceDirection(*Mode,0,W,H);
        else if (Mode->Motel.Apron.Active()) ApronDirection(*Mode,0,W,H);
        else if (Mode->Motel.Cargo.Active()) CargoDirection(*Mode,0,W,H);
        else if (Mode->Motel.Relay.Active()) RelayDirection(*Mode,0,W,H);
        else if (Mode->Motel.Midnight.Active()) MidnightDirection(*Mode,0,W,H);
        else if (Mode->Motel.Airlift.Active()) AirliftDirection(*Mode,0,W,H);
        else if (Mode->Motel.Left.Active()) LeftDirection(*Mode,0,W,H);
        else if (Mode->Motel.Meet.Active()) MeetDirection(*Mode,0,W,H);
        else if (Mode->Motel.Score.Active()) ScoreDirection(*Mode,0,W,H);
        else if (Mode->Motel.Heir.Active()) HeirDirection(*Mode,0,W,H);
        else if (Mode->Motel.Cinema.Active()) CinemaDirection(*Mode,0,W,H);
        else if (Mode->Motel.Solo.Active()) SoloDirection(*Mode,0,W,H);
        else if (Mode->Motel.Tour.Active()) TourDirection(*Mode,0,W,H);
        else if (Mode->Motel.Suite.Active()) SuiteDirection(*Mode,0,W,H);
        else if (Mode->Motel.Studio.Active()) StudioDirection(*Mode,0,W,H);
        else if (Mode->Motel.Window.Active()) WindowDirection(*Mode,0,W,H);
        else if (Mode->Motel.Contract.Active()) ContractDirection(*Mode,0,W,H);
        else if (Mode->Motel.Concert.Active()) OpenAirDirection(*Mode,0,W,H);
        else if (Mode->Motel.Change.Active()) SpareDirection(*Mode,0,W,H);
        else if (Mode->Motel.Knock.Active()) LatchDirection(*Mode,0,W,H);
        else if (Mode->Motel.Dub.Active()) WallDirection(*Mode,0,W,H);
        else if (Mode->Motel.Visit.Active()) LetterDirection(*Mode,0,W,H);
        else if (Mode->Motel.Showcase.Active()) DuetDirection(*Mode,0,W,H);
        else if (Mode->Motel.Proof.Active()) ProofDirection(*Mode,0,W,H);
        else if (Mode->Motel.Appraisal.Active()) AppraisalDirection(*Mode,0,W,H);
        else if (Mode->Motel.Market.Active()) MarketDirection(*Mode,0,W,H);
        else if (Mode->Motel.Warm.Active()) WarmDirection(*Mode,0,W,H);
        else if (Mode->Motel.Spot.Active()) SpotDirection(*Mode,0,W,H);
        else if (Mode->Motel.Home.Active()) HomeDirection(*Mode,0,W,H);
        else if (Mode->Motel.Escape.Local()) CheckoutDirection(*Mode,0,W,H);
        else if (Mode->Motel.Show.Active()) DelightsDirection(*Mode,0,W,H);
        else if (Mode->Motel.Steps.Active()) StepsDirection(*Mode,0,W,H);
        else if (Mode->Motel.Trip.Inside()) DawnDirection(*Mode,0,W,H);
        else StarletDirection(*Mode,Mode->Motel.PanelTop(H,!Mode->ChapterWarning.IsEmpty()));
        return;
    }
    if (Mode->bChapters && Mode->WestRun.Active())
    {
        WestDirection(*Mode,22.f);
        return;
    }
    if (Mode->bChapters && Mode->River.Open())
    {
        DrawRiver(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && Mode->RowScene.Open())
    {
        DrawRow(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && Mode->bBoxMenu)
    {
        DrawBoxMenu(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && (Mode->Gate.Scene.Open || Mode->Gate.Menu!=PosadkaGate::Desk::Closed))
    {
        DrawGate(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && (Mode->Cafe.Open || Mode->bCafeMenu))
    {
        DrawCafe(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && (Mode->Freight.Offer || Mode->Verse.Now!=PosadkaVerse::Recording::State::Idle))
    {
        DrawFreight(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && Mode->Debt.Active())
    {
        DrawDebt(*Mode,W,H);
        return;
    }
    if (Mode->bChapters && Mode->Chapters.Open)
    {
        DrawChapters(*Mode,W,H);
        return;
    }
    const auto& Moment=Mode->Reunion.Now();
    if (Moment.Active() && IsValid(Mode->Walker) && !Mode->bMap && !Mode->Pursuit.Stars)
    {
        const float Bar=FMath::Max(0.f,(H-W/2.39f)*.5f);
        Box(0,0,W,Bar,FLinearColor::Black);
        Box(0,H-Bar,W,Bar,FLinearColor::Black);
        const float Centre=W*.5f;
        const float Width=FMath::Min(800.f,W-32.f);
        const float Y=H-FMath::Max(74.f,Bar*.62f+36.f);
        Box(Centre-Width*.5f,Y,Width,68,Panel);
        Label(Moment.SpeakerUtug() ? TEXT("Утюг"):TEXT("Царёв"),Centre,Y+17,17,Cyan,Width-20,true);
        Label(UTF8_TO_TCHAR(Moment.Words()),Centre,Y+45,21,White,Width-20,true);
        Label(TEXT("Backspace   Пропустить"),W-219,25,15,Grey,205);
        return;
    }
    if (Mode->bStory || (Mode->bChapters && Mode->Remix.Open()))
    {
        if (Mode->Remix.Open())
        {
            const auto& Take=Mode->Remix;
            const float Mid=W*.5f;
            const auto Gate=PosadkaFirst::Gate(W,H);
            Box(0,0,W,Gate.Band,FLinearColor::Black);
            Box(0,H-Gate.Band,W,Gate.Band,FLinearColor::Black);
            if (Gate.Side>0.f)
            {
                Box(0,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
                Box(W-Gate.Side,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
            }
            const auto Tone=Take.Window() || Take.Sampled ? Cyan:White;
            Label(TEXT("НА СПОР"),Mid-583,39,18,Amber,188);
            Label(UTF8_TO_TCHAR(Take.Prompt()),Mid,39,Take.Window() ? 23:20,Tone,558,true);
            Label(TEXT("R   Заново      Backspace   Пропустить"),Mid+296,39,16,Grey,293);
            if (Take.Window()) Box(Mid-256,60,512.f*float((Take.Out-Take.Time)/(Take.Out-Take.In)),3,Tone);
            Label(UTF8_TO_TCHAR(PosadkaStory::Name(Take.Speaker())),Mid,H-58,17,Amber,790,true);
            Label(UTF8_TO_TCHAR(Take.Line()),Mid,H-29,24,White,790,true);
            return;
        }
        if (Mode->Debut.Open())
        {
            const auto& Take=Mode->Debut;
            const float Mid=W*.5f;
            const auto Gate=PosadkaFirst::Gate(W,H);
            Box(0,0,W,Gate.Band,FLinearColor::Black);
            Box(0,H-Gate.Band,W,Gate.Band,FLinearColor::Black);
            if (Gate.Side>0.f)
            {
                Box(0,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
                Box(W-Gate.Side,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
            }
            const bool bReady=(Take.Window() && !Take.Early()) || Take.HoldingKey();
            const bool bWarning=Take.Early() || (Take.Late() && !Take.KeyLine());
            const auto Tone=bWarning ? Amber:bReady ? Cyan:White;
            Label(TEXT("ПЕРВЫЙ РЯД"),Mid-583,39,18,Amber,188);
            Label(UTF8_TO_TCHAR(Take.Prompt()),Mid,39,bReady ? 24:20,Tone,558,true);
            Label(TEXT("R   Заново      Backspace   Пропустить"),Mid+296,39,16,Grey,293);
            if (Take.Window()) Box(Mid-256,60,512.f*float(Take.Remaining()),3,Tone);
            if (*Take.Line())
            {
                Label(UTF8_TO_TCHAR(PosadkaStory::Name(Take.Speaker())),Mid,H-58,17,Amber,790,true);
                Label(UTF8_TO_TCHAR(Take.Line()),Mid,H-29,24,White,790,true);
            }
            return;
        }
        if (Mode->Errand.Open()) { DrawSideJob(*Mode,W,H); return; }
        if (Mode->Order.Open()) { DrawWaybill(*Mode,W,H); return; }
        if (Mode->Reel.Open()) { DrawProjector(*Mode,W,H); return; }
        auto* LocalPlayer=GetOwningPlayerController();
        if (LocalPlayer && LocalPlayer->IsInputKeyDown(EKeys::I) && !Mode->Walker &&
            !Mode->InMemory() && Mode->Variant==PosadkaLineup::Torp && Mode->CanPassKey())
        {
            DrawDraft(*Mode,W,H);
            return;
        }
        DrawStory(*Mode,W,H);
        if (Mode->InMemory() || Mode->Story.Framed()) return;
    }
    if (Mode->bFreeDuo && IsValid(Mode->Car) && !Mode->Pursuit.Stars)
    {
        const bool bWarning=!Mode->StoryWarning.IsEmpty();
        Box(26,100,386,bWarning ? 70 : 39,Panel);
        Label(UTF8_TO_TCHAR(PosadkaStory::Name(Mode->Story.Lead)),46,119,18,Cyan,84);
        Label(DuoHint(*Mode),139,119,16,White,260);
        if (bWarning) Label(Mode->StoryWarning,46,149,16,Amber,345);
        if (Mode->bChapters)
        {
            const float Top=bWarning ? 176.f:145.f;
            if (Mode->Chapters.Book.Page==0 || Mode->Chapters.Book.Page==9) CafeDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==1 || Mode->Chapters.Book.Page==2) DebtDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page>=25 && Mode->Chapters.Book.Page<=27) BulletinDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==28) DawnDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==58) EscapeDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==53) BankYardDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==57) EightDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==56) BraceDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==55) CourtesyDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==54) BusStopDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==52) AdvanceDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==59) FundDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==61) CylinderDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==74) BackwaterDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==75) PierDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==81) LineDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==93) SummitDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==92) ClashDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==91) DeskDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==90) PardonDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==89) LandingDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==88) RotorDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==87) RoccoDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==86) RoofDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==85) GraceDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==84) PriceDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==83) WharfDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==82) GiftDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==80) ReelDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==79) HaltDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==78) SpoolDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==77) LotDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==76) SilenceDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==73) ApronDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==72) CargoDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==71) RelayDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==70) MidnightDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==69) AirliftDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==68) LeftDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==67) MeetDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==66) ScoreDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==65) HeirDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==64) CinemaDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==63) SoloDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==62) TourDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==60) SuiteDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==51) StudioDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==50) WindowDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==49) ContractDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==48) OpenAirDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==47) ConvoyDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==46) SidingDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==45) SpareDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==44) LatchDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==43) WallDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==42) LetterDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==41) DuetDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==40) ProofDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==39) AppraisalDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==38) MarketDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==37) WarmDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==36) SpotDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==35) DeliveryDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==34) HomeDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==33) CheckoutDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==32) FamiliarDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==31) FairDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==30) DelightsDirection(*Mode,Top,W,H);
            else if (Mode->Chapters.Book.Page==29) StepsDirection(*Mode,Top,W,H);
            else if (PosadkaStarlet::Page(Mode->Chapters.Book.Page)) StarletDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==22) WestDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==21) WardDirection(*Mode,Top);
            else if (PosadkaSmoke::Page(Mode->Chapters.Book.Page)) AshDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==18) BeatDirection(*Mode,Top);
            else if (PosadkaRiver::Page(Mode->Chapters.Book.Page)) RiverDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==13 || Mode->Chapters.Book.Page==14) RowDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==10 || Mode->Chapters.Book.Page==11) BoxDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page>=6 && Mode->Chapters.Book.Page<=8) GateDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==5) DitchDirection(*Mode,Top);
            else if (Mode->Chapters.Book.Page==3 || Mode->Chapters.Book.Page==4) FreightDirection(*Mode,Top,W,H);
            else
            {
                const bool Warn=!Mode->ChapterWarning.IsEmpty();
                Box(26,Top,386,Warn ? 69.f:38.f,Panel);
                Label(TEXT("На двоих    ·    I в стоящей Читырке"),46,Top+19,16,White,345);
                if (Warn) Label(Mode->ChapterWarning,46,Top+49,16,Amber,345);
            }
        }
    }
    Box(26, 24, 386, 70, Panel);
    Box(26, 24, 4, 70, Cyan);
    if (!Mode->Pursuit.Stars)
    {
        Box(W-508, 24, 482, 38, Panel);
        Label(TEXT("F8    ") + Mode->Quality, W-492, 43, 17, White, 450);
    }
    const auto Conditions=Mode->Weather.Read();
    const int Minutes=Conditions.Clock();
    const FString Surface=Mode->Weather.Rain.Value()>.025 ? FString(TEXT("ДОЖДЬ")) : Conditions.Wet<.005 ? FString(TEXT("СУХО")) :
        FString::Printf(TEXT("ВЛАЖНОСТЬ  %d%%"),FMath::RoundToInt32(Conditions.Wet*100.));
    Label(FString::Printf(TEXT("ХАРОВСК    /    %02d:%02d    /    %s"),Minutes/60,Minutes%60,*Surface),
          46,45,16,Cyan,350);
    Label(Mode->Route, 46, 73, 24, White, 320);
    const auto& Chase=Mode->Pursuit;
    if (Chase.Stars)
    {
        if (Mode->bChapters && Mode->Chapters.Book.Page==58) EscapeDirection(*Mode,104.f);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==53) BankYardDirection(*Mode,104.f);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==57) EightDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==56) BraceDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==55) CourtesyDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==54) BusStopDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==52) AdvanceDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==59) FundDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==61) CylinderDirection(*Mode,104.f);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==74) BackwaterDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==75) PierDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==81) LineDirection(*Mode,104.f);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==93) SummitDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==92) ClashDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==91) DeskDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==90) PardonDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==89) LandingDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==88) RotorDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==87) RoccoDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==86) RoofDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==85) GraceDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==84) PriceDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==83) WharfDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==82) GiftDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==80) ReelDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==79) HaltDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==78) SpoolDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==77) LotDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==76) SilenceDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==73) ApronDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==72) CargoDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==71) RelayDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==70) MidnightDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==69) AirliftDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==68) LeftDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==67) MeetDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==66) ScoreDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==65) HeirDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==64) CinemaDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==63) SoloDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==62) TourDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==60) SuiteDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==51) StudioDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==50) WindowDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==49) ContractDirection(*Mode,104.f,W,H);
        else if (Mode->bChapters && Mode->Chapters.Book.Page==48) OpenAirDirection(*Mode,104.f,W,H);
        Box(W-325,26,299,68,Panel);
        Label(FString::Printf(TEXT("РОЗЫСК   %d / 5      ДПС   %d"),Chase.Stars,Chase.Count()),
              W-306,47,18,Chase.Lost>0. ? Grey : Amber,262);
        for (int32 I=0;I<5;++I) Box(W-305+54*I,72,48,5,I<Chase.Stars ? Amber : Grey);
        if (Mode->BlockDistance>=0.)
        {
            Box(W*.5f-155,31,310,40,Panel);
            Label(FString::Printf(TEXT("ЗАГРАЖДЕНИЕ И ШИПЫ   %d м"),FMath::RoundToInt32(Mode->BlockDistance)),
                  W*.5f,51,18,Amber,289,true);
        }
    }
    Box(26, H-104, 628, 78, Panel);
    if (IsValid(Mode->Walker))
    {
        Label(TEXT("WASD   Идти    Shift   Бег    Пробел   Прыжок    V   Камера"), 46, H-81, 19, White, 580);
        if (Mode->Walker->ThirdPerson())
        {
            Box(26,H-146,400,40,Panel);
            Label(TEXT("Мышь   Обзор      Колесо   Приближение"),46,H-129,16,White,367);
        }
        Label(TEXT("M   Карта    K   Время    N   День / ночь    B   Влага    J   Дождь    R   На старт"), 46, H-49, 18, Cyan, 580);
        if (IsValid(Mode->Companion))
        {
            const auto* Mate=Mode->Companion;
            Box(W-335,H-146,309,40,Panel);
            Label(Mode->Walker->GetDistanceTo(Mate)>PosadkaFollow::CallRange ? TEXT("Подойди ближе к напарнику") :
                Mate->PathBlocked() ? TEXT("Путь закрыт   ·   Q   Ждать") :
                Mate->Follows() ? TEXT("Q    Подожди здесь") : TEXT("Q    За мной"),
                W-313,H-126,18,Mate->PathBlocked() ? Amber : Cyan,271);
        }
        if (IsValid(Mode->Car))
        {
            Box(W-335, H-104, 309, 78, Panel);
            const int32 Range = FMath::RoundToInt(Mode->Walker->GetDistanceTo(Mode->Car)*.01f);
            const bool Ready=Mode->CanBoard();
            const bool Near=Ready || Mode->Walker->CanReturn(Mode->Car);
            FString Prompt = Ready
                ? FString(TEXT("F    Сесть в машину")) : FString::Printf(TEXT("До машины   %d м"), Range);
            if (Mode->Boarding.Waiting()) Prompt=TEXT("F    Отменить посадку");
            else if (!Ready && Near && IsValid(Mode->Companion) && !Mode->Companion->ReadyToBoard(Mode->Car))
                Prompt=Mode->Walker->GetDistanceTo(Mode->Companion)>PosadkaFollow::CallRange ?
                    TEXT("Вернись к напарнику") : Mode->Companion->Follows() ? TEXT("Дождись напарника") : TEXT("Q    Позови напарника");
            else if (!Ready && Near) Prompt=TEXT("Остановись у машины");
            FString Info=Mode->Model;
            if (!Mode->Pursuit.Stars && !Mode->Car->TyreState().Overturned &&
                Mode->Walker->GetVelocity().SizeSquared()<1. && Near)
                if (const auto* Avatar=Mode->Walker->FindComponentByClass<UPosadkaHero>())
                    Info=FString::Printf(TEXT("O   Одежда   ·   %s"),*Avatar->OutfitName());
            if (Mode->OutfitWarning>0.f) Info=TEXT("Комплекты недоступны");
            Label(Info, W-313, H-81, 18, White, 265);
            Label(Prompt, W-313, H-49, 21, Amber, 265);
        }
        return;
    }
    Label(TEXT("WASD    Ехать    Пробел    Ручник    F    Выйти    L    Фары    R    На старт"), 46, H-81, 19, White, 588);
    Label(TEXT("M Карта   G Гараж   K Время   N Ночь   B Влага   J Дождь   PgDn Улица"), 46, H-49, 18, Cyan, 588);
    if (IsValid(Mode->Car))
    {
        const bool Nitro=Mode->Car->ModelIndex()==0 && Mode->Style.Performance.Level[12]>0;
        const float TitleY=H-(Nitro ? 226.f : 184.f);
        const auto& Tyres=Mode->Car->TyreState();
        if (Tyres.Mask)
        {
            Box(W-245,TitleY-72,219,70,Panel);
            Label(Tyres.Overturned ? TEXT("R   На старт и ремонт") : TEXT("ПРОКОЛ   /   давление"),
                  W-232,TitleY-53,16,Amber,194);
            const TCHAR* Keys[]={TEXT("ПЛ"),TEXT("ПП"),TEXT("ЗЛ"),TEXT("ЗП")};
            for (int32 I=0;I<4;++I)
            {
                const bool Flat=(Tyres.Mask&(1u<<I))!=0;
                Label(Keys[I],W-210+49*I,TitleY-30,14,Flat ? Amber : Grey,40,true);
                Box(W-230+49*I,TitleY-15,40,4,Grey);
                Box(W-230+49*I,TitleY-15,40.f*float(Tyres.Air[I]),4,Flat ? Amber : Cyan);
            }
        }
        Box(W-245,TitleY,219,36,Panel);
        Box(W-245,TitleY,4,36,Cyan);
        Label(Mode->Model,W-232,TitleY+18,18,White,193);
        const int32 Rpm=FMath::RoundToInt(Mode->Car->Tachometer());
        Box(W-245,H-146,219,40,Panel);
        Label(FString::Printf(TEXT("%d об/мин"),Rpm),W-232,H-129,16,White,193);
        Box(W-232,H-117,193,4,Grey);
        Box(W-232,H-117,193*FMath::Clamp(Rpm/6500.f,0.f,1.f),4,Rpm>5800 ? Amber : Cyan);
        if (Nitro)
        {
            const float Tank=float(Mode->Car->Reserve());
            Box(W-245,H-188,219,40,Panel);
            Label(FString::Printf(TEXT("Shift    Закись    %d%%"),FMath::RoundToInt(100*Tank)),
                  W-232,H-171,16,Mode->Car->IsSpraying() ? Amber : White,193);
            Box(W-232,H-159,193,4,Grey);
            Box(W-232,H-159,193*Tank,4,Mode->Car->IsSpraying() ? Amber : Cyan);
        }
        Box(W-245, H-104, 219, 78, Panel);
        Box(W-233, H-88, 38, 46, Cyan);
        const int32 Gear = Mode->Car->GetGear();
        Label(Gear < 0 ? FString(TEXT("R")) : FString::FromInt(Gear), W-214, H-65, 28, Ink, 30, true);
        Label(FString::FromInt(FMath::RoundToInt(Mode->Car->GetSpeedKmh())), W-138, H-65, 52, White, 98, true);
        Label(TEXT("км/ч"), W-85, H-58, 18, Grey, 49);
    }
}

void APosadkaHud::ReadMap(const TSharedPtr<FJsonObject>& Data)
{
    // JSON читается один раз. Масштаб и положение на экране зависят от окна.
    MapSource = Data;
    RoadSegments.Reset();
    Places.Reset();
    Bounds.Init();
    using FValues = TArray<TSharedPtr<FJsonValue>>;
    const FValues* Roads = nullptr;
    if (Data->TryGetArrayField(TEXT("roads"), Roads))
    {
        for (const auto& Road : *Roads)
        {
            FVector2D Last = FVector2D::ZeroVector;
            bool bHasLast = false;
            for (const auto& Vertex : Road->AsArray())
            {
                const auto& Pair = Vertex->AsArray();
                if (Pair.Num() < 2) continue;
                const FVector2D P = EastSouth(Pair[0]->AsNumber(), Pair[1]->AsNumber());
                Bounds += P;
                if (bHasLast)
                {
                    RoadSegments.Add(Last);
                    RoadSegments.Add(P);
                }
                Last = P;
                bHasLast = true;
            }
        }
    }
    const FValues* Points = nullptr;
    if (Data->TryGetArrayField(TEXT("poi"), Points))
    {
        for (const auto& Point : *Points)
        {
            const auto& Object = Point->AsObject();
            const auto& P = Object->GetArrayField(TEXT("position"));
            if (P.Num() < 2) continue;
            const FString Id = Object->GetStringField(TEXT("id"));
            FPlace Place{EastSouth(P[0]->AsNumber(), P[1]->AsNumber()),
                         PlaceName(Id, Object->GetStringField(TEXT("label"))), Id == TEXT("гараж"), Id};
            Bounds += Place.Point;
            if (Place.bGarage) Places.Insert(Place, 0);
            else Places.Add(Place);
        }
    }
}

void APosadkaHud::DrawMap(const APosadkaMode& Mode, float W, float H)
{
    if (MapSource.Pin() != Mode.Data) ReadMap(Mode.Data);
    const float Right = W-338, Bottom = H-68;
    Box(0, 0, W, H, Panel);
    Box(24, 76, Right-24, Bottom-76, FLinearColor(.014f, .029f, .046f));
    Box(Right+12, 76, 302, Bottom-76, Ink);
    Label(TEXT("ХАРОВСК"), 34, 40, 32, White, 260);
    Label(TEXT("M    Закрыть карту"), W-240, 40, 21, Cyan, 212);
    Label(TEXT("© Участники OpenStreetMap, ODbL"), 32, H-34, 16, Grey, 355);
    Label(TEXT("С"), 52, 104, 20, White, 22, true);
    Line({52,119}, {52,145}, White, 2);
    Line({52,119}, {45,129}, White, 2);
    Line({52,119}, {59,129}, White, 2);
    if (RoadSegments.IsEmpty() && Places.IsEmpty()) return;

    const FVector2D Extent = Bounds.GetSize();
    const double Zoom = FMath::Min((Right-100) / FMath::Max(1.,Extent.X), (Bottom-124) / FMath::Max(1.,Extent.Y));
    const FVector2D Origin = FVector2D((Right+24)*.5, (Bottom+76)*.5) - Bounds.GetCenter()*Zoom;
    auto Project = [&](FVector2D P) { return Origin + P*Zoom; };
    for (int32 I = 0; I < RoadSegments.Num(); I += 2)
        Line(Project(RoadSegments[I]), Project(RoadSegments[I+1]), FLinearColor(.19f,.31f,.39f), 2.3f);
    const float End = 42.f + 50000.f*Zoom;
    Line({42,Bottom-18}, {End,Bottom-18}, Grey, 2);
    Line({42,Bottom-23}, {42,Bottom-13}, Grey, 2);
    Line({End,Bottom-23}, {End,Bottom-13}, Grey, 2);
    Label(TEXT("500 м"), 42, Bottom-36, 16, White, 76);

    TArray<FBox2D> Occupied;
    const AActor* Subject = IsValid(Mode.Walker) ? static_cast<AActor*>(Mode.Walker) : static_cast<AActor*>(Mode.Car);
    const bool bDriving = IsValid(Subject) && !Mode.bGarage;
    FVector2D DriverScreen = FVector2D::ZeroVector;
    if (bDriving)
    {
        const FVector DriverLocation = Subject->GetActorLocation();
        DriverScreen = Project(EastSouth(DriverLocation.X,DriverLocation.Y));
        const FVector2D Padding(19,19);
        Occupied.Emplace(DriverScreen - Padding, DriverScreen + Padding);
    }

    // В центре Харовска несколько мест попадают в один значок. Оставляем на месте
    // точку на улице, выносим номер в ближайшее свободное место и соединяем линией.
    TArray<FVector2D> Tags;
    if (Mode.bChapters && (Mode.Fair.Active() || Mode.Motel.Trip.Route || (Mode.Chapters.Book.Page>=42 && Mode.Chapters.Book.Page<=92) || Mode.Chapters.Book.Page==41 || Mode.Chapters.Book.Page==40 || Mode.Chapters.Book.Page==39 || Mode.Chapters.Book.Page==38 || Mode.Chapters.Book.Page==37 || Mode.Chapters.Book.Page==36 || Mode.Chapters.Book.Page==35 || Mode.Chapters.Book.Page==34 || Mode.Chapters.Book.Page==33 || Mode.Chapters.Book.Page==21 || Mode.Chapters.Book.Page==22 || PosadkaSmoke::Page(Mode.Chapters.Book.Page) ||
        PosadkaRiver::Page(Mode.Chapters.Book.Page) || (Mode.Chapters.Book.Page==18 && !Mode.BeatRide.Taken)))
    {
        const auto Stop=[&](PosadkaRiver::Site Place,const FString& Name,bool Alternate)
        {
            const auto Pin=Project(EastSouth(100.*Place.X,100.*Place.Y));
            const double X=FMath::Clamp(Pin.X-71.,28.,double(Right)-146.);
            const double Y=FMath::Clamp(Pin.Y+(Alternate ? -48.:22.),78.,double(Bottom)-30.);
            const auto Tint=Alternate ? Amber:Cyan;
            Line(Pin,FVector2D(X+71.,Y+13.),Tint,1.8f);
            Box(Pin.X-4.,Pin.Y-4.,8,8,Tint);
            // У проходной №28 номер «леспром» иначе закроет метку задания.
            Occupied.Emplace(Pin-FVector2D(6,6),Pin+FVector2D(6,6));
            Box(X,Y,142,26,Ink);
            Label(Name,X+71,Y+13,16,Tint,140,true);
            Occupied.Emplace(FVector2D(X,Y),FVector2D(X+142,Y+26));
        };
        const auto N=Mode.Chapters.Book.Page;
        if (N==15) Stop(PosadkaRiver::Bus,TEXT("Автобус"),true);
        if (Mode.Fair.Active())
        {
            const auto P=Mode.Fair.Target();
            Stop({P.X,P.Y,0.},UTF8_TO_TCHAR(Mode.Fair.Name()),false);
        }
        else if (N==91 || N==92)
        {
            const auto P=PosadkaPardon::Venue;
            if (!Mode.Chapters.Open) Stop({P.X,P.Y,0.},N==92 ? TEXT("Побег из конвоя"):TEXT("Допрос"),false);
        }
        else if (N==82)
        {
            const auto P=PosadkaLine::Venue;
            if (!Mode.Chapters.Open) Stop({P.X,P.Y,0.},TEXT("Привал"),false);
        }
        else if (N==81 && !Mode.Chapters.Open)
        {
            namespace Exit=PosadkaLine;
            const auto& O=Mode.LineOrder;
            const auto& V=Mode.LineRun;
            const auto P=V.Target(O);
            const bool Drive=O.Active() && !V.Pending(O);
            if (Drive)
            {
                const auto Path=Exit::Route(O.Pick);
                for (size_t J=1;J<Path.size();++J)
                {
                    const auto A=Path[J-1],B=Path[J];
                    Line(Project(EastSouth(A.X*100.,A.Y*100.)),Project(EastSouth(B.X*100.,B.Y*100.)),Amber,2.4f);
                }
            }
            Stop({P.X,P.Y,0.},!Drive ? (O.Past() ? TEXT("Возврат"):TEXT("Старт у ДК")):
                O.Past() ? TEXT("Окраина"):!V.Turned ? TEXT("Поворот"):
                O.Pick==1 ? TEXT("Пост №3"):O.Pick==2 ? TEXT("Двор"):TEXT("Гаражи"),false);
        }
        else if (N==59)
        {
            if (!Mode.Chapters.Open)
            {
                const auto Way=PosadkaFund::Road::Path(Mode.FundOrder);
                for (size_t J=1;J<Way.size();++J)
                {
                    const auto A=Way[J-1],B=Way[J];
                    Line(Project(EastSouth(A.X*100.,A.Y*100.)),Project(EastSouth(B.X*100.,B.Y*100.)),Amber,2.4f);
                }
                const auto Q=Mode.FundOrder.Trip ? PosadkaFund::Stadium:PosadkaFund::Venue;
                Stop({Q.X,Q.Y,0.},Mode.FundOrder.Trip ? TEXT("Стадион"):TEXT("Гараж БПАН"),false);
            }
        }
        else if (N==58)
        {
            namespace Via=PosadkaEscape::Road;
            const auto& O=Mode.EscapeOrder;
            const auto P=Mode.EscapeRun.Goal(O);
            if (!O.Active() || Mode.EscapeRun.Pending(O))
                Stop({P.X,P.Y,0.},O.Swapped ? UTF8_TO_TCHAR(Via::Name(O.Route)):TEXT("Банк «Рубеж»"),false);
            else
            {
                const auto Way=Via::Path(O.Route,O.Swapped);
                for (size_t J=1;J<Way.size();++J)
                {
                    const auto A=Way[J-1],B=Way[J];
                    Line(Project(EastSouth(A.X*100.,A.Y*100.)),Project(EastSouth(B.X*100.,B.Y*100.)),Amber,2.4f);
                }
                Stop({P.X,P.Y,0.},O.Swapped ? TEXT("Дом Ромы"):UTF8_TO_TCHAR(Via::Name(O.Route)),false);
                if (!O.Swapped)
                {
                    const auto Other=Via::Yard(3-O.Route);
                    Stop({Other.X,Other.Y,0.},UTF8_TO_TCHAR(Via::Name(3-O.Route)),true);
                }
            }
        }
        else if (N==55 || N==56 || N==57)
        {
            const auto P=PosadkaCourtesy::Venue;
            Stop({P.X,P.Y,0.},TEXT("Банк «Рубеж»"),false);
        }
        else if (N==54)
        {
            const auto P=PosadkaBusStop::Venue;
            Stop({P.X,P.Y,0.},TEXT("Школьный рейс"),false);
        }
        else if (N==86)
        {
            const auto P=PosadkaGrace::Venue;
            if (!Mode.Chapters.Open) Stop({P.X,P.Y,0.},TEXT("Крыша башни"),false);
        }
        else if (N==84)
        {
            const auto P=PosadkaWharf::Venue;
            if (!Mode.Chapters.Open) Stop({P.X,P.Y,0.},TEXT("Кабинет Гоши"),false);
        }
        else if (N==50 || N==51 || N==52 || N==53 || N==60 || N==61 || N==62 || N==63 || N==64 || N==65 || N==66 || N==67 || N==68 || N==69 || N==70 || N==71 || N==72 || N==73 || N==74 || N==75 || N==76 || N==77 || N==78 || N==79 || N==80 || N==83 || N==85 || N==87 || N==88 || N==89 || N==90)
        {
            const auto DrawWay=[&](const auto& Way,const auto& P,const FString& Title)
            {
                for (size_t J=1;J<std::size(Way);++J)
                {
                    const auto A=Way[J-1],B=Way[J];
                    Line(Project(EastSouth(A.X*100.,A.Y*100.)),Project(EastSouth(B.X*100.,B.Y*100.)),Amber,2.4f);
                }
                Stop({P.X,P.Y,0.},Title,false);
            };
            if (N==90)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaPardon::Route,PosadkaPardon::Venue,TEXT("Октябрьская площадь"));
            }
            else if (N==89)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaLanding::Route,PosadkaLanding::Venue,TEXT("Стоянка у стадиона"));
            }
            else if (N==88)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaRotor::Route,PosadkaRotor::Venue,TEXT("Поле у стадиона"));
            }
            else if (N==87)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaRocco::Route,PosadkaRocco::Venue,TEXT("Показ у стадиона"));
            }
            else if (N==85)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaGrace::Route,PosadkaGrace::Venue,TEXT("Башня у «Севера»"));
            }
            else if (N==83)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaWharf::Route,PosadkaWharf::Venue,TEXT("Судоходство"));
            }
            else if (N==80)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaReel::Route,PosadkaReel::Venue,TEXT("Зал ДК"));
            }
            else if (N==79)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaHalt::Route,PosadkaHalt::Venue,TEXT("Седьмая будка"));
            }
            else if (N==78)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaSpool::Route,PosadkaSpool::Venue,TEXT("Студия в ДК"));
            }
            else if (N==77)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaLot::Route,PosadkaLot::Venue,TEXT("Гостиница «Север»"));
            }
            else if (N==76)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaSilence::Route,PosadkaSilence::Venue,TEXT("Гараж БПАН"));
            }
            else if (N==75)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaPier::Route,PosadkaPier::Venue,TEXT("Старый причал"));
            }
            else if (N==74)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaBackwater::Route,PosadkaBackwater::Venue,TEXT("Борт Антона"));
            }
            else if (N==73)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaApron::Route,PosadkaApron::Venue,TEXT("Перрон «Сосен»"));
            }
            else if (N==72)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaRelay::Route,PosadkaCargo::Venue,TEXT("Ангар «Сосен»"));
            }
            else if (N==71)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaRelay::Route,PosadkaRelay::Venue,TEXT("Проходная «Сосен»"));
            }
            else if (N==70)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaMidnight::Route,PosadkaMidnight::Venue,TEXT("Гараж БПАН"));
            }
            else if (N==69)
            {
                if (!Mode.Chapters.Open)
                {
                    if (Mode.AirliftOrder.Aboard) DrawWay(PosadkaAirlift::RouteField,PosadkaAirlift::Field,TEXT("Сосны"));
                    else DrawWay(PosadkaAirlift::RouteYard,PosadkaAirlift::Yard,TEXT("Автобаза"));
                }
            }
            else if (N==68)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaLeft::Route,PosadkaLeft::Venue,TEXT("Студия БПАН в ДК"));
            }
            else if (N==67)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaMeet::Route,PosadkaMeet::Venue,TEXT("Сходка на Ворошилова"));
            }
            else if (N==66)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaScore::Route,PosadkaScore::Venue,TEXT("Бокс Антона"));
            }
            else if (N==65)
            {
                if (!Mode.Chapters.Open)
                {
                    if (IsValid(Mode.Walker) && IsValid(Mode.Car))
                    {
                        const auto At=Mode.Car->GetActorLocation();
                        const bool Park=PosadkaHeir::Distance(.01*At.X,.01*At.Y)<=PosadkaHeir::Radius;
                        const auto P=Park ? PosadkaHeir::Meet:PosadkaHeir::Venue;
                        Stop({P.X,P.Y,0.},Park ? TEXT("Рома"):TEXT("Съезд"),false);
                    }
                    else DrawWay(PosadkaHeir::Route,PosadkaHeir::Venue,TEXT("Съезд к Кубене"));
                }
            }
            else if (N==64)
            {
                if (!Mode.Chapters.Open) Stop({PosadkaCinema::Venue.X,PosadkaCinema::Venue.Y,0.},TEXT("Кинозал ДК"),false);
            }
            else if (N==63)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaSolo::Route,PosadkaSolo::Venue,TEXT("Концерт у ДК"));
            }
            else if (N==61)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaCylinder::Road::Loop,PosadkaCylinder::Home,TEXT("Север"));
            }
            else if (N==60 || N==62)
            {
                if (!Mode.Chapters.Open) DrawWay(PosadkaBankYard::Road::Approach,PosadkaSuite::Venue,TEXT("Север"));
            }
            else if (N==53)
            {
                namespace Yard=PosadkaBankYard;
                const auto& O=Mode.YardOrder;
                const auto Target=Mode.BankYard.Target(O);
                if (!O.Active()) Stop({Target.X,Target.Y,0.},TEXT("Ключи Утюгу"),false);
                else if (O.Step==Yard::Leg::Across || O.Step==Yard::Leg::Passed)
                    DrawWay(Yard::Road::Across,Target,O.Result() ? TEXT("Банк"):TEXT("Настил"));
                else if (O.Step==Yard::Leg::Around || O.Step==Yard::Leg::Called)
                    DrawWay(Yard::Road::Around,Target,O.Result() ? TEXT("Банк"):TEXT("Объезд"));
                else DrawWay(Yard::Road::Approach,Target,TEXT("Развилка"));
            }
            else if (N==52) DrawWay(PosadkaAdvance::Road::Route,PosadkaAdvance::Venue,TEXT("Гараж БПАН"));
            else if (N==51) DrawWay(PosadkaStudio::Road::Route,PosadkaStudio::Venue,TEXT("Радиорубка ДК"));
            else DrawWay(PosadkaWindow::Road::Route,PosadkaWindow::Venue,TEXT("Кафе у банка"));
        }
        else if (N==49)
        {
            const auto P=PosadkaContract::Venue;
            Stop({P.X,P.Y,0.},TEXT("Бокс Антона"),false);
        }
        else if (N==48)
        {
            const auto P=PosadkaOpenAir::Venue;
            Stop({P.X,P.Y,0.},TEXT("Летняя эстрада"),false);
        }
        else if (N==47)
        {
            const auto P=Mode.Convoy.Target();
            Stop({P.X,P.Y,0.},Mode.ConvoyOrder.Active() ? TEXT("Проверка звука"):TEXT("Фургон БПАН"),false);
        }
        else if (N==46)
        {
            const auto P=PosadkaSiding::Road::Stop;
            Stop({P.X,P.Y,0.},TEXT("Дюша у переезда"),false);
        }
        else if (N>=43 && N<=45)
        {
            const auto P=PosadkaWall::Road::Yard;
            Stop({P.X,P.Y,0.},N==45 ? TEXT("Стол у бокса"):N==44 ? TEXT("Ворота Мамы"):TEXT("Шиномонтаж"),false);
        }
        else if (N==42)
        {
            const auto P=PosadkaMothersYard::Road::Yard;
            Stop({P.X,P.Y,0.},TEXT("Двор Мамы"),false);
        }
        else if (N==41)
        {
            const auto P=PosadkaDuet::Road::DK;
            Stop({P.X,P.Y,0.},TEXT("ДК · Без авторских"),false);
        }
        else if (N==40)
        {
            const auto P=PosadkaProof::Road::Bay;
            Stop({P.X,P.Y,0.},TEXT("Вокзал · Зал ожидания"),false);
        }
        else if (N==39)
        {
            const auto P=PosadkaAppraisal::Road::Bay;
            Stop({P.X,P.Y,0.},TEXT("Лавка"),false);
        }
        else if (N==38)
        {
            const auto P=PosadkaMarket::Road::Bay;
            Stop({P.X,P.Y,0.},TEXT("Базарная · Ряды"),false);
        }
        else if (N==37)
        {
            const auto P=PosadkaWarm::Road::Bay;
            Stop({P.X,P.Y,0.},TEXT("Киоск · Вокзал"),false);
        }
        else if (N==36)
        {
            const auto P=PosadkaSpot::Road::DK;
            Stop({P.X,P.Y,0.},TEXT("ДК · Показ"),false);
        }
        else if (N==35)
        {
            const auto P=Mode.Delivery.Target();
            Stop({P.X,P.Y,0.},UTF8_TO_TCHAR(Mode.Delivery.Name()),false);
        }
        else if (N==34)
        {
            const auto P=Mode.ReturnRide.Target(Mode.Chapters.Book);
            Stop({P.X,P.Y,0.},UTF8_TO_TCHAR(Mode.ReturnRide.Name(Mode.Chapters.Book)),false);
        }
        else if (N==33)
        {
            const auto P=Mode.Evac.Target();
            Stop({P.X,P.Y,0.},UTF8_TO_TCHAR(Mode.Evac.Name()),false);
        }
        else if (Mode.Motel.Trip.Route)
        {
            const auto P=PosadkaDawn::Road::Target(Mode.Motel.Trip.Destination());
            Stop({P.X,P.Y,0.},UTF8_TO_TCHAR(Mode.Motel.Trip.Address()),false);
        }
        else if (N==21 || N==22) Stop(PosadkaWard::PullOver,TEXT("Приёмный"),false);
        else if (PosadkaSmoke::Page(N))
        {
            const bool Escort=Mode.AshYard.Now==PosadkaSmoke::Step::Lead;
            Stop(Escort ? PosadkaSmoke::Outside:PosadkaSmoke::PullIn,Escort ? TEXT("Выход"):TEXT("У дома"),false);
        }
        else Stop(N==17 ? PosadkaRiver::Landing:PosadkaRiver::Parking,N==17 ? TEXT("Трап"):TEXT("Турцентр"),false);
    }
    const bool Hospital=Mode.bChapters && Mode.Chapters.Book.Page==18 && Mode.BeatRide.Taken;
    const auto* ChapterId=Hospital ? "црб":Mode.bChapters && (Mode.Chapters.Book.Page!=59 || Mode.Chapters.Open) ? Mode.ChapterPoint():nullptr;
    const FString TargetId=ChapterId ? FString(UTF8_TO_TCHAR(ChapterId)) :
        Mode.bStory ? Mode.StoryPoint() : FString{};
    const auto SideStop=PosadkaStory::SideJob::Destination(Mode.Story);
    const FString JobId=Mode.bStory && SideStop!=PosadkaStory::Stop::End ?
        FString(UTF8_TO_TCHAR(PosadkaStory::PointId(SideStop))):FString{};
    const float Row = (Bottom-126) / FMath::Max(1, Places.Num());
    Label(TEXT("ТОЧКИ ИНТЕРЕСА"), Right+30, 102, 20, White, 255);
    for (int32 I = 0; I < Places.Num(); ++I)
    {
        const auto& Place = Places[I];
        const FVector2D Pin = Project(Place.Point);
        const bool bTarget=!TargetId.IsEmpty() && TargetId==Place.Id;
        const FVector2D Half(Place.bGarage ? 53 : 14, 12);
        FVector2D Tag = Pin;
        bool bFound = false;
        for (int32 Ring = 0; !bFound && Ring < 10; ++Ring)
        {
            // Ищем по контуру расширяющегося прямоугольника.
            for (int32 Y = -Ring; !bFound && Y <= Ring; ++Y)
                for (int32 X = -Ring; X <= Ring; ++X)
                {
                    if (FMath::Max(FMath::Abs(X),FMath::Abs(Y)) != Ring) continue;
                    const FVector2D P = Pin + FVector2D(30*X,26*Y);
                    const FBox2D Candidate(P-Half,P+Half);
                    if (Candidate.Min.X < 26 || Candidate.Max.X > Right-2 ||
                        Candidate.Min.Y < 78 || Candidate.Max.Y > Bottom-2) continue;
                    if (Occupied.ContainsByPredicate([&](const FBox2D& B) { return B.Intersect(Candidate); })) continue;
                    Occupied.Add(Candidate);
                    Tag = P;
                    bFound = true;
                    break;
                }
        }
        Tags.Add(Tag);
        const bool bJob=!JobId.IsEmpty() && JobId==Place.Id;
        const FLinearColor Accent = bTarget ? Cyan : (Place.bGarage || bJob) ? Amber : Grey;
        if (Tag != Pin)
        {
            Line(Pin, Tag, Ink, 3.5f);
            Line(Pin, Tag, Accent, 1.5f);
            Box(Pin.X-2.5f, Pin.Y-2.5f, 5, 5, Accent);
        }
        const float Mid = 119 + Row*(I+.5f);
        if (bTarget || bJob) Box(Right+13,Mid-Row*.43f,4,Row*.86f,Accent);
        if (Place.bGarage) Box(Right+21, Mid-Row*.48f, 284, Row*.96f, FLinearColor(.12f,.062f,.012f));
        Label(FString::Printf(TEXT("%02d"), I+1), Right+45, Mid, 18, Accent, 30, true);
        Label(Place.Name, Right+70, Mid, 18, Place.bGarage ? Amber : White, 234);
    }
    for (int32 I = 0; I < Places.Num(); ++I)
    {
        const FVector2D Tag = Tags[I];
        const bool bShop = Places[I].bGarage;
        const bool bJob=!JobId.IsEmpty() && JobId==Places[I].Id;
        const float HalfWidth = bShop ? 51 : 12;
        const FString Number = FString::Printf(TEXT("%02d"), I+1);
        Box(Tag.X-HalfWidth-1, Tag.Y-11, HalfWidth*2+2, 22, Ink);
        Box(Tag.X-HalfWidth, Tag.Y-10, HalfWidth*2, 20, !TargetId.IsEmpty() && TargetId==Places[I].Id ? Cyan : (bShop || bJob) ? Amber : White);
        Label(bShop ? Number+TEXT("  ГАРАЖ") : Number, Tag.X, Tag.Y, 16, Ink, HalfWidth*2-2, true);
    }
    if (bDriving)
    {
        const FVector Forward = Subject->GetActorForwardVector();
        const FVector2D F = EastSouth(Forward.X, Forward.Y).GetSafeNormal();
        const FVector2D R(-F.Y,F.X);
        const FVector2D Nose = DriverScreen+F*15.;
        for (const float Width : {9.f,5.f})
        {
            const FLinearColor Tint = Width > 5 ? Ink : Cyan;
            Line(Nose,DriverScreen-F*9.+R*9.,Tint,Width);
            Line(Nose,DriverScreen-F*9.-R*9.,Tint,Width);
            Line(Nose,DriverScreen-F*5.,Tint,Width);
        }
        const FString Marker=Mode.Walker ? FString(TEXT("Голубая стрелка — вы")) : TEXT("Голубая стрелка — ")+Mode.Model;
        Label(Marker, Right-310, H-34, 17, Cyan, 295);
        if (!Places.IsEmpty() && Places[0].bGarage)
        {
            const double Metres = (DriverScreen - Project(Places[0].Point)).Size() / Zoom / 100.;
            Label(FString::Printf(TEXT("До гаража по прямой   %d м"), static_cast<int32>(FMath::RoundToInt(Metres))),
                  Right+20, H-34, 19, Amber, 290);
        }
    }
}

void APosadkaHud::DrawStory(const APosadkaMode& Mode,float W,float H)
{
    using PosadkaStory::Phase;
    using PosadkaStory::Stop;
    const auto& C=Mode.Story;
    const float Middle=W*.5f;
    const FString Lead=UTF8_TO_TCHAR(PosadkaStory::Name(C.Lead));
    if (Mode.InMemory())
    {
        const auto& Beat=Mode.Memory;
        const bool bReady=Beat.Open() && !Beat.Early();
        const auto Tone=bReady ? Cyan : (Beat.Early() || Beat.Result()==PosadkaStory::Outcome::Miss ? Amber:White);
        const float Strip=(H-W/2.39f)*.5f;
        if (Strip<74.f) Box(Middle-500,H-74,1000,74,Panel);
        Label(UTF8_TO_TCHAR(Beat.Line()),Middle,H-38,23,White,964,true);
        Box(Middle-350,18,700,48,Panel);
        Label(UTF8_TO_TCHAR(Beat.Prompt()),Middle,41,19,Tone,670,true);
        if (bReady)
        {
            const double Remaining=(Beat.Deadline-Beat.Time)/(Beat.Deadline-Beat.Signal);
            Box(Middle-350,63,700.f*float(Remaining),3,Cyan);
        }
        return;
    }
    const auto ShowPrint=[&](float Left,float Top,float Width)
    {
        const float Height=Width*9.f/16.f;
        Box(Left,Top,Width+6,Height+34,Panel);
        DrawTexture(Mode.StationPhoto,(Left+3)*Unit,(Top+3)*Unit,Width*Unit,Height*Unit,
                    0,0,1,1,FLinearColor::White,BLEND_Opaque);
        const FString Author=UTF8_TO_TCHAR(PosadkaStory::Name(PosadkaStory::Campaign::Other(C.StationDriver)));
        Label(Author+TEXT("   /   Привокзальная площадь"),Left+12,Top+Height+18,16,White,Width-18);
    };
    if (C.Framed())
    {
        const bool bInsert=PosadkaPassenger::PhoneInsert(C);
        const float Ratio=bInsert ? 980.f/514.f:2.39f;
        const float Band=(H-W/Ratio)*.5f;
        if (Band>0.f)
        {
            Box(0,0,W,Band,FLinearColor::Black);
            Box(0,H-Band,W,Band,FLinearColor::Black);
        }
        else if (Band<0.f)
        {
            const float Side=-Band*Ratio;
            Box(0,0,Side,H,FLinearColor::Black);
            Box(W-Side,0,Side,H,FLinearColor::Black);
        }
        if (!Mode.StoryWarning.IsEmpty())
            Label(Mode.StoryWarning,Middle,33,19,Amber,600,true);
        const auto& Review=Mode.Dispute;
        const float PictureRight=Middle+FMath::Min(W,2.39f*H)*.5f;
        const bool bPrint=C.Place==Stop::Square && C.Caught && IsValid(Mode.StationPhoto);
        if (bPrint && !bInsert && C.Mode==Phase::Scene && C.Time<4.)
            ShowPrint(PictureRight-420,FMath::Max(62.f,Band+12),384);
        if (C.Mode==Phase::Choice && Review.Open())
        {
            if (Review.ShowingReceipt(C)) DrawWaybillProof(Mode,PictureRight,FMath::Max(66.f,Band+8));
            const bool bAsk=Review.Asking();
            const auto Line=Review.Exchange(C);
            const float Bottom=H-32;
            using Beat=PosadkaStory::Confrontation::Beat;
            Box(PictureRight-287,18,263,34,Panel);
            Label(TEXT("Backspace    К решению"),PictureRight-155,35,17,Grey,236,true);
            if (bAsk && Review.Now==Beat::Denial)
            {
                if (bPrint) ShowPrint(PictureRight-548,FMath::Max(66.f,Band+8),510);
                else
                {
                    // После загрузки текстура утрачена. Факты и диалог остаются.
                    Box(PictureRight-464,76,440,52,Panel);
                    const FString Source=C.Caught ? FString(TEXT("Вокзал   /   Снимал "))+
                        UTF8_TO_TCHAR(PosadkaStory::Name(PosadkaStory::Campaign::Other(C.StationDriver))) :
                        FString(TEXT("Малярка   /   Снимок при приёмке"));
                    Label(Source,PictureRight-444,102,20,White,402);
                }
            }
            const float Top=Bottom-(bAsk ? 194.f:146.f);
            Box(Middle-477,Top,954,Bottom-Top,Panel);
            Label(UTF8_TO_TCHAR(Line.Speaker),Middle,Top+23,18,Cyan,870,true);
            Label(UTF8_TO_TCHAR(Line.Words),Middle,Top+56,23,White,910,true);
            if (bAsk)
            {
                for (int I=1;I<=2;++I)
                {
                    const float Y=Top+64+44*I;
                    Label(FString::FromInt(I),Middle-280,Y,21,Cyan,24);
                    Label(UTF8_TO_TCHAR(Review.OptionText(C,I)),Middle-238,Y,21,White,547);
                }
            }
            else
            {
                FString Prompt=TEXT("E    Дальше");
                if (Review.Answered())
                {
                    Prompt=Review.Now==Beat::Coda ? TEXT("") :
                           Review.Matched(C) ? TEXT("1    Ещё вопрос        ") : TEXT("1    Другая улика        ");
                    Prompt+=Review.Detour(C) ? TEXT("E    Вернуться за руль и проверить бокс") : TEXT("E    К решению");
                }
                Label(Prompt,Middle,Bottom-36,20,Cyan,907,true);
            }
            return;
        }
        if (C.Mode==Phase::Choice)
        {
            const float Top=H-50-44*C.Choices();
            if (C.Place==Stop::Start || C.Place==Stop::Square)
            {
                const float Y=Top-(C.Place==Stop::Square ? 132.f:43.f);
                Box(Middle-311,Y-21,622,42,Panel);
                Label(TEXT("Решение Царёва"),Middle,Y,19,Cyan,578,true);
            }
            if (C.Place==Stop::Square)
            {
                Box(Middle-311,Top-106,622,86,Panel);
                Label(UTF8_TO_TCHAR(PosadkaStory::BeforeBroadcast(C)),Middle,Top-83,19,Amber,578,true);
                Label(TEXT("E    Оспорить слова Грома"),Middle,Top-42,21,Cyan,572,true);
            }
            Box(Middle-311,Top-16,622,44*C.Choices()+32,Panel);
            for (int I=1;I<=C.Choices();++I)
            {
                const float Y=Top+(I-.5f)*44;
                Label(FString::FromInt(I),Middle-285,Y,22,I==4 ? Amber : Cyan,32);
                Label(UTF8_TO_TCHAR(PosadkaStory::Option(C.Place,I)),Middle-240,Y,22,White,520);
            }
            return;
        }
        const auto Plan=PosadkaStory::CurrentLine(C,Mode.Reel.Solved,Mode.Order.Copied);
        const float Fade=PosadkaStory::Blackout(C);
        if (Fade>0.f) Box(0,0,W,H,FLinearColor(0.f,0.f,0.f,Fade));
        if (Band<84.f) Box(Middle-496,H-84,992,84,Panel);
        Label(UTF8_TO_TCHAR(Plan.Speaker),Middle,H-63,18,Cyan,560,true);
        const auto* DialogueText=Mode.MixerSignal.Reply(C,Mode.Debut.Playback(C,Plan.Words));
        Label(UTF8_TO_TCHAR(DialogueText),Middle,H-31,24,White,960,true);
        if (const auto* Action=Mode.MixerSignal.Prompt(C))
        {
            const float Y=Mode.StoryWarning.IsEmpty() ? 34.f:80.f;
            Box(Middle-215,Y-18,430,36,Panel);
            Label(UTF8_TO_TCHAR(Action),Middle,Y,19,Mode.MixerSignal.Called ? Cyan:Amber,410,true);
        }
        const float Right=Middle+FMath::Min(W,2.39f*H)*.5f;
        Box(Right-235,18,210,32,Panel);
        Label(TEXT("Backspace    Пропустить"),Right-130,34,16,Grey,198,true);
        return;
    }
    const bool bWarning=!Mode.StoryWarning.IsEmpty();
    Box(26,106,548,bWarning ? 113 : 84,Panel);
    Box(26,106,4,84,Cyan);
    Label(Lead,46,128,19,Cyan,120);
    if (bWarning) Label(Mode.StoryWarning,46,199,17,Amber,510);
    const bool bBox=Mode.Dispute.Target(C)!=C.Place;
    const double Distance=Mode.StoryDistance(Mode.Dispute.Target(C));
    if (Distance>0.) Label(FString::Printf(TEXT("%d м"),FMath::RoundToInt32(Distance)),512,128,18,White,92,true);
    if (C.Mode==Phase::Brake)
    {
        if (C.Tripod)
        {
            const float Done=FMath::Clamp(float(C.Focus/C.TripodExposure),0.f,1.f);
            Label(TEXT("Съёмка с места   ·   держи E"),159,128,17,Grey,285);
            const TCHAR* What=C.Time<C.TripodLift ? TEXT("Напарник поднимает телефон") :
                C.Focus>0. ? TEXT("Держи номер в кадре") : TEXT("Ждём просвет. Отпусти E для отмены");
            Label(What,46,160,21,White,508);
            Box(46,179,508,4,Ink);
            if (Done>0.f) Box(46,179,508.f*Done,4,Cyan);
            return;
        }
        const auto& Q=C.Brake;
        const TCHAR* Prompt=Q.TooLate() ? TEXT("Машина ушла из кадра") :
            Q.Early() ? TEXT("Отпусти ручник и нажми снова после сигнала") :
            Q.Open() ? TEXT("Сейчас!   Держи пробел до полной остановки") :
            Q.Progress()==1. && C.Focus<.15 ? TEXT("Держи тормоз. Ждём просвет в потоке") :
            Q.Progress()==1. ? TEXT("Остановись полностью!") : TEXT("Жди сигнала напарника");
        const FString Mate=UTF8_TO_TCHAR(PosadkaStory::Name(C.Partner()));
        Label(Mate+(C.SecondPass ? TEXT(" готов   ·   +0,6 с"):TEXT(" снимает двойника")),159,128,17,Grey,285);
        Label(Prompt,46,160,21,Q.Open() ? Amber : White,508);
        Box(46,179,508,4,Ink);
        Box(26,197+(bWarning ? 29:0),295,31,Panel);
        Label(TEXT("Backspace   Продолжить без фото"),42,212+(bWarning ? 29:0),16,Grey,266);
        if (!Q.TooLate() && Q.Progress()>0.) Box(46,179,508.f*float(Q.Progress()),4,Amber);
        else if (Q.WindowLeft()>0.) Box(46,179,508.f*float(Q.WindowLeft()),4,Cyan);
        return;
    }
    const bool bOnFoot=IsValid(Mode.Walker);
    const bool bDriving=Mode.Variant==PosadkaLineup::Torp;
    const bool bBlocked=Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned;
    const double ToGarage=C.Clue() ? Mode.StoryDistance(Stop::Garage) : -1.;
    const bool bBonus=ToGarage>=0. && ToGarage<=C.Radius(Stop::Garage);
    const bool bHere=bBonus || (C.CanStart() && Distance>=0. && Distance<=C.Radius() && C.Place!=Stop::Station);
    const auto& Trial=Mode.Trial;
    const bool bStudy=bOnFoot && Trial.Next()!=PosadkaStory::Instruction::None;
    const bool bOffer=!bOnFoot && C.Place==Stop::Paint && bHere && Mode.Car->GetVelocity().Size()*.036<1.;
    if (bDriving && !bBlocked && C.Mode==Phase::Travel && (bOffer || bStudy))
    {
        const auto Text=PosadkaStory::Direct(C,Trial);
        Label(UTF8_TO_TCHAR(Text.Key),159,128,17,Cyan,292);
        Label(UTF8_TO_TCHAR(Text.Goal),46,162,20,White,510);
        if (Text.Voice && Text.Words)
        {
            const float Width=FMath::Min(760.f,W-40.f),Top=H-(bOnFoot ? 222.f:194.f);
            Box(Middle-Width*.5f,Top,Width,66,Panel);
            Label(UTF8_TO_TCHAR(Text.Voice),Middle,Top+18,17,Cyan,Width-20.f,true);
            Label(UTF8_TO_TCHAR(Text.Words),Middle,Top+46,21,White,Width-20.f,true);
        }
        if (Trial.Finder())
        {
            const auto Tone=Trial.Next()==PosadkaStory::Instruction::Expose ? Cyan:Amber;
            const float Y=H*.5f;
            // Уголки видоискателя оставляют сам номер и руки на виду.
            for (float X:{-1.f,1.f}) for (float V:{-1.f,1.f})
            {
                const FVector2D At(Middle+X*115.f,Y+V*48.f);
                Line(At,At-FVector2D(X*24.f,0.),Tone,2.f);
                Line(At,At-FVector2D(0.,V*15.f),Tone,2.f);
            }
            Box(Middle-2,Y-2,4,4,Tone);
            Box(Middle-115,Y+59,230,4,Ink);
            if (Trial.Progress()>0.) Box(Middle-115,Y+59,float(230.*Trial.Progress()),4,Tone);
            Label(FString::Printf(TEXT("%.1f м"),Trial.Distance()),Middle,Y+82,16,White,130,true);
        }
        if (Trial.Next()==PosadkaStory::Instruction::Print && Trial.SincePrint()<.17)
            Box(0,0,W,H,FLinearColor(0.f,0.f,0.f,float((.17-Trial.SincePrint())*4.)));
        return;
    }
    FString Hint=TEXT("Tab   Сменить героя на остановке");
    FString Objective=bBox ? TEXT("Бокс № 35   ·   Найди оригинал плёнки") : UTF8_TO_TCHAR(PosadkaStory::Task(C));
    if (bBlocked)
    {
        Hint=TEXT("Задание приостановлено");
        Objective=Mode.Pursuit.Stars ? TEXT("Уйди от погони") : TEXT("Верни машину на колёса");
    }
    else if (!bDriving)
    {
        Hint=DuoHint(Mode);
        Objective=TEXT("Выбери 2114 «Торпеда» в гараже");
    }
    else if (bOnFoot)
        Hint=DuoHint(Mode);
    else if (C.Place==Stop::Station && Distance>=0. && Distance<=110.)
    {
        const bool bStop=Mode.Car->GetVelocity().Size()*.036<1.;
        Hint=Distance<=C.Radius() && bStop ? TEXT("Enter   Ехать к маляру без фото") :
            Mode.StationTaxi() ? TEXT("Ищи оранжевую шашку") : TEXT("Ждём такси у вокзала");
        if (C.TripodArmed)
        {
            Hint=TEXT("Засада   ·   отпусти E для отмены");
            Objective=Distance<=C.Radius() && bStop ? TEXT("Ждём номер такси перед капотом") :
                TEXT("Остановись за 30 м до вокзала");
        }
        else Objective=Distance<=C.Radius() && bStop ? TEXT("Номер впереди   ·   Держи E для снимка") :
            TEXT("На ходу 6–30 км/ч   ·   Зажми E для засады");
    }
    else if (bBox && !bBonus)
        Hint=Mode.StoryDistance(Stop::Square)<=C.Radius() ? TEXT("Enter   Остаться на площади") : TEXT("M   Бокс на карте");
    else if (Mode.CanRecallWedding())
    {
        Hint=TEXT("Enter   Свадьба     Tab   Смена героя");
        if (Mode.bKrosObstructed) Objective=TEXT("Для повтора найди свободное место у «Кубены»");
    }
    else if (bHere && Mode.Car->GetVelocity().Size()*.036<1.)
        Hint=bBonus ? TEXT("Enter   Осмотреть бокс № 35") : TEXT("Enter   Начать       Tab   Смена героя");
    else if (!C.CanStart())
        Hint=TEXT("На остановке   ·   Tab   ")+FString(UTF8_TO_TCHAR(PosadkaStory::Name(C.Partner())));
    else if (C.Clue())
        Hint=TEXT("Каспер оставил свёрток в гараже");
    if (bDriving && !bBlocked && C.Mode==Phase::Travel)
    {
        using Job=PosadkaStory::SideJob;
        const auto Extra=Job::Destination(C);
        if (!bOnFoot && Extra!=Stop::End)
        {
            const double Metres=Mode.StoryDistance(Extra);
            if (Metres>=0.)
            {
                const float Top=bWarning ? 226.f:197.f;
                const bool bAt=Mode.CanPassKey() && Job::At(C,Metres,Mode.Car->GetVelocity().Size()*.036);
                Box(26,Top,548,58,Panel);
                Box(26,Top,4,58,Amber);
                Label(UTF8_TO_TCHAR(Job::Offer(C)),46,Top+16,17,White,516);
                const FString Action=bAt ? TEXT("E    Взять поручение") :
                    !Job::RightHero(C) ? TEXT("Tab    Сменить героя на остановке") :
                    Metres<=C.Radius(Extra) ? TEXT("Остановись для поручения") : TEXT("M   На карте отмечено жёлтым");
                Label(Action,46,Top+42,16,Amber,414);
                Label(FString::Printf(TEXT("%d м"),FMath::RoundToInt32(Metres)),512,Top+42,16,Grey,92,true);
            }
        }
        if (!bOnFoot && C.Caught && C.Place==Stop::Square && Mode.Talk.ShowPhoto() && IsValid(Mode.StationPhoto))
        {
            // Оставляем проезжую часть в центре и приборы внизу открытыми.
            ShowPrint(W-352.f,78.f,320.f);
        }
        if (const char* Words=bOnFoot ? Mode.StreetTalk.Words():Mode.Talk.Words())
        {
            const float Width=FMath::Clamp(W-506.f,150.f,780.f);
            const float Top=H-(bOnFoot ? 222.f:194.f);
            Box(Middle-.5f*Width,Top,Width,66,Panel);
            Label(UTF8_TO_TCHAR(PosadkaStory::Name(bOnFoot ? Mode.StreetTalk.Speaker():Mode.Talk.Speaker())),Middle,Top+18,17,Cyan,Width-20.f,true);
            Label(UTF8_TO_TCHAR(Words),Middle,Top+46,21,White,Width-20.f,true);
        }
    }
    if (bDriving && !bOnFoot && !bBlocked && Mode.CanPassKey())
    {
        const float Top=bWarning ? 226.f:197.f;
        const bool bExtra=PosadkaStory::SideJob::Destination(C)!=Stop::End;
        const float Y=Top+(bExtra ? 65.f:0.f);
        Box(26,Y,332,31,Panel);
        Label(TEXT("I    Удерживать    /    Черновики Царёва"),42,Y+15,16,Grey,304);
    }
    Label(Hint,159,128,17,Grey,292);
    Label(Objective,46,162,20,White,510);
}
