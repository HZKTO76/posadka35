// Tests/ProjectorHud.py подставляет тела методов из игрового .cpp.
// Записываем команды рисования, шрифты и цветовой вывод UE здесь недоступны.
#include "PosadkaProjector.h"
#include "PosadkaWaybill.h"
#include "PosadkaDraft.h"
#include "PosadkaSideJob.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#define UTF8_TO_TCHAR(k) (k)
#define TEXT(k) (k)
struct FString:std::string
{
    using std::string::string;
    FString(std::string text):std::string(std::move(text)) {}
    static FString Printf(const char* fmt,int value)
    {
        char s[128];
        std::snprintf(s,sizeof(s),fmt,value);
        return s;
    }
};
struct FLinearColor
{
    float r,g,b,a;
    FLinearColor(float R,float G,float B,float A=1):r(R),g(G),b(B),a(A) {}
};
struct FVector2D {float x,y;};
enum Blend {BLEND_Translucent,BLEND_Opaque};
struct UTexture2D {int index;};
bool IsValid(const UTexture2D* t) {return t!=nullptr;}
struct Pictures
{
    struct Ptr
    {
        UTexture2D value;
        bool enabled=true;
        const UTexture2D* Get() const {return enabled ? &value:nullptr;}
    };
    std::array<Ptr,8> items{};
    Pictures() {int i=0;for(auto& c:items) c.value.index=i++;}
    int count=8;
    int Num() const {return count;}
    bool IsValidIndex(int i) const {return i>=0 && i<count;}
    const Ptr& operator[](int i) const {return items.at(i);}
};
struct APosadkaMode
{
    PosadkaStory::Campaign Story;
    PosadkaStory::Projector Reel;
    Pictures ProjectorFrames,WaybillFrames;
    PosadkaStory::Waybill Order;
    PosadkaStory::SideJob Errand;
};
struct Rect
{
    float x,y,w,h;
    bool overlaps(const Rect& p) const
    {
        return x<p.x+p.w-.01f && x+w>p.x+.01f && y<p.y+p.h-.01f && y+h>p.y+.01f;
    }
};

struct APosadkaHud
{
    std::ofstream out;
    float W,H,Unit;
    std::vector<Rect> text,photos;
    std::vector<std::string> words;
    int fades=0;
    bool forms=false;
    void DrawWaybillProof(const APosadkaMode&,float,float);
    void DrawWaybill(const APosadkaMode&,float,float);
    double shift;
    void DrawProjector(const APosadkaMode&,float,float);
    void DrawSideJob(const APosadkaMode&,float,float);
    void DrawDraft(const APosadkaMode&,float,float);

    APosadkaHud(int w,int h,const std::string& key,double dx=0):
        W(w),H(h),Unit(std::min(W/1280.f,H/720.f)),shift(dx)
    {
        if (w==1280 && !key.empty())
        {
            out.open(key+".txt");
            assert(out);
        }
    }
    void bounds(const Rect& b) const
    {
        assert(b.x>=-.001 && b.y>=-.001 && b.w>0 && b.h>0 &&
               b.x+b.w<=W+.001 && b.y+b.h<=H+.001);
    }
    void colour(FLinearColor c) {out<<' '<<c.r<<' '<<c.g<<' '<<c.b<<' '<<c.a;}
    void Box(float x,float y,float w,float h,FLinearColor c)
    {
        bounds({x*Unit,y*Unit,w*Unit,h*Unit});
        out<<"B "<<x<<' '<<y<<' '<<w<<' '<<h; colour(c); out<<'\n';
    }
    void Line(FVector2D a,FVector2D b,FLinearColor c,float width)
    {
        for (const auto p:{a,b}) bounds({p.x*Unit,p.y*Unit,width*Unit,width*Unit});
        out<<"S "<<a.x<<' '<<a.y<<' '<<b.x<<' '<<b.y<<' '<<width; colour(c); out<<'\n';
    }
    void Label(const FString& s,float x,float y,float size,FLinearColor c,float maxw,bool center=false)
    {
        // Настоящий Label уменьшает до min(Size/FontHeight, MaxWidth/FontWidth).
        const Rect b{Unit*(center ? x-maxw*.5f:x),Unit*(y-size*.5f),maxw*Unit,size*Unit};
        assert(!s.empty());
        bounds(b);
        for (auto& t:text) assert(!t.overlaps(b));
        for (auto& t:photos) assert(!t.overlaps(b));
        text.push_back(b);
        words.push_back(s);
        out<<"L "<<x<<' '<<y<<' '<<size<<' '<<maxw<<' '<<center; colour(c); out<<' '<<s<<'\n';
    }
    void DrawTexture(const UTexture2D* t,float x,float y,float w,float h,float u,float v,
                     float du,float dv,FLinearColor c,Blend b)
    {
        const Rect p{x,y,w,h};
        bounds(p);
        for (auto& l:text) assert(!l.overlaps(p));
        if (b==BLEND_Translucent)
        {
            assert(photos.size()==1 && photos[0].overlaps(p));
            if (forms) assert(c.a>0 && c.a<=1 && (t->index==5 || t->index==6));
            else
            {
                assert(c.a==.5f && t->index==6);
                assert(std::abs(960*u-326-shift)<.001 && std::abs(v*540-100)<.001);
            }
            ++fades;
        }
        else for (auto& q:photos) assert(!q.overlaps(p));
        if (du<1 && forms)
            assert(du==.5f && dv==1 && v==0 && u==.5f*photos.size() && t->index==5+int(photos.size()));
        if (du<1 && b==BLEND_Opaque && !forms)
            assert(t->index==2 && std::abs(960*u-326)<.001 && std::abs(v*540-99)<.001);
        photos.push_back(p);
        assert(u>=0 && v>=0 && du>0 && dv>0 && u+du<=1.00001 && v+dv<=1.00001);
        assert(std::abs((w/h)/(du/dv)-(forms ? 780.f/438:16.f/9))<.0001f);
        out<<"T "<<t->index<<' '<<x/Unit<<' '<<y/Unit<<' '<<w/Unit<<' '<<h/Unit
           <<' '<<u<<' '<<v<<' '<<du<<' '<<dv<<' '<<c.a<<'\n';
    }
    void expect(const char* s) const {assert(std::count(words.begin(),words.end(),s)==1);}
};

#include "ProjectorHud.inl"
#include "WaybillHud.inl"
#include "CheckWaybill.inl"

int main()
{
    using namespace PosadkaStory;
    using Stage=Projector::Phase;
    int films=0,jobs=0,drafts=0;
    for (auto [w,h]:{std::pair{1280,720},{1024,768},{2560,1080},{3840,1080},{1920,1080}})
    {
        APosadkaMode m;
        CheckWaybill(m,w,h);
        auto& r=m.Reel;
        const auto film=[&](const std::string& key,bool empty=false)
        {
            APosadkaHud hud(w,h,key,r.Shift);
            hud.DrawProjector(m,w/hud.Unit,h/hud.Unit);
            const bool overlap=r.Step==Stage::Align || r.Step==Stage::Found;
            assert(hud.photos.size()==(empty ? 0:overlap ? 2:r.SecondRole() ? 6:5));
            assert(hud.fades==int(overlap && !empty));
            hud.expect(r.Prompt());
            ++films;
        };
        r.Start();
        const auto tick=[&](int dir=0,bool e=false,bool tab=false,bool hold=false)
        {
            r.Tick(.1,dir,bool(dir),e,e||hold,tab,false,false,[]{return true;});
        };
        film("intro"); tick(1); tick(1); film("first"); tick(0,true); film("pass");
        tick(0,false,true); film("other"); tick(0,true); film("wrong");
        tick(1); tick(1); film("pair"); tick(0,true); film("align");
        for (int j=0;j<10;++j) tick(-1);
        assert(r.Aligned()); film("focus");
        tick(0,true); tick(0,false,false,true); film("holding");
        for (int j=0;j<3;++j) tick(0,false,false,true);
        assert(r.Step==Stage::Found); film("found");
        for (int dx=-100;dx<=100;++dx)
        {
            r.Step=Stage::Align; r.Lock=0; r.Shift=dx; film("");
        }
        for (auto& p:m.ProjectorFrames.items) p.enabled=false;
        film("",true); r.Start(); film("",true);
        r={};
        auto& task=m.Errand;
        const auto job=[&](const std::string& key)
        {
            APosadkaHud hud(w,h,key);
            hud.DrawSideJob(m,w/hud.Unit,h/hud.Unit);
            assert(hud.photos.empty() && task.Open());
            hud.expect(task.Title());
            hud.expect(task.Line());
            hud.expect(task.Prompt());
            for (int i:{1,2})
            {
                hud.expect(task.Option(i));
                hud.expect(task.Consequence(i));
            }
            ++jobs;
        };
        for (bool mix:{true,false})
        {
            Campaign c;
            c.Place=mix ? Stop::Shop:Stop::Station;
            c.Lead=mix ? Hero::Tsarev:Hero::Utyug;
            const std::string name=mix ? "mix":"keys";
            assert(task.Start(c,0.,0.)); job(name);
            task.Tick(c,.01,2,false,false,false); job(name+"2");
            task.Tick(c,.01,1,false,false,false); job(name+"1");
            if (!mix)
            {
                assert(task.Waiting());
                for (int i=1;i<=150;++i)
                {
                    task.Tick(c,1./60.,0,false,false,false);
                    job(i==90 ? "waiting":"");
                }
                assert(!task.Waiting());
            }
            for (int i=0;i<7;++i) task.Tick(c,.1,0,!i,true,false);
            assert(task.Progress>0 && task.Progress<1); job(name+"hold");
            task.Tick(c,0,0,false,false,true);
            assert(!task.Open());
        }
        const auto draft=[&](const std::string& key)
        {
            const auto original=Draft(m.Story);
            for (Hero active:{Hero::Tsarev,Hero::Utyug})
            {
                m.Story.Lead=active;
                const auto notes=Draft(m.Story);
                for (std::size_t i=0;i<notes.size();++i)
                    assert(std::string(original[i])==notes[i]);
                const std::string caption=std::string("За рулём    /    ")+Name(active);
                APosadkaHud hud(w,h,key.empty() ? key:key+(active==Hero::Tsarev ? "_a":"_b"));
                hud.DrawDraft(m,w/hud.Unit,h/hud.Unit);
                assert(hud.photos.empty() && hud.words.size()==11);
                hud.expect(Chapter(m.Story));
                hud.expect("Царёв / Черновики");
                hud.expect(caption.c_str());
                hud.expect("Отпустите I");
                for (auto n:{"01","02","03"}) hud.expect(n);
                for (const char* line:notes) hud.expect(line);
                ++drafts;
            }
        };
        auto& story=m.Story;
        draft("start");
        story.Place=Stop::Projector;
        story.Film=true;
        draft("projector");
        story.Film=false;
        story.Place=Stop::Parts;
        draft("");
        // Проверяем все варианты текста вёрстки. Доступность ветвей
        // в самой кампании проверяют отдельно сценарные тесты.
        const auto jobsDone={Job::Missed,Job::Kept,Job::Broken};
        story.Place=Stop::Shop;
        draft("nocopy");
        story.Receipt=true;
        draft("copy");
        story.Receipt=false;
        for (int clue:{0,1,2}) for (Job result:jobsDone)
        {
            story.Film=clue!=0;
            story.Compared=clue==2;
            story.Mix=result;
            draft("");
        }
        story.Place=Stop::Station;
        for (bool both:{false,true}) for (Job result:jobsDone)
        {
            story.Together=both;
            story.Keys=result;
            draft(both && result==Job::Missed ? "station":"");
        }
        story.Place=Stop::Paint;
        draft("");
        story.Place=Stop::Square;
        for (int clue:{0,1,2}) for (Job mix:jobsDone) for (Job keys:jobsDone)
        {
            story.Caught=clue!=0;
            story.Negative=clue==2;
            story.Mix=mix;
            story.Keys=keys;
            draft(clue==1 && mix==Job::Kept && keys==Job::Kept ? "square":"");
        }
        story.Place=Stop::End;
        story.Mode=Phase::Finished;
        for (auto outcome:{Ending::Premiere,Ending::SecondTake,Ending::TsarevAlone,Ending::UtyugAlone})
        {
            story.Final=outcome;
            draft("");
        }
        story.Legacy=true;
        draft("");
    }
    std::cout<<"Waybill "<<5*(360+5+4)<<", projector "<<films<<", side jobs "<<jobs<<", drafts "<<drafts<<" OK (outside UE)\n";
}
