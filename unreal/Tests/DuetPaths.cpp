// №41 «Без авторских». Связь звонка, письма и прямого эфира.
// Сборка из unreal/ с -ISource/Posadka35. В stdout только CSV.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Loads=0,Undone=0,Rejected=0,Longest=0,Histories=0,Letters=0,Finals=0;
int Codes[2][3]{},Air[3]{},Sites[2]{};
struct Totals { int Paths=0;unsigned Mask=0; };
Totals Rows[2][5][2][3][3]{};

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.JointCall==B.JointCall && A.MaskedVoices==B.MaskedVoices && A.ScaleMark==B.ScaleMark);
    assert(A.HonestWithMom()==B.HonestWithMom() && A.Friendship()==B.Friendship());
    assert(A.History().GarageDollars==B.History().GarageDollars);
    assert(std::string_view(A.Recall())==B.Recall());
    const auto L=A.OptionsNow(),R=B.OptionsNow();
    assert(L.Count()==R.Count());
    for (int I=1;I<=L.Count();++I) assert(std::string_view(L.Label(I))==R.Label(I));
}

Reading Reload(const Reading& B)
{
    const auto Text=B.Encode();
    Reading R;
    assert(Text.size()<=128 && R.Decode(Text));
    Same(B,R);
    if (R.Page>41)
    {
        const auto At=Text.size()-1-R.Page+41;
        assert(Text[At-1]==(B.MaskedVoices ? 'A'-1:'0')+B.Choice[40]);
        assert(Text[At]==(B.JointCall ? 'D'-1:'0')+B.Choice[41]);
    }
    Longest=std::max(Longest,int(Text.size()));
    ++Loads;
    return R;
}

void Back(Reading B,const Reading& Before)
{
    while (B.Page>Before.Page) assert(B.Undo());
    Same(B,Before);
    ++Undone;
}

void Reject(Reading& B,const std::string& Text)
{
    const auto Before=B;
    assert(!B.Decode(Text));
    Same(B,Before);
    ++Rejected;
}

void Options(Reading& B,int Count)
{
    assert(B.OptionsNow().Count()==Count);
    for (int Pick:{0,Count+1})
    {
        const auto Before=B;
        assert(!B.Record(Pick,true));
        Same(B,Before);
        auto Text=B.Encode();
        Text.insert(Text.end()-1,char('0'+Pick));
        Reject(B,Text);
        if (B.Page==41 && Pick) {Text[Text.size()-2]=char('D'-1+Pick);Reject(B,Text);}
    }
}

void Legacy()
{
    // Максимальный старый журнал в 128 байт. Сразу после новой книги
    // перечитываем старую, чтобы исключить прилипание флага звонка.
    const auto Full="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Full.size()==128);
    Reading B;
    for (bool Mark:{false,true}) for (bool Masked:{false,true})
    {
        auto Old=Full;
        const auto At=Old.size()-95+41;
        if (Mark) Old[Old.find("P35")+3]='A';
        if (Masked) Old[At-1]='A';
        auto New=Old;
        New[At]='D';New[At+1]='3';
        for (const auto& Text:{Old,New,Old})
        {
            assert(B.Decode(Text) && B.Encode()==Text && B.Finished() && B.Result());
            assert(B.WestPass==12 && B.StepsLate==16 && B.Relay32);
            assert(B.ScaleMark==Mark && B.MaskedVoices==Masked && B.JointCall==(Text==New));
            B=Reload(B);
            Reject(B,Text+".");
            Reject(B,"H41/111/"+Text);
            auto Broken=New;
            Broken[At]='1';
            Reject(B,Broken);
        }
    }
    for (const std::string Header:{"P35C1/","P35C2/1/","P35C3/0H/","P35C3/1A/"})
    {
        const auto Prefix=Header+std::string(40,'1');
        for (char C:{'D','E','F'})
        {
            const auto New=Prefix+'A'+C+"3.";
            assert(B.Decode(New) && B.JointCall && B.Extra(42) && B.Encode()==New);
            assert(B.Undo() && B.Page==42 && B.JointCall && !B.HonestWithMom());
            assert(B.Undo() && B.Page==41 && !B.JointCall && B.MaskedVoices);
            assert(B.Undo() && B.Page==40 && !B.MaskedVoices);
            const auto Old=Prefix+'A'+char(C-'D'+'1')+"2.";
            assert(B.Decode(Old) && !B.JointCall && B.Encode()==Old);
            for (int N:{0,37,38,39,40,42})
            {
                auto Bad=Old;
                Bad[Header.size()+N]=C;
                Reject(B,Bad);
            }
        }
        for (char C:{'A','B','C','G','d','0','4'}) Reject(B,Prefix+'1'+C+"1.");
        Reject(B,Prefix+"1F1."); // Нет источника для третьего способа.
        Reject(B,Prefix+"113."); // Одиночный звонок не открывает письмо.
    }
}

unsigned ResolveAll(const Reading& From)
{
    const int Before=Finals;
    unsigned Mask=0;
    for (int Run=0;Run<5;++Run)
    {
        auto B=From;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            const bool Fight=N==44 && Run==2;
            const bool Hide=Run>=3 && (N==45 || N==49);
            const bool Split=Run==3 && (N==66 || N==76 || N==90 || N==91);
            assert(B.Record(N==59 ? (Run==1 ? 2:3):Fight || Hide || Split ? 2:1,true));
        }
        B=Reload(B);
        assert(!B.Result() && B.History().GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
        assert(B.History().Bond==(Run==3 ? Trust::Split:Run==4 ? Trust::Partners:Trust::InSync));
        assert(B.History().Record==(Run==2 ? Profile::Violent:Profile::Clean));
        for (int Where:{1,2})
        {
            auto Last=B;
            assert(Last.Record(Where,true));
            const int Count=Run==3 || Where==1 ? 3:2;
            assert(Last.OptionsNow().Count()==Count);
            for (int Pick=1;Pick<=Count;++Pick)
            {
                auto End=Last;
                assert(End.Record(Pick,true) && End.Finished());
                End=Reload(End);
                const auto R=End.Result();
                const int Id=Run==3 ? 7+Pick:Where==1 ? Pick:Pick==1 ? 4:Run==2 ? 5:Run==0 ? 7:6;
                assert(R && int(R->Id)==Id && Provisional(R->Id)==(Run==3));
                Mask|=1u<<(Id-1);
                ++Finals;
                Back(End,From);
            }
        }
    }
    assert(Mask==0x3ff && Finals-Before==26);
    return Mask;
}

void Later(const Reading& From)
{
    const int Mother=From.Choice[42];
    assert(From.Page==43 && From.HonestWithMom()==(Mother!=2));
    const std::string_view Text=From.Recall();
    const bool Fire=From.Extra(34);
    const auto Match=Mother==3 ? (Fire ? "привозил почту":"второй ключ"):
        Fire ? "фургон":Mother==1 ? "Я знаю":"письма";
    assert(Text.find(Match)!=Text.npos);
    ++Histories;
    Letters+=Mother==3;
    ++Codes[From.JointCall][From.Choice[41]-1];
    const int Method=From.First(41) ? 0:From.Choice[41]==2 ? 1:
        From.Choice[37]==2 ? 2:From.MaskedVoices ? 3:4;
    // Развязки проверяем с каждой историей звонка и письма, с сохранением
    // всех значений №47, №51 и №52 в отдельных проходах до №53.
    const auto Mask=ResolveAll(From);
    for (int Van:{1,2,3}) for (int Credits:{1,2})
    {
        auto B=From;
        while (B.Page<52) assert(B.Record(B.Page==47 ? Van:B.Page==51 ? Credits:1,true));
        B=Reload(B);
        const int Venue=Credits!=1 ? 0:Mother!=2 ? 1:Van==3 ? 2:0;
        Options(B,2+int(Venue!=0));
        const std::string_view Memo=B.Recall();
        assert(Memo.find(Credits==2 ? "сняли":Venue==1 ? "открыла бокс":Venue==2 ? "фургона":"погас свет")!=Memo.npos);
        if (Venue) assert(std::string_view(B.OptionsNow().C).find(Venue==1 ? "бокса":"фургона")!=Memo.npos);
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        {
            auto V=B;
            assert(V.Record(Pick,true));
            V=Reload(V);
            const int Place=Pick==3 ? Venue:0;
            ++Air[Place];
            const std::string_view Effect=V.Recall();
            assert(Effect.find(Pick==1 ? "саба":Pick==2 ? "залоге":Place==1 ? "Саб в Читырке":"Открываю бокс")!=Effect.npos);
            if (Pick==3)
            {
                // Убрать титры после успешного эфира или оставить Маме
                // отговорку без фургона — обе правки ломают историю.
                auto Bad=V.Encode();
                Bad[Bad.size()-3]='2';Reject(V,Bad);
                Bad=V.Encode();
                Bad[Bad.size()-12]='2';Bad[Bad.size()-7]='1';Reject(V,Bad);
            }
            auto& Row=Rows[Fire][Method][From.JointCall][Mother-1][Place];
            ++Row.Paths;
            Row.Mask|=Mask;
            Back(V,B);
        }
        Back(B,From);
    }
}

void Walk(Reading B)
{
    const int N=B.Page;
    if (N==43) {Later(B);return;}
    const auto O=B.OptionsNow();
    if (N==41)
    {
        assert(!B.JointCall && !B.HonestWithMom());
        const bool Extra=B.Choice[37]==2 || B.MaskedVoices || B.Choice[40]>1;
        Options(B,2+int(Extra));
        if (Extra)
        {
            const auto Kind=B.Choice[37]==2 ? "возврат":B.MaskedVoices ? "показания":
                B.Extra(40) || B.First(38) ? "оттиск":B.Extra(38) ? "дубли":"печати";
            assert(std::string_view(O.C).find(Kind)!=std::string_view::npos);
        }
    }
    if (N==42)
    {
        Options(B,B.JointCall ? 3:2);
        assert(!B.HonestWithMom());
        if (B.JointCall) assert(std::string_view(O.C).find("письмо")!=std::string_view::npos);
        const std::string_view Memo=B.Recall();
        assert(Memo.find(B.First(41) ? "пить чай":B.Extra(41) ? "Мама":
            B.MaskedVoices ? "один Халифакс":"мешапе")!=Memo.npos);
    }
    for (int Pick=1;Pick<=O.Count();++Pick) for (int Flag=0;Flag<=int(N>=39 && N<=41);++Flag)
    {
        auto Next=B;
        assert(Next.Record(Pick,true));
        if (N==39) Next.ScaleMark=Flag!=0;
        if (N==40) Next.MaskedVoices=Flag!=0;
        if (N==41) Next.JointCall=Flag!=0;
        Next=Reload(Next);
        if (N==42 && Pick==3)
        {
            auto Bad=Next.Encode();
            Bad[Bad.size()-3]=char('0'+B.Choice[41]);
            Reject(Next,Bad);
        }
        Walk(Next);
        Back(Next,B);
    }
}
}

int main()
{
    Legacy();
    for (int Home:{1,3})
    {
        Reading B;
        while (B.Page<37)
        {
            const int N=B.Page;
            assert(B.Record(N==34 ? Home:N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
                N==12 || N==18 || N==22 ? 2:1,true));
        }
        Walk(Reload(B));
    }
    std::puts("fire34,method,joint41,mother42,air52,paths_to_53,ending_mask_from_43");
    constexpr const char* Methods[]={"foyer","remix","refund","read","receipts"};
    for (int Fire:{0,1}) for (int I=0;I<5;++I) for (int Joint:{0,1})
    for (int Mother=0;Mother<3;++Mother) for (int Source=0;Source<3;++Source)
    {
        const auto& Row=Rows[Fire][I][Joint][Mother][Source];
        if (!Row.Paths) continue;
        assert(Row.Mask==0x3ff);
        ++Sites[Fire];
        std::printf("%d,%s,%d,%d,%d,%d,%x\n",Fire,Methods[I],Joint,Mother+1,Source,Row.Paths,Row.Mask);
    }
    assert(Sites[0]==50 && Sites[1]==50 && Longest==128);
    for (int I=0;I<3;++I) assert(Codes[0][I]>0 && Codes[0][I]*3==Codes[1][I]*2);
    assert(Histories==3720 && Histories==Letters*5 && Finals==Histories*26);
    assert(Air[0]==12*Histories && Air[1]==9*Letters && Air[2]==2*Letters);
    std::fprintf(stderr,"DuetPaths: %d histories, %d letters, %d continuations (%d garage, %d van), "
        "%d outcomes, %d rejected, %d loads, %d undo, max %d bytes\n",
        Histories,Letters,Air[0]+Air[1]+Air[2],Air[1],Air[2],Finals,Rejected,Loads,Undone,Longest);
}
