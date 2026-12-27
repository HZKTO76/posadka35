// Оклейка поверх готовой ливреи. Координаты, история и управление общие для UE и тестов.
#pragma once

#include "PosadkaInk.h"
#include "PosadkaOrbit.h"
#include "PosadkaFleetFilm.h"
#include <string>
#include <utility>

namespace PosadkaStickers
{
using PosadkaInk::Layer;
using PosadkaOrbit::Pi;
struct Stamp
{
    std::string Id, Name, Group;
    bool Lettering;
    double W, H;
};
struct State
{
    std::vector<Layer> Layers;
    int Selected = -1;
};
struct Point { double X = 0, Y = 0; };

// Пересекаем луч камеры с профилем выбранной стороны кузова.
// Shot уже в системе кузова. BodyPitch — угол кузова относительно
// шасси в радианах. X, Y курсора и размеры экрана в одинаковых единицах.
inline bool Project(const PosadkaOrbit::Shot& Shot, int Face, double W, double H,
                    double X, double Y, Point& Result, double BodyPitch=0.,int Variant=0)
{
    using PosadkaOrbit::Vec;
    Vec Axis = Shot.Target-Shot.Eye;
    if (Axis.Length()<.01 || W<=0 || H<=0 || !(Shot.Fov>0 && Shot.Fov<180)) return false;
    Axis = Axis*(1/Axis.Length());
    // Камера остаётся ровной, даже если машина опущена носом вниз.
    // В локальных координатах её горизонт строим от вертикали шасси
    // (sin(P),0,cos(P)), повёрнутой так же, как Eye и Target.
    const double C=std::cos(BodyPitch), S=std::sin(BodyPitch);
    const Vec Horizontal{-C*Axis.Y, C*Axis.X-S*Axis.Z, S*Axis.Y};
    const double D=Horizontal.Length();
    if (D<.001) return false;
    const Vec Right=Horizontal*(1/D);
    const Vec Up{Axis.Y*Right.Z-Axis.Z*Right.Y,
                 Axis.Z*Right.X-Axis.X*Right.Z,
                 Axis.X*Right.Y-Axis.Y*Right.X};
    const double Zoom = 2*std::tan(Shot.Fov*Pi/360)/W;
    const Vec Ray = Axis + Right*((X-W*.5)*Zoom) + Up*((H*.5-Y)*Zoom);
    const Vec Eye = Shot.Eye;
    Vec P;
    if (Variant && !PosadkaFleetFilm::Intersect(Eye,Ray,Face,Variant,P)) return false;
    if (Face==1 || Face==3)
    {
        const int Side = Face==1 ? 1 : -1;
        if (!Variant)
        {
            if (Side*Ray.Y>-.12 || Side*Eye.Y<80) return false;
            P = Eye + Ray*((Side*80-Eye.Y)/Ray.Y);
        }
        Result = {Side*P.X/220,(P.Z-80)/70};
    }
    else if (Face==2 || Face==4)
    {
        const int End = Face==4 ? 1 : -1;
        if (!Variant)
        {
            if (End*Ray.X>-.12 || End*Eye.X<210) return false;
            P = Eye + Ray*((End*210-Eye.X)/Ray.X);
        }
        Result = {-End*P.Y/90,(P.Z-65)/55};
    }
    else if (Face==5)
    {
        if (!Variant)
        {
            if (Ray.Z>-.12 || Eye.Z<146) return false;
            P = Eye + Ray*((146-Eye.Z)/Ray.Z);
            // На высоте крыши передняя кромка saray_base находится у X=33 см.
            if (P.X>34) P = Eye + Ray*((90-Eye.Z)/Ray.Z);
        }
        Result = {P.Y/90,P.X/220};
    }
    else return false;
    return std::isfinite(Result.X+Result.Y);
}

enum class Action
{
    None, Block, Tab, Side, OtherSide, Group, Page, Add, Select, Duplicate, Remove, Raise, Lower,
    Hide, Mirror, Paint, Opacity, Scale, Width, Height, Rotate, Skew, MoveX, MoveY, Center,
    Undo, Redo, Compare, Apply, Close, NewText, EditText, Library
};
struct Hit
{
    Action Command = Action::None;
    int Row = 0;
};

constexpr unsigned Colors[] = {
    0xffffff,0xd5d9df,0x9ea3af,0x575960,0x13213b,0x090b10,0xff342b,0xb01930,
    0xff761c,0xffbe19,0xffed60,0xbaff24,0x15ca55,0x00daa0,0x00c6ee,0x1467fa,
    0x283bbb,0x7c51fa,0xc449ff,0xff3c89,0xf89cad,0xdeb377,0x9f572e,0x534438
};

class Editor
{
    std::vector<State> Past, Future;
    std::vector<Layer> PreviewLayers;
    Point Start, Origin;
    bool Moved = false;
    void Remember()
    {
        if (Past.size()>=80) Past.erase(Past.begin());
        Past.push_back(Draft);
        Future.clear();
    }
    void Restore(std::vector<State>& From, std::vector<State>& To)
    {
        if (From.empty()) return;
        To.push_back(std::move(Draft));
        Draft=std::move(From.back());
        From.pop_back();
        Select(Draft.Selected);
    }
    void Select(int I)
    {
        Draft.Selected=I;
        if (I<0) return;
        const auto& L=Draft.Layers[I];
        Zone=L.Zone;
        if (Zone!=6 || (Face!=1 && Face!=3)) Face=Zone==6 ? 1 : Zone;
        LayerPage=(int(Draft.Layers.size())-1-I)/LayerCount;
    }
    static double Clamp(double V) { return std::clamp(V,-1.,1.); }

public:
    static constexpr int Limit=300, PageSize=12, LayerCount=5;
    std::vector<Stamp> Stamps;
    std::vector<std::string> Groups;
    std::vector<std::vector<int>> Pages;
    std::vector<Layer> Installed;
    State Draft;
    int Face=1, Zone=6, Tab=0, Group=0, Page=0, LayerPage=0;
    bool Active=false, Comparing=false, Dragging=false;

    bool Init()
    {
        Group=Page=0;
        Groups.clear();
        Pages.clear();
        for (int I=0; I<int(Stamps.size()); ++I)
        {
            const auto& S=Stamps[I];
            if (S.Name.empty() || S.Id.empty() || S.Group.empty() || !(S.W>0 && S.H>0)) return false;
            const int K=int(std::find(Groups.begin(),Groups.end(),S.Group)-Groups.begin());
            if (K==int(Groups.size())) { Groups.push_back(S.Group); Pages.emplace_back(); }
            Pages[K].push_back(I);
            if (S.Group=="Север 35") Group=K;
        }
        return !Stamps.empty() && Stamps.size()<=128;
    }
    // Пока камера выходит на борт, панель поднимается из-за нижнего края.
    // При смене плана между двумя бортами второй раз не выезжает.
    float PanelShift=0;
    void Transition(double Progress)
    {
        const double T=std::clamp(Progress/.55,0.,1.);
        PanelShift=std::min(PanelShift,float(228.*(1.-T*T*(3.-2.*T))));
    }
    void Open(bool Fly=false)
    {
        if (Active || Groups.empty()) return;
        Active=true;
        PanelShift=Fly ? 228.f : 0.f;
        Draft.Layers=Installed;
        Tab=LayerPage=0;
        Zone=6;
        Face=1;
        Select(int(Installed.size())-1);
    }
    void Close(bool Commit)
    {
        if (!Active) return;
        if (Commit) Installed=std::move(Draft.Layers);
        CancelPreview();
        Draft={};
        Past.clear();
        Future.clear();
        Active=Comparing=Dragging=false;
    }
    const std::vector<Layer>& Visible() const
    {
        if (!Active || Comparing) return Installed;
        return PreviewLayers.empty() ? Draft.Layers : PreviewLayers;
    }
    const Layer* Current() const { return Draft.Selected>=0 ? &Draft.Layers[Draft.Selected] : nullptr; }
    bool CanUndo() const { return !Past.empty(); }
    bool CanRedo() const { return !Future.empty(); }
    int PageCount() const
    {
        const int N = Tab==0 ? int(Pages[Group].size()) : int(Draft.Layers.size());
        return N ? 1+(N-1)/(Tab==0 ? PageSize : LayerCount) : 1;
    }
    int Direction() const { return Current() && Current()->Zone==6 && Face==1 ? -1 : 1; }
    void Add(int I)
    {
        if (!Active || Comparing || I<0 || I>=int(Stamps.size()) || Draft.Layers.size()>=Limit) return;
        Remember();
        const auto& S=Stamps[I];
        Layer L;
        L.Stamp=I;
        L.Zone=Zone;
        L.W=S.W;
        L.H=S.H;
        L.Y=Zone==5 ? -.16 : (Zone==4 || Zone==2 ? -.5 : -.32);
        L.Lettering=S.Lettering;
        Draft.Layers.push_back(L);
        Select(int(Draft.Layers.size())-1);
    }
    const std::string& Name(const Layer& L) const { return L.Text.empty() ? Stamps[L.Stamp].Name : L.Text; }
private:
    bool MakeLetter(Layer& L, const std::string& Text, int Font, bool Edit, const PosadkaType::Font& Type) const
    {
        if (!Active || Comparing || !Type.Ready() || !PosadkaType::Valid(Text) || Font<0 || Font>=PosadkaType::Faces)
            return false;
        if (Edit ? !Current() || Current()->Text.empty() : Draft.Layers.size()>=Limit) return false;
        const double Ratio=Type.Aspect(Text,Font);
        if (!(Ratio>0)) return false;
        if (Edit) L=*Current();
        if (Edit)
        {
            if (Text==L.Text && Font==L.Font) return true;
            // Сохраняем высоту букв, ручное растяжение и центр надписи.
            L.W=std::clamp(L.W*Ratio/Type.Aspect(L.Text,L.Font),.01,8.);
        }
        else
        {
            L.Stamp=-1;
            L.Lettering=true;
            L.Zone=Zone;
            L.Y=Zone==5 ? -.16 : (Zone==4 || Zone==2 ? -.5 : -.36);
            L.H=std::max(.01,std::min(.245,(Zone==1 || Zone==3 || Zone==6 ? 2.25 : 1.25)/Ratio));
            L.W=std::clamp(L.H*Ratio,.01,8.);
        }
        L.Text=Text;
        L.Font=Font;
        return true;
    }
public:
    // Добавляем весь комплект за один шаг истории. Существующие слои
    // остаются снизу, выбор переходит на первый видимый новый слой.
    bool Append(const std::vector<Layer>& Layers)
    {
        if (!Active || Comparing || Previewing() || Layers.empty() ||
            Draft.Layers.size()+Layers.size()>Limit) return false;
        Remember();
        const int First=int(Draft.Layers.size());
        Draft.Layers.insert(Draft.Layers.end(),Layers.begin(),Layers.end());
        int I=First;
        while (I+1<int(Draft.Layers.size()) && (Draft.Layers[I].Hidden || !Draft.Layers[I].Opacity)) ++I;
        Select(I);
        Tab=1;
        return true;
    }
    bool Previewing() const { return !PreviewLayers.empty(); }
    void CancelPreview() { PreviewLayers.clear(); }
    bool Preview(const std::string& Text, int Font, bool Edit, const PosadkaType::Font& Type)
    {
        CancelPreview();
        Layer L;
        if (!MakeLetter(L,Text,Font,Edit,Type)) return false;
        PreviewLayers=Draft.Layers;
        if (Edit) PreviewLayers[Draft.Selected]=std::move(L);
        else PreviewLayers.push_back(std::move(L));
        return true;
    }
    bool Write(const std::string& Text, int Font, bool Edit, const PosadkaType::Font& Type)
    {
        Layer L;
        if (!MakeLetter(L,Text,Font,Edit,Type)) return false;
        CancelPreview();
        if (Edit && L==*Current()) return true;
        Remember();
        Dragging=false;
        if (Edit) Draft.Layers[Draft.Selected]=std::move(L);
        else Draft.Layers.push_back(std::move(L));
        Select(Edit ? Draft.Selected : int(Draft.Layers.size())-1);
        return true;
    }
    void BeginDrag(Point P, int Index)
    {
        if (!Active || Comparing || Index<0 || Index>=int(Draft.Layers.size())) return;
        Select(Index);
        const auto& L=*Current();
        Dragging=true;
        Moved=false;
        Start=P;
        Origin={L.X,L.Y};
    }
    void Drag(Point P)
    {
        if (!Dragging || Comparing || !Current()) return;
        auto& L=Draft.Layers[Draft.Selected];
        const double X=Clamp(Origin.X+Direction()*(P.X-Start.X)), Y=Clamp(Origin.Y+P.Y-Start.Y);
        if (L.X==X && L.Y==Y) return;
        if (!Moved) Remember();
        Moved=true;
        L.X=X;
        L.Y=Y;
    }
    void Do(Action A, int N=0)
    {
        if (!Active || A==Action::None) return;
        Dragging=false;
        if (A==Action::Close) { Close(false); return; }
        if (Comparing) return;
        if (A==Action::Apply) { Close(true); return; }
        const int Count=int(Draft.Layers.size()), I=Draft.Selected;
        switch (A)
        {
        case Action::Undo: Restore(Past,Future); return;
        case Action::Redo: Restore(Future,Past); return;
        case Action::Add: Add(N); return;
        case Action::Select: if (N>=0 && N<Count) Select(N); return;
        case Action::Tab: Tab=std::clamp(N,0,3); return;
        case Action::Group:
            Group=(Group+int(Groups.size())+N)%int(Groups.size());
            Page=0;
            return;
        case Action::Page:
        {
            int& Index=Tab==0 ? Page : LayerPage;
            Index=(Index+PageCount()+N)%PageCount();
            return;
        }
        case Action::OtherSide:
            if (Zone==6) Face=Face==1 ? 3 : 1;
            return;
        case Action::Side:
            if (N<1 || N>6) return;
            Zone=N;
            Face=N==6 ? (Face==3 ? 3 : 1) : N;
            if (Tab==0)
            {
                if (Current() && Current()->Zone!=Zone) Draft.Selected=-1;
                return;
            }
            break;
        default: break;
        }
        if (!Current()) return;
        Layer L=*Current();
        int Next=I;
        switch (A)
        {
        case Action::Duplicate:
            if (Count>=Limit) return;
            Remember();
            L.X=Clamp(L.X+(L.X>.9 ? -.06 : .06));
            L.Hidden=false;
            Draft.Layers.insert(Draft.Layers.begin()+I+1,L);
            Select(I+1);
            return;
        case Action::Remove:
            Remember();
            Draft.Layers.erase(Draft.Layers.begin()+I);
            Select(std::min(I,Count-2));
            return;
        case Action::Lower: Next=std::max(0,I-1); break;
        case Action::Raise: Next=std::min(Count-1,I+1); break;
        case Action::Mirror: L.Flip=!L.Flip; break;
        case Action::Hide: L.Hidden=!L.Hidden; break;
        case Action::Paint: if (N>=0 && N<int(std::size(Colors))) L.Color=Colors[N]; break;
        case Action::Opacity: L.Opacity=std::clamp(L.Opacity+N,0,100); break;
        case Action::MoveX: L.X=Clamp(L.X+Direction()*N*.005); break;
        case Action::MoveY: L.Y=Clamp(L.Y+N*.005); break;
        case Action::Rotate: L.Angle=std::remainder(L.Angle+Direction()*N*Pi/180,2*Pi); break;
        case Action::Skew: L.Skew=std::clamp(L.Skew+Direction()*N*.01,-2.,2.); break;
        case Action::Scale:
        {
            const double K=std::clamp(std::pow(1.05,N),.01/std::min(L.W,L.H),8./std::max(L.W,L.H));
            L.W=std::clamp(L.W*K,.01,8.);
            L.H=std::clamp(L.H*K,.01,8.);
            break;
        }
        case Action::Width: L.W=std::clamp(L.W+N*.01,.01,8.); break;
        case Action::Height: L.H=std::clamp(L.H+N*.01,.01,8.); break;
        case Action::Center: L.X=L.Y=0; break;
        case Action::Side: L.Zone=Zone; break;
        default: return;
        }
        if (L==*Current() && Next==I) return;
        Remember();
        Draft.Layers[I]=L;
        std::swap(Draft.Layers[I],Draft.Layers[Next]);
        Select(Next);
    }
};
}
