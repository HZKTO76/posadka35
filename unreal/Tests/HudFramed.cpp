// Вырезку из DrawStory готовит Tests/Passenger.sh. Здесь нет шрифтов и рендера UE.
#include "PosadkaConfrontation.h"
#include "PosadkaProjector.h"
#include "PosadkaWaybill.h"
#include "PosadkaFirstTake.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaRescue.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace PosadkaStory;
using Step=Confrontation::Beat;
#define TEXT(s) s
#define UTF8_TO_TCHAR(s) s
namespace FMath { constexpr auto Min=[](float x,float y){return std::min(x,y);};
                  constexpr auto Max=[](float x,float y){return std::max(x,y);}; }
struct FString:std::string
{
    using std::string::string;
    FString(std::string s):std::string(std::move(s)) {}
    bool IsEmpty() const {return empty();}
    static FString FromInt(int i){return std::to_string(i);}
};
struct FLinearColor
{
    enum Code { Black,White,Grey,Cyan,Amber,Panel };
    Code Id;
    FLinearColor(Code Value):Id(Value) {}
    FLinearColor(float,float,float,float):Id(Black) {}
    bool operator==(Code Value) const { return Id==Value; }
};
constexpr auto White=FLinearColor::White,Grey=FLinearColor::Grey,Cyan=FLinearColor::Cyan,
               Amber=FLinearColor::Amber,Panel=FLinearColor::Panel;
constexpr int BLEND_Opaque=1,Token=71;
bool IsValid(int handle){return handle==Token;}

struct MockMode
{
    Campaign Story;
    Projector Reel;
    Waybill Order;
    FirstTake Debut;
    Rescue::Signal MixerSignal;
    Confrontation Dispute;
    FString StoryWarning;
    int StationPhoto=0;
};

struct Rect
{
    float x,y,w,h;
    std::string text;
    bool overlaps(const Rect& a) const
    {
        return std::min(x+w,a.x+a.w)>std::max(x,a.x)+.01f &&
               std::min(y+h,a.y+a.h)>std::max(y,a.y)+.01f;
    }
    bool contains(const Rect& a) const
    {
        return x<=a.x+.01f && y<=a.y+.01f && x+w>=a.x+a.w-.01f && y+h>=a.y+a.h-.01f;
    }
};

struct Harness
{
    Rect Screen;
    float Unit;
    int scenes=0,denials=0,answers=0,follow=0,codas=0,choices=0;
    int textures=0,stationText=0,shopText=0,labels=0,black=0,proofs=0;
    float minGap=1.e6f;
    std::vector<Rect> Panels,Text,Images;
    explicit Harness(float w,float h):Screen{0,0,w,h,"screen"},Unit(std::min(w/1280.f,h/720.f)) {}
    void demand(bool valid,const std::string& why) const
    {
        if (!valid) throw std::runtime_error(std::to_string(int(Screen.w))+"x"+std::to_string(int(Screen.h))+" "+why);
    }
    void add(std::vector<Rect>& out,Rect r)
    {
        demand(r.w>0 && r.h>0 && Screen.contains(r),"bounds "+r.text);
        for (const auto& other:out)
            demand(!r.overlaps(other),"overlap "+r.text+" / "+other.text);
        out.push_back(r);
    }
    void Box(float x,float y,float w,float h,FLinearColor c)
    {
        const Rect r{x*Unit,y*Unit,w*Unit,h*Unit,"panel"};
        if (c==FLinearColor::Black)
        {
            demand(Screen.contains(r),"letterbox");
            ++black;
            return; // a backdrop may intentionally contain UI
        }
        demand(c==Panel,"unexpected box");
        add(Panels,r);
    }
    void Label(const FString& content,float x,float y,float size,FLinearColor,float max,bool center=false)
    {
        demand(!content.empty(),"empty text");
        // The real Label uses min(Size/FontHeight,MaxWidth/FontWidth).
        // Every possible measured glyph rectangle fits this worst-case envelope.
        add(Text,{Unit*(center?x-max*.5f:x),Unit*(y-size*.5f),Unit*max,Unit*size,content});
        ++labels;
    }
    void DrawTexture(int handle,float x,float y,float w,float h,float u,float v,float du,float dv,
                     FLinearColor colour,int blend)
    {
        demand(handle==Token && !u && !v && du==1 && dv==1 && blend==BLEND_Opaque &&
               colour==White && std::abs(w/h-16.f/9)<1.e-5,"texture source or aspect");
        add(Images,{x,y,w,h,"photo"});
    }
    // DrawStory is real. Only the bounds of the separate proof panel
    // are simulated here, not its paper texture or internal lettering.
    void DrawWaybillProof(const MockMode& mode,float right,float top)
    {
        demand(mode.Dispute.ShowingReceipt(mode.Story),"unexpected waybill");
        Box(right-556,top,532,338,Panel);
        ++proofs;
    }
    void draw(const MockMode& Mode,float W,float H)
    {
        const auto& C=Mode.Story;
        const float Middle=W*.5f;
#include "Framed.inl"
        throw std::runtime_error("expected framed return");
    }
    void sample(const MockMode& mode)
    {
        Text.clear(); Images.clear(); Panels.clear(); black=0;
        auto& c=mode.Story;
        auto& r=mode.Dispute;
        demand(c.Framed(),"expected framed campaign");
        const bool proof=c.Place==Stop::Square && c.Mode==Phase::Choice && c.Receipt && !c.Film &&
                         r.Now==Step::Answer && r.Subject==2 && r.Time<8.;
        const int previous=proofs;
        draw(mode,Screen.w/Unit,Screen.h/Unit);
        demand(proofs==previous+int(proof),"missing or duplicate waybill");
        demand(black==2+int(Blackout(c)>0),"missing mattes or cut");
        const bool scene=c.Mode==Phase::Scene;
        const bool denial=!scene && r.Now==Step::Denial;
        const bool card=c.Place==Stop::Square && (denial || (scene && c.Time<4. && !(c.Caught && c.StationDriver==c.Lead && c.Time<1.9)));
        const bool photo=card && c.Caught && IsValid(mode.StationPhoto);
        const bool fallback=denial && !photo;
        const std::string author=Name(Campaign::Other(c.StationDriver));
        auto count=[&](const std::string& s){
            return std::count_if(Text.begin(),Text.end(),[&](const Rect& a){return a.text==s;});
        };
        demand(Images.size()==size_t(photo),"incorrect texture count");
        demand(count(author+"   /   Привокзальная площадь")==int(photo),"wrong photographer");
        demand(count("Вокзал   /   Снимал "+author)==int(fallback && c.Caught),"station fallback");
        demand(count("Малярка   /   Снимок при приёмке")==int(fallback && !c.Caught),"shop fallback");
        if (!mode.StoryWarning.empty()) demand(count(mode.StoryWarning)==1,"warning");
        textures+=int(photo);
        stationText+=int(fallback && c.Caught);
        shopText+=int(fallback && !c.Caught);
        for (const auto& a:Text)
        {
            for (const auto& p:Panels)
                demand(!a.overlaps(p)||p.contains(a),"partial panel overlap "+a.text);
            for (const auto& p:Images) demand(!a.overlaps(p),"text/photo "+a.text);
        }
        for (const auto& p:Images)
        {
            demand(std::abs(p.w/Unit-(scene?384.f:510.f))<.01f,"unexpected photo size");
            demand(std::count_if(Panels.begin(),Panels.end(),[&](const Rect& a){return a.contains(p);})==1,
                   "photo not contained");
            for (const auto& a:Panels) if (a.contains(p))
                for (const auto& b:Panels) if (&a!=&b)
                {
                    const float gap=std::max({b.x-a.x-a.w,a.x-b.x-b.w,b.y-a.y-a.h,a.y-b.y-b.h});
                    minGap=std::min(minGap,gap/Unit);
                }
        }
        if (scene)
        {
            auto plan=CurrentLine(c,mode.Reel.Solved,mode.Order.Copied);
            demand(count(mode.MixerSignal.Reply(c,plan.Words))==1 && count(plan.Speaker)==1,"scene text");
            if (const auto* Action=mode.MixerSignal.Prompt(c)) demand(count(Action)==1,"missing signal");
            ++scenes;
        }
        else if (r.Open())
        {
            auto line=r.Exchange(c);
            const std::string words(line.Words);
            demand(std::count_if(words.begin(),words.end(),[](unsigned char x){return (x&0xc0)!=0x80;})<=48,"long caption");
            if (line.Camera==Shot::Witness) demand(line.Speaker==std::string(Name(c.Partner())),"passenger");
            if (line.Camera==Shot::Driver) demand(line.Speaker==std::string(Name(c.Lead)),"driver");
            demand(count(line.Words)==1 && count(line.Speaker)==1,"exchange");
            if (r.Asking()) for(int i=1;i<=2;++i) demand(count(r.OptionText(c,i))==1,"missing question");
            if (denial) ++denials;
            else if (r.Now==Step::Answer) ++answers;
            else if (r.Now==Step::Follow) ++follow;
            else ++codas;
        }
        else
        {
            demand(count("Решение Царёва")==int(c.Place==Stop::Square || c.Place==Stop::Start),"wrong author");
            for(int i=1;i<=c.Choices();++i) demand(count(Option(c.Place,i))==1,"choice");
            ++choices;
        }
    }
    void run()
    {
        for (auto lead:{Hero::Tsarev,Hero::Utyug})
        {
            MockMode mode;
            auto& c=mode.Story;
            c.Lead=lead;
            c.Mode=Phase::Scene;
            for (int i=0;i<3;++i) { c.Time=4.*i; sample(mode); }
            c.Mode=Phase::Choice;
            sample(mode);
            c.Place=Stop::Shop;
            sample(mode);
            c.Place=Stop::End;
            c.Mode=Phase::Scene;
            for (auto end:{Ending::Premiere,Ending::SecondTake,Ending::TsarevAlone,Ending::UtyugAlone})
            {
                c.Final=end;
                for (int i=0;i<8;++i) { c.Time=4.*i; sample(mode); }
                for (double t:{19.,19.15,19.99,21.24,21.25,31.999}) { c.Time=t; sample(mode); }
            }
        }
        for (bool called:{false,true}) for (bool warning:{false,true})
        {
            MockMode mode;
            if (warning) mode.StoryWarning="Сохранение недоступно. Игра без записи.";
            auto& c=mode.Story;
            c.Place=Stop::End; c.Mode=Phase::Scene; c.Final=Ending::Premiere;
            c.Together=c.Receipt=c.Live=true;
            c.Mix=Job::Broken;
            for (double t:{8.4,8.5,10.,11.5,12.,13.6,13.66,15.95,16.})
            {
                c.Time=t;
                mode.MixerSignal.Tick(c,called && t==10.);
                sample(mode);
            }
        }
        for (int mask=0;mask<512;++mask)
        {
            MockMode mode;
            auto& c=mode.Story;
            c.Place=Stop::Square;
            c.Lead=(mask&1)?Hero::Utyug:Hero::Tsarev;
            c.StationDriver=(mask&2)?Hero::Utyug:Hero::Tsarev;
            c.Caught=mask&4; c.Film=mask&8; c.Together=mask&16; c.Negative=mask&32;
            c.Receipt=mask&256;
            if (c.Receipt && c.Film) continue;
            if (c.Negative && !(c.Film && c.Caught && c.Together)) continue;
            if (mask&64) mode.StationPhoto=Token; // also check stale texture after a miss
            if (mask&128) mode.StoryWarning="Сохранение недоступно. Игра без записи.";
            c.Mode=Phase::Scene;
            for (double time:{0.,1.89999,1.9,3.99999,4.,7.99999,8.,11.99999}) {c.Time=time;sample(mode);}
            c.Mode=Phase::Choice; c.Time=0;
            sample(mode);
            auto& review=mode.Dispute;
            demand(review.Tick(c,0,true,false,0) && review.Now==Step::Denial,"open");
            sample(mode);
            const auto denial=review;
            for (int pick:{1,2})
            {
                review=denial; review.Tick(c,0,false,false,pick);
                demand(review.Now==Step::Answer,"answer");
                for (int i=0;i<3;++i)
                {
                    sample(mode);
                    if (i==2) break;
                    if (c.Receipt && pick==2)
                    {
                        review.Time=4.*(i+1)-.00001;
                        sample(mode);
                    }
                    review.Tick(c,0,true,false,0);
                }
                const bool matched=review.Matched(c);
                review.Tick(c,0,false,false,1);
                if (!matched){demand(review.Now==Step::Denial,"retry");sample(mode);continue;}
                demand(review.Now==Step::Follow,"follow");sample(mode);
                const auto question=review;
                for (int response:{1,2})
                {
                    review=question;review.Tick(c,0,false,false,response);
                    demand(review.Now==Step::Coda,"coda");
                    for(int i=0;i<3;++i){sample(mode); if(i!=2)review.Tick(c,0,true,false,0);}
                }
            }
        }
        demand(proofs==256,"waybill coverage");
        std::cout<<Screen.w<<','<<Screen.h<<','<<scenes+choices+denials+answers+follow+codas<<','
                 <<scenes<<','<<choices<<','<<denials<<','<<answers<<','<<follow<<','<<codas<<','
                 <<textures<<','<<stationText<<','<<shopText<<','<<labels<<','<<minGap<<','<<proofs<<'\n';
    }
};

int main()
{
    std::cout<<"width,height,frames,scenes,choices,denials,answers,follow,codas,texture,station_text,paint_text,labels,min_photo_panel_gap_units,waybill\n";
    for (auto [w,h]:{std::pair{1280,720},{1024,768},{2520,1080},{3840,1080},{3440,1440},{1920,1080}})
        Harness(w,h).run();
}
