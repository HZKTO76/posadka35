// c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/ReceiptLines.cpp -o receipt-lines
// ./receipt-lines [--csv]  (с CSV выводятся планы для обоих водителей)
#include "../Source/Posadka35/PosadkaDraft.h"
#include "../Source/Posadka35/PosadkaFinale.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include <cmath>
#include <cstdio>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;
constexpr Hero Leads[]={Hero::Tsarev,Hero::Utyug};
constexpr Job Jobs[]={Job::Missed,Job::Kept,Job::Broken};
int MaxCaption=0,MaxNote=0,Routes=0,Rescues=0,Frames=0;
bool Csv=false;
double PlateEdge=0.;

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

int Length(Text S)
{
    Check(!S.empty() && S.find_first_of("\r\n")==Text::npos,"empty or multiline text");
    return int(std::count_if(S.begin(),S.end(),[](unsigned char Ch){return (Ch&192)!=128;}));
}

bool Has(Text S,Text Token) {return S.find(Token)!=Text::npos;}

void Read(const Campaign& C,Line L,const char* Example=nullptr)
{
    Check(L.Speaker && *L.Speaker && L.Words,"empty line");
    MaxCaption=std::max(MaxCaption,Length(L.Words));
    Check(MaxCaption<=48,"caption above 12 characters per second");
    if (L.Camera==Shot::Driver) Check(Text(L.Speaker)==Name(C.Lead),"driver mismatch after Tab");
    if (L.Camera==Shot::Witness)
        Check(PhoneTake::Seated(C) && Text(L.Speaker)==Name(C.Partner()),"wrong or missing passenger");
    if (Csv && Example)
    {
        const auto V=FinalCamera(C,L.Camera);
        std::printf("%s,%s,%.2f,%d,%.2f,%s,\"%s\"\n",Example,Name(C.Lead),C.Time,int(L.Camera),V.Fov,L.Speaker,L.Words);
    }
}

void Journal(const Campaign& C)
{
    auto Other=C;
    Other.Lead=C.Partner();
    const auto A=Draft(C),B=Draft(Other);
    for (int I=0;I<4;++I)
    {
        Check(A[I] && B[I] && Text(A[I])==B[I],"author changed with driver");
        MaxNote=std::max(MaxNote,Length(A[I]));
        Check(MaxNote<=57,"long notebook line");
    }
}

void Early(Hero Lead,bool Copied)
{
    Campaign C;
    C.Place=Stop::Parts;
    C.Lead=Lead;
    C.Mode=Phase::Scene;
    const auto Lines=Dialogue(C,false,Copied);
    for (int I=0;I<3;++I)
    {
        C.Time=4.*I;
        const auto L=CurrentLine(C,false,Copied);
        Read(C,L,Copied ? "parts-copy":"parts-skip");
        Check(Text(L.Words)==Lines[I].Words && L.Camera==Lines[I].Camera,"lost live result");
        Check(Text(L.Speaker)==Name(I==1 ? Hero::Tsarev:Hero::Utyug),"receipt roles");
        Check(Has(L.Words,"х 713")==bool(Copied && I==2),"van revealed after skip");
        Check(Has(L.Words,"00:12")==bool(Copied && I==2),"time revealed after skip");
    }
    if (Copied)
        Check(Has(Lines[0].Words,"припев") && Has(Lines[1].Words,"Грома"),"friend or signature omitted");
    Check(!C.Receipt && C.Advance(.01,{.Skip=true}) && C.Place==Stop::Shop,"shop checkpoint");
    // До выхода из сцены использовалось только временное состояние квеста.
    C.Receipt=Copied;
    const auto Save=C.Encode();
    Campaign Loaded;
    Check(Loaded.Decode(Save.data(),Save.size()) && Loaded.Receipt==Copied,"shop load");
    Journal(Loaded);
    Check(Has(Task(Loaded),"х 713")==Copied && Has(Draft(Loaded)[1],"00:12")==Copied,"shop reminder");
    Loaded.Mode=Phase::Scene;
    for (int I=0;I<3;++I)
    {
        Loaded.Time=4.*I;
        const auto L=CurrentLine(Loaded,false,!Copied);
        Read(Loaded,L,Copied ? "shop-copy":"shop-skip");
        if (I==0) Check(Has(L.Words,"шаурм"),"Kasper story lost");
        if (I==1) Check(Has(L.Words,"х 713")==Copied && Has(L.Words,"00:12")==Copied,"shop clue");
        if (I==2) Check(Has(L.Words,"00:35") && Has(L.Words,"вашим номером"),"wrong taxi or time");
    }
    Check(!Loaded.Advance(.01,{.Skip=true}) && Loaded.Mode==Phase::Choice,"shop choice");
    for (int Pick:{1,2})
    {
        Campaign Station=Loaded;
        Check(Station.Advance(.01,{.Pick=Pick}) && Station.Place==Stop::Station,"next stop");
        Journal(Station);
        Check(Has(Draft(Station)[3],"23 минуты")==Copied,"time difference");
    }
}

// Каспер предупреждает о машине сзади. Проверяем углы видимой
// таблички Читырки из PosadkaFleetFilm.h в окне 2,39:1, а не в 16:9.
void RearInsert(const View& V)
{
    const double Yaw=std::atan2(V.AimY-V.Y,V.AimX-V.X);
    const double Pitch=std::atan2(V.AimZ-V.Z,std::hypot(V.AimX-V.X,V.AimY-V.Y));
    const double Half=std::tan(V.Fov*std::numbers::pi/360.);
    for (double Y:{-26.,26.}) for (double Z:{72.6,83.8})
    {
        const double Along=(-195.25-V.X)*std::cos(Yaw)+(Y-V.Y)*std::sin(Yaw);
        const double Across=(Y-V.Y)*std::cos(Yaw)-(-195.25-V.X)*std::sin(Yaw);
        const double Up=(Z-V.Z)*std::cos(Pitch)-Along*std::sin(Pitch);
        const double Depth=Along*std::cos(Pitch)+(Z-V.Z)*std::sin(Pitch);
        Check(Depth>10.,"plate at near plane");
        const double Edge=std::max(std::abs(Across),2.39*std::abs(Up))/(Half*Depth);
        Check(Edge<.94,"rear plate cropped");
        PlateEdge=std::max(PlateEdge,Edge);
    }
}

void EndingRoute(Campaign C,int Pick)
{
    // Проверка независима от Resolve и не считает спасением обычную премьеру.
    const bool Mix=C.Mix==Job::Broken && C.Keys==Job::Missed;
    const bool Van=C.Keys==Job::Broken && C.Mix==Job::Missed;
    const bool Warn=C.Receipt && !C.Film && C.Together && !C.Caught && (Mix || Van);
    const bool Saved=Warn && Pick==2;
    C.Place=Stop::Square;
    C.Mode=Phase::Choice;
    const auto Before=C.Encode();
    const Text Hint=BeforeBroadcast(C);
    Check(Has(Hint,"х 713")==Warn && C.Encode()==Before,"misleading or mutating hint");
    Check(C.Advance(.01,{.Pick=Pick}) && Finale(C),"no finale");
    Check(C.WitnessStopsLive()==Saved,"incorrect witness rescue");
    if (Saved)
    {
        auto Without=C;
        Without.Receipt=false;
        Check(C.Final==Ending::Premiere && Without.Resolve(Pick)==
              (Mix ? Ending::TsarevAlone:Ending::UtyugAlone),"wrong avoided outcome");
    }
    Journal(C);
    Check((Text(Draft(C)[0])=="Третий голос")==Saved,"unearned draft");
    const auto Data=C.Encode();
    Campaign Replay;
    Check(Replay.Decode(Data.data(),Data.size()) && Replay.WitnessStopsLive()==Saved,"ending save");
    Check(!Replay.Advance(.01,{.Press=true}) && Finale(Replay),"replay");
    for (int Beat=0;Beat<8;++Beat)
    {
        C.Time=Replay.Time=Beat*4.+2.;
        const auto L=CurrentLine(C),R=CurrentLine(Replay);
        Check(Text(L.Words)==R.Words && Text(L.Speaker)==R.Speaker && L.Camera==R.Camera,"changed replay");
        Read(C,L,Saved && C.StationDriver==Hero::Tsarev ? (Mix ? "live-mix":"live-van"):nullptr);
        Check(Has(L.Words,"х 713")==bool(Saved && Beat==1),"unearned van recognition");
        if (!Saved) continue;
        Check(Blackout(C)==0 && !C.Tragedy(),"tragic cut leaked");
        const Text Who=L.Speaker;
        if (Beat==1) Check(Who=="Каспер" && Has(L.Words,"00:12") && L.Camera==Shot::Rear,"warning");
        if (Beat==2) Check(Who=="Утюг" && Has(L.Words,Van ? "Тормозов":"Брат меня продал"),"wrong emergency");
        if (Beat==3) Check(Who=="Каспер" && Has(L.Words,Van ? "упоры":"эфира"),"wrong intervention");
        if (Beat==4) Check(Who=="Царёв","lost protagonist");
        if (Beat==5) Check(Who=="Утюг" && L.Camera==(C.Lead==Hero::Utyug ? Shot::Driver:Shot::Witness),
                           "missing reaction to the scrape");
        if (Beat==7) Check(Who=="Царёв" && L.Camera==(C.Lead==Hero::Tsarev ? Shot::Driver:Shot::Witness) &&
                           Has(L.Words,"перв") && Has(L.Words,"стул"),"lost author of invitation");
    }
    if (Saved)
    {
        double LastFov=39.,LastX=462.;
        for (int I=0;I<32*120;++I)
        {
            C.Time=I/120.;
            const auto L=CurrentLine(C);
            const auto V=FinalCamera(C,L.Camera);
            Check(std::isfinite(V.X+V.Y+V.Z+V.AimX+V.AimY+V.AimZ) && V.Fov>=34. && V.Fov<=48.,"lens");
            if (I/480==1)
            {
                Check(V.Fov<=LastFov && V.Fov<=39.,"push");
                RearInsert(V);
                LastFov=V.Fov;
            }
            if (I/480==3)
            {
                Check(V.X>=LastX,"pull");
                LastX=V.X;
            }
            ++Frames;
        }
        Check(LastFov<34.001 && LastX>540.99,"missing camera animation");
        ++Rescues;
    }
    ++Routes;
}
}

int main(int argc,char** argv)
try
{
    if (argc>2 || (argc==2 && Text(argv[1])!="--csv")) return 2;
    Csv=argc==2;
    if (Csv) std::puts("scene,lead,seconds,shot,fov,speaker,words");
    for (const auto Lead:Leads)
    {
        for (const bool Copied:{false,true}) Early(Lead,Copied);
        for (int Path=0;Path<4;++Path)
        for (auto StationDriver:Leads) for (auto Mix:Jobs) for (auto Keys:Jobs)
        for (bool Together:{false,true}) for (bool Caught:{false,true}) for (int Pick:{1,2})
        {
            Campaign C;
            C.Lead=Lead;
            C.StationDriver=StationDriver;
            C.Film=Path>=2;
            C.Compared=Path==3;
            C.Receipt=Path==1;
            C.Together=Together;
            C.Caught=Caught;
            C.Mix=Mix;
            C.Keys=Keys;
            EndingRoute(C,Pick);
        }
    }
    Check(Routes==1152 && Rescues==8 && Frames==30720,"incomplete matrix");
    if (!Csv) std::printf("routes=%d rescues=%d frames_120hz=%d max_caption=%d max_note=%d plate_edge=%.6f\n",
                          Routes,Rescues,Frames,MaxCaption,MaxNote,PlateEdge);
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
