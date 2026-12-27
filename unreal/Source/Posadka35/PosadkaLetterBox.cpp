// Редактор одного текстового слоя. Владелец меняет черновик только при подтверждении.
#include "PosadkaMode.h"

#include "PosadkaCar.h"
#include "PosadkaType.h"
#include "Brushes/SlateColorBrush.h"
#include "Containers/StringConv.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

namespace PosadkaLetter
{
constexpr uint32 Ink=0x0b141e, Surface=0x233348, Soft=0xb8cbdb,
                 Blue=0x21ccff, White=0xf6f8fc, Gold=0xffdb55;

static FLinearColor Tint(uint32 RGB)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
}

static const FButtonStyle* ButtonSkin(bool bOn)
{
    // Slate хранит ссылку на стиль. Оба оформления живут дольше виджетов.
    static const auto Make=[](uint32 Base,uint32 Hover,uint32 Press,uint32 Foreground)
    {
        FButtonStyle Skin;
        Skin.SetNormal(FSlateColorBrush(Tint(Base))).SetHovered(FSlateColorBrush(Tint(Hover)))
            .SetPressed(FSlateColorBrush(Tint(Press))).SetDisabled(FSlateColorBrush(Tint(Surface)))
            .SetNormalForeground(Tint(Foreground)).SetHoveredForeground(Tint(Foreground))
            .SetPressedForeground(Tint(Foreground)).SetDisabledForeground(Tint(0x73869d))
            .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        return Skin;
    };
    static const FButtonStyle Active=Make(Blue,0x72dfff,0x16abd7,Ink);
    static const FButtonStyle Idle=Make(Surface,0x375675,0x162636,White);
    return bOn ? &Active : &Idle;
}

static TSharedRef<STextBlock> Caption(const TCHAR* Value,float Size,uint32 RGB)
{
    return SNew(STextBlock).Text(FText::FromString(Value))
        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Size)).ColorAndOpacity(Tint(RGB));
}

class SLetterBox final : public SCompoundWidget
{
public:
    using FApply = TFunction<bool(const SWidget&,const std::string&,int)>;
    using FPreview = TFunction<void(const SWidget&,const std::string&,int)>;
    using FCancel = TFunction<void(const SWidget&)>;
    SLATE_BEGIN_ARGS(SLetterBox) : _InitialFont(0), _Editing(false) {}
        SLATE_ARGUMENT(FString, InitialText)
        SLATE_ARGUMENT(int, InitialFont)
        SLATE_ARGUMENT(bool, Editing)
        SLATE_ARGUMENT(FPreview, Preview)
        SLATE_ARGUMENT(FApply, Apply)
        SLATE_ARGUMENT(FCancel, Cancel)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Apply=Args._Apply;
        Cancel=Args._Cancel;
        Selected=FMath::Clamp(Args._InitialFont,0,int(PosadkaType::Faces)-1);
        const auto Brush=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        auto Faces=SNew(SVerticalBox);
        constexpr int Columns=3;
        for (int First=0;First<PosadkaType::Faces;First+=Columns)
        {
            auto Row=SNew(SHorizontalBox);
            for (int I=First;I<First+Columns && I<PosadkaType::Faces;++I)
            {
                Row->AddSlot().FillWidth(1.f).Padding(I==First ? 0.f : 8.f,0,0,0)
                [
                    SNew(SBox).HeightOverride(43.f)
                    [
                        SAssignNew(Styles[I],SButton)
                        .ButtonStyle(ButtonSkin(I==Selected)).IsFocusable(false)
                        .HAlign(HAlign_Center).VAlign(VAlign_Center)
                        .OnClicked(this,&SLetterBox::Choose,I)
                        .Text(FText::FromString(UTF8_TO_TCHAR(PosadkaType::Label(I))))
                    ]
                ];
            }
            Faces->AddSlot().AutoHeight().Padding(0,0,0,8)[Row];
        }

        auto Words=SNew(SVerticalBox);
        Words->AddSlot().AutoHeight().Padding(0,0,0,12)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.f)
            [ Caption(Args._Editing ? TEXT("БОКС 35    /    ИЗМЕНИТЬ НАДПИСЬ") :
                                     TEXT("БОКС 35    /    НОВАЯ НАДПИСЬ"),12,Blue) ]
            +SHorizontalBox::Slot().AutoWidth()
            [ SAssignNew(Count,STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)) ]
        ];
        Words->AddSlot().AutoHeight()
        [
            SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Tint(Blue)).Padding(2)
            [
                SAssignNew(Field,SEditableTextBox)
                .Text(FText::FromString(Args._InitialText)).HintText(FText::FromString(TEXT("ХАРОВСК")))
                .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),19))
                .ForegroundColor(Tint(White)).FocusedForegroundColor(Tint(White))
                .BackgroundColor(Tint(Surface)).Padding(FMargin(12,10))
                .MaximumLength(PosadkaType::MaxLength).ClearKeyboardFocusOnCommit(false)
                .OnTextChanged(this,&SLetterBox::Changed)
            ]
        ];
        Words->AddSlot().AutoHeight().Padding(0,12,0,0)
        [ SAssignNew(Hint,STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),12)) ];
        auto Choices=SNew(SVerticalBox);
        Choices->AddSlot().AutoHeight().Padding(0,0,0,12)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.f)[Caption(TEXT("СТИЛЬ"),12,White)]
            +SHorizontalBox::Slot().AutoWidth()[Caption(TEXT("Tab   Сменить стиль"),11,Soft)]
        ];
        Choices->AddSlot().AutoHeight()[Faces];
        auto Actions=SNew(SVerticalBox);
        Actions->AddSlot().AutoHeight().Padding(0,0,0,8)
        [
            SNew(SBox).HeightOverride(56.f)
            [
                SAssignNew(Submit,SButton).ButtonStyle(ButtonSkin(true)).IsFocusable(false)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                .Text(FText::FromString(Args._Editing ? TEXT("Enter     Сохранить") : TEXT("Enter     Добавить")))
                .OnClicked(this,&SLetterBox::Accept)
            ]
        ];
        Actions->AddSlot().AutoHeight()
        [
            SNew(SBox).HeightOverride(56.f)
            [
                SNew(SButton).ButtonStyle(ButtonSkin(false)).IsFocusable(false)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                .Text(FText::FromString(TEXT("Esc     Отмена"))).OnClicked(this,&SLetterBox::Dismiss)
            ]
        ];
        // Нижний край и масштаб совпадают с панелью наклеек. Автомобиль не затемняем.
        auto Panel=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.f)[Words]
            +SHorizontalBox::Slot().AutoWidth().Padding(24,0)
                [ SNew(SBox).WidthOverride(450.f)[Choices] ]
            +SHorizontalBox::Slot().AutoWidth()
                [ SNew(SBox).WidthOverride(210.f)[Actions] ];
        ChildSlot
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(1280.f).HeightOverride(720.f)
                .HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(FMargin(32,0,32,22))
                [
                    SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Tint(Blue)).Padding(FMargin(4,0,0,0))
                    [ SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Tint(Ink)).Padding(20)[Panel] ]
                ]
            ]
        ];
        Changed(Field->GetText());
        Preview=Args._Preview;
    }

    TSharedRef<SEditableTextBox> Input() const { return Field.ToSharedRef(); }

    // Перехватываем Esc до встроенного отката текста, Tab до навигации окна.
    FReply OnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Key) override
    {
        if (Key.GetKey()==EKeys::Escape) return Dismiss();
        if (Key.GetKey()==EKeys::Enter) return Key.IsRepeat() ? FReply::Handled() : Accept();
        if (Key.GetKey()==EKeys::Tab)
            return Choose((Selected+int(PosadkaType::Faces)+(Key.IsShiftDown() ? -1 : 1))%int(PosadkaType::Faces));
        return SCompoundWidget::OnPreviewKeyDown(Geometry,Key);
    }

    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override
    {
        return FReply::Handled().SetUserFocus(Input(),EFocusCause::Mouse);
    }

private:
    FApply Apply;
    FPreview Preview;
    FCancel Cancel;
    TSharedPtr<SEditableTextBox> Field;
    TSharedPtr<STextBlock> Count,Hint;
    TSharedPtr<SButton> Styles[PosadkaType::Faces],Submit;
    int Selected=0;
    std::string Value;
    bool bValid=false;

    void Changed(const FText& InText)
    {
        if (!Submit) return;
        // Все допустимые символы помещаются в одну кодовую единицу UTF-16.
        // Slate ограничивает набор и вставку, Valid проверяет итоговый UTF-8.
        const FString Raw=InText.ToString();
        bool bSupported=Raw.Len()<=PosadkaType::MaxLength;
        for (int32 I=0;I<Raw.Len() && bSupported;++I) bSupported=PosadkaType::Allowed(unsigned(Raw[I]));
        Value.clear();
        if (bSupported)
        {
            const FTCHARToUTF8 Bytes(*Raw,Raw.Len());
            Value.assign(reinterpret_cast<const char*>(Bytes.Get()),Bytes.Length());
        }
        bValid=PosadkaType::Valid(Value);
        Submit->SetEnabled(bValid);
        Count->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),Raw.Len(),int(PosadkaType::MaxLength))));
        Count->SetColorAndOpacity(Tint(Raw.Len()>=PosadkaType::MaxLength ? Gold : Soft));
        const bool bEmpty=Raw.TrimStartAndEnd().IsEmpty();
        Hint->SetText(FText::FromString(bEmpty ? TEXT("Введите текст надписи") :
            bValid ? TEXT("Цвет и размер можно изменить после примерки") :
                     TEXT("В тексте есть неподдерживаемые символы")));
        Hint->SetColorAndOpacity(Tint(bValid || bEmpty ? Soft : Gold));
        if (Preview) Preview(*this,Value,Selected);
    }

    FReply Choose(int Index)
    {
        if (Index!=Selected)
        {
            Styles[Selected]->SetButtonStyle(ButtonSkin(false));
            Selected=Index;
            Styles[Selected]->SetButtonStyle(ButtonSkin(true));
            if (bValid) Preview(*this,Value,Selected);
        }
        return FReply::Handled().SetUserFocus(Input(),EFocusCause::SetDirectly);
    }

    FReply Accept()
    {
        if (bValid)
        {
            if (Apply(*this,Value,Selected)) return FReply::Handled();
            Hint->SetText(FText::FromString(TEXT("Не удалось сохранить. Проверьте лимит слоёв.")));
            Hint->SetColorAndOpacity(Tint(Gold));
        }
        return FReply::Handled().SetUserFocus(Input(),EFocusCause::SetDirectly);
    }

    FReply Dismiss()
    {
        Cancel(*this);
        return FReply::Handled();
    }
};
}

void APosadkaMode::OpenLetterBox(bool Edit)
{
    if (LetterBox || !bGarage || !Stickers.Active || Stickers.Comparing || !IsValid(Driver) ||
        !FSlateApplication::IsInitialized()) return;
    UGameViewportClient* Viewport=GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (!Viewport) return;
    const auto* Layer=Edit ? Stickers.Current() : nullptr;
    if (Edit && (!Layer || Layer->Text.empty())) return;
    const TWeakObjectPtr<APosadkaMode> OwnerMode(this);
    const auto Dialog=SNew(PosadkaLetter::SLetterBox)
        .Visibility(EVisibility::Visible)
        .Editing(Edit)
        .InitialText(Layer ? FString(UTF8_TO_TCHAR(Layer->Text.c_str())) : FString())
        .InitialFont(Layer ? Layer->Font : 0)
        .Preview([OwnerMode,Edit](const SWidget& Source,const std::string& Text,int Font)
        {
            APosadkaMode* Mode=OwnerMode.Get();
            if (!Mode || Mode->LetterBox.Get()!=&Source || !Mode->bGarage || !Mode->Stickers.Active) return;
            const bool bWasShowing=Mode->Stickers.Previewing();
            if (Mode->Stickers.Preview(Text,Font,Edit,Mode->Ink.Type) || bWasShowing)
                Mode->UpdateStickers();
        })
        .Apply([OwnerMode,Edit](const SWidget& Source,const std::string& Text,int Font)
        {
            APosadkaMode* Mode=OwnerMode.Get();
            if (!Mode || Mode->LetterBox.Get()!=&Source || !Mode->bGarage || !Mode->Stickers.Active ||
                !Mode->Stickers.Write(Text,Font,Edit,Mode->Ink.Type)) return false;
            Mode->UpdateStickers();
            Mode->GarageAudio(1);
            Mode->CloseLetterBox();
            return true;
        })
        .Cancel([OwnerMode](const SWidget& Source)
        {
            if (APosadkaMode* Mode=OwnerMode.Get(); Mode && Mode->LetterBox.Get()==&Source)
                Mode->CloseLetterBox();
        });
    LetterBox=Dialog;
    Viewport->AddViewportWidgetContent(Dialog,100);
    Driver->FlushPressedKeys();
    Driver->bShowMouseCursor=true;
    Driver->SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
        .SetWidgetToFocus(Dialog->Input()));
    if (Edit) Dialog->Input()->SelectAllText();
}

void APosadkaMode::CloseLetterBox()
{
    if (!LetterBox) return;
    // Отвязываем обработчики от текущего окна до смены фокуса.
    const TSharedPtr<SWidget> Closing=MoveTemp(LetterBox);
    const bool bRestore=Stickers.Previewing();
    Stickers.CancelPreview();
    UGameViewportClient* Viewport=GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (!Viewport || !FSlateApplication::IsInitialized()) return;
    Viewport->RemoveViewportWidgetContent(Closing.ToSharedRef());
    if (!bGarage || !IsValid(Driver) || IsActorBeingDestroyed()) return;
    if (bRestore && IsValid(Car)) UpdateStickers();
    Driver->FlushPressedKeys();
    Driver->bShowMouseCursor=true;
    Driver->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
        .SetWidgetToFocus(Viewport->GetGameViewportWidget()));
}
