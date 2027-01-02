// №79. Из unreal/: HaltClearance Content/PosadkaData [UTUG]
// Расстояния в см от вершин одетого тела Царёва (слой Body, без лица и волос)
// до сеток кушетки, будки, створки и рычага. Пол меряем отдельно от препятствий.
// Дискретная проверка поз, без интерполяции между кадрами и через склейку.
#include "PosadkaHaltBody.h"
#include "PosadkaHaltStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <numbers>

namespace
{
namespace X=PosadkaHalt;
using PosadkaRig::Vec;
using Triangle=std::array<Vec,3>;
Vec operator-(Vec A,Vec B){return A+B*(-1.f);}

float Distance2(const Triangle& F,Vec P)
{
    using PosadkaReunion::Gesture::Cross;
    const Vec N=Cross(F[1]-F[0],F[2]-F[0]);
    bool Inside=N.Size2()>1.e-12f;
    float D=(P-F[0]).Size2();
    for (int I=0;I<3;++I)
    {
        const Vec A=P-F[I],E=F[(I+1)%3]-F[I];
        if (Cross(E,A).Dot(N)<0.f) Inside=false;
        const float T=std::clamp(A.Dot(E)/std::max(E.Size2(),1.e-16f),0.f,1.f);
        D=std::min(D,(A-E*T).Size2());
    }
    const float H=(P-F[0]).Dot(N);
    return Inside ? H*H/N.Size2():D;
}
struct Box
{
    Vec Lo{1.e6f,1.e6f,1.e6f},Hi{-1.e6f,-1.e6f,-1.e6f};
    void Add(Vec P)
    {
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    float Gap2(const Box& Q) const
    {
        const Vec A=Lo-Q.Hi,B=Q.Lo-Hi;
        return Vec{std::max({A.X,B.X,0.f}),std::max({A.Y,B.Y,0.f}),std::max({A.Z,B.Z,0.f})}.Size2();
    }
};

struct Record
{
    float Value=1.e9f;
    double At=0.;
    Vec Position{};
    void Add(float D,double T,Vec P)
    {
        if (D<Value) {Value=D;At=T;Position=P;}
    }
};

// Близкие вершины из исходной позы проверяем группой. После скиннинга
// каждый кадр строим их реальную границу независимо от разворота корпуса.
using Patches=std::map<std::array<int,6>,std::vector<PosadkaRig::Vertex>>;
Patches GroupByCell(const PosadkaRig::Model& Rig)
{
    Patches Body;
    for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
    {
        const int K=U.Joint[std::max_element(U.Weight,U.Weight+4)-U.Weight];
        const int Group=K<5 ? 0:K<13 || K>=21 ? 1:2;
        const bool Hand=K==7 || K==8 || K==21 || K==23;
        const int Shoe=K==15 || K==16 ? 0:K==19 || K==20 ? 1:-1;
        Body[{Group,Hand,Shoe,int(std::floor(U.P.X*16)),int(std::floor(U.P.Y*16)),int(std::floor(U.P.Z*16))}].push_back(U);
    }
    return Body;
}

// Индексы строятся однажды в локальных координатах предметов.
struct Surface
{
    struct Node
    {
        Box Bounds;
        int First,Left=-1,Right=-1;
    };
    std::vector<Triangle> Faces;
    std::vector<Node> Nodes;

    int Split(int First,int Last)
    {
        Node N{{},First};
        for (int I=First;I<Last;++I) for (Vec P:Faces[I]) N.Bounds.Add(P);
        const int Id=int(Nodes.size());
        Nodes.push_back(N);
        if (Last-First==1) return Id;
        const Vec Span=N.Bounds.Hi-N.Bounds.Lo;
        const auto Key=[Span](const Triangle& F)
        {
            const Vec C=F[0]+F[1]+F[2];
            return Span.X>std::max(Span.Y,Span.Z) ? C.X:Span.Y>Span.Z ? C.Y:C.Z;
        };
        const int Mid=(First+Last)/2;
        std::nth_element(Faces.begin()+First,Faces.begin()+Mid,Faces.begin()+Last,
            [&](const Triangle& A,const Triangle& B){return Key(A)<Key(B);});
        Nodes[Id].Left=Split(First,Mid);
        Nodes[Id].Right=Split(Mid,Last);
        return Id;
    }
    explicit Surface(int Part)
    {
        const auto M=X::Part({},Part);
        for (size_t I=0;I<M.Indices.size();I+=3)
        {
            Triangle F;
            for (int J=0;J<3;++J)
            {
                const auto& P=M.Vertices[M.Indices[I+J]].Position;
                F[J]={P[0],P[1],P[2]};
            }
            // У досок и шляпок гвоздей Z ≤ 0,04. Порог, печь и плинтусы остаются.
            if (Part==X::Room && std::max({F[0].Z,F[1].Z,F[2].Z})<.05f) continue;
            Faces.push_back(F);
        }
        assert(!Faces.empty());
        Split(0,int(Faces.size()));
    }
    void Nearest(const Box& Cell,const std::vector<Vec>& Points,Record& Best,double Time,int Id=0) const
    {
        const auto& N=Nodes[Id];
        if (N.Bounds.Gap2(Cell)>=Best.Value) return;
        if (N.Left<0)
        {
            for (Vec P:Points) if (N.Bounds.Gap2({P,P})<Best.Value)
                Best.Add(Distance2(Faces[N.First],P),Time,P);
            return;
        }
        Nearest(Cell,Points,Best,Time,N.Left);
        Nearest(Cell,Points,Best,Time,N.Right);
    }
};
struct Scene
{
    Surface Bed{X::Cot},Cabin{X::Room},Door{X::DoorLeaf},Lever{X::Lever};
};

// При положительном Pitch нос +X поднимается. Точки тела переносим
// в систему предмета, для отчёта возвращаем их в сантиметры сцены.
struct Frame
{
    Vec Center,Forward,Right,Up;
    Frame(const X::Take& V,int Part)
    {
        const auto O=X::Place(V,Part);
        Center={float(O.X),float(O.Y),float(O.Z)};
        const double Y=X::Turn(V,Part)*std::numbers::pi/180.,P=X::Pitch(V,Part)*std::numbers::pi/180.;
        const float C=float(std::cos(Y)),S=float(std::sin(Y)),A=float(std::cos(P)),B=float(std::sin(P));
        Forward={C*A,S*A,B};
        Right={-S,C,0};
        Up={-C*B,-S*B,A};
    }
    Vec Local(Vec P) const
    {
        const Vec D=P-Center;
        return {D.Dot(Forward),D.Dot(Right),D.Dot(Up)};
    }
    Vec World(Vec P) const {return Center+Forward*P.X+Right*P.Y+Up*P.Z;}
};
struct Cloud
{
    Box Cell;
    std::vector<Vec> Points;
    void Clear(){Cell={};Points.clear();}
    void Add(Vec P){Cell.Add(P);Points.push_back(P);}
    void Check(const Surface& Mesh,const Frame& Space,Record& Best,double T) const
    {
        Record Hit=Best;
        Mesh.Nearest(Cell,Points,Hit,T);
        if (Hit.Value<Best.Value) Best.Add(Hit.Value,T,Space.World(Hit.Position));
    }
};
struct Pass
{
    Record Cot[3],Room[3],Leaf[3],Handle[3],Sole,Barrel;
    Record Hold,Loose{0.f};
    Record Floor[2],Threshold[2][2],Aperture[2],Hover{-1.e9f},Outside{-1.e9f};
    int Frames=0,Contacts=0,Crossings=0;
    bool Clear=true;
    void Measure(const X::Take& V,const PosadkaRig::Model& Rig,const PosadkaGait::Library& Gait,
                 const Scene& Set,const Patches& Body)
    {
        float B[27*12]{};
        X::Pose(V,false,Gait,Rig,B);
        const auto M=X::Where(V,false);
        const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
        // Проверяем каждый кадр полной опоры левой кисти, включая отпускание на границе.
        const bool Holding=V.Now==X::Phase::Source && V.T*1000.+1.e-5>=X::Exit::GripMs &&
                           V.T*1000.-1.e-5<=X::Exit::ReleaseMs;
        Record Contact,Plant;
        // Вход и выход в фазе Listen. За каждое пересечение плоскости стены
        // считаем одну смену стороны, а не число кадров за пределами будки.
        const int Inward=C<0.f ? 1:0;
        if (M.X>Outside.Value) Outside={M.X,V.T,{M.X,M.Y,M.Z}};
        if ((M.X>=320.f)!=(Crossings%2==1))
        {
            ++Crossings;
            Clear&=M.Y>4.f && M.Y<100.f && Inward==(Crossings==2);
        }
        const Frame Door(V,X::DoorLeaf),Lever(V,X::Lever);
        Cloud World,Panel,Grip;
        for (const auto& [Key,Vertices]:Body)
        {
            const int Group=Key[0],Hand=Key[1],Shoe=Key[2];
            World.Clear();Panel.Clear();Grip.Clear();
            for (const auto& U:Vertices)
            {
                const auto H=PosadkaRig::Bone(B,U).Point(U.P).UE(100);
                const Vec P{M.X+C*H.X-S*H.Y,M.Y+S*H.X+C*H.Y,M.Z+H.Z};
                assert(P.Valid(800));
                const Vec Q=Lever.Local(P);
                World.Add(P);
                Panel.Add(Door.Local(P));
                Grip.Add(Q);
                if (Group==2) Sole.Add(P.Z,V.T,P);
                if (Shoe>=0)
                {
                    Plant.Add(P.Z,V.T,P);
                    Floor[Shoe].Add(P.Z,V.T,P);
                }
                // Геометрия обоих косяков в Vestibule. Весь проём на полную
                // толщину коробки, со знаком для проникновения за край.
                if (P.X>=308.f && P.X<=328.f)
                {
                    Aperture[Inward].Add(std::min({P.Y-4.f,100.f-P.Y,205.f-P.Z}),V.T,P);
                    if (Shoe>=0) Threshold[Inward][Shoe].Add(P.Z,V.T,P);
                }
                // Внутри прямого участка бакелитовой ручки знак важен.
                if (Q.X>=4.f && Q.X<=14.f) Barrel.Add(Q.Y*Q.Y+Q.Z*Q.Z,V.T,P);
            }
            Set.Bed.Nearest(World.Cell,World.Points,Cot[Group],V.T);
            Set.Cabin.Nearest(World.Cell,World.Points,Room[Group],V.T);
            Panel.Check(Set.Door,Door,Leaf[Group],V.T);
            Grip.Check(Set.Lever,Lever,Handle[Group],V.T);
            if (Holding && Hand) Grip.Check(Set.Lever,Lever,Contact,V.T);
        }
        if (Plant.Value>Hover.Value) Hover=Plant;
        if (Holding)
        {
            const auto P=Lever.Local(Contact.Position);
            // Ближайшая точка именно на рукояти, вне латунного колена и накладки.
            Clear&=P.X>=4.f && P.X<=14.f && std::hypot(P.Y,P.Z)<2.1f;
            ++Contacts;
            if (Contact.Value<Hold.Value) Hold=Contact;
            if (Contact.Value>Loose.Value) Loose=Contact;
        }
        ++Frames;
    }
    bool Report(int Hz,const char* Phase,bool Door=false,bool Passage=false) const
    {
        bool Good=Frames>0 && Clear && Barrel.Value>=1.86f*1.86f;
        const auto Row=[&](const char* Part,const char* Object,const Record& R,float Cm,int Count=0)
        {
            std::printf("%d,%s,%d,%s,%s,%.5f,%.6f,%.3f,%.3f,%.3f\n",
                Hz,Phase,Count ? Count:Frames,Part,Object,Cm,R.At,R.Position.X,R.Position.Y,R.Position.Z);
            Good&=R.Value<1.e9f && Cm>=-.05f;
        };
        for (int I=0;I<3;++I)
        {
            const char* Name=I==0 ? "body":I==1 ? "arms":"legs";
            // До мебели и стен минимум 5 мм. У пальцев при касании оставляем 0,2 мм.
            const float Limit=I==1 && Door ? .02f:.5f;
            Good&=Cot[I].Value>=.5f*.5f && Room[I].Value>=.5f*.5f &&
                  Leaf[I].Value>=.5f*.5f && Handle[I].Value>=Limit*Limit;
            Row(Name,"cot",Cot[I],std::sqrt(Cot[I].Value));
            Row(Name,"room",Room[I],std::sqrt(Room[I].Value));
            Row(Name,"door_leaf",Leaf[I],std::sqrt(Leaf[I].Value));
            Row(Name,"lever",Handle[I],std::sqrt(Handle[I].Value));
        }
        Row("legs","floor",Sole,Sole.Value);
        Row("left_boot","floor",Floor[0],Floor[0].Value);
        Row("right_boot","floor",Floor[1],Floor[1].Value);
        Row("boots","max_air",Hover,Hover.Value);
        Good&=Hover.Value<=.05f && Crossings==(Passage ? 2:0);
        if (Passage)
        {
            // Центр разворота минимум в 34 см за стеной. Обе подошвы проходят порог.
            Good&=Outside.Value>=354.f;
            Row("root","past_wall",Outside,Outside.Value-320.f);
            for (int I:{0,1})
            {
                Good&=Aperture[I].Value>=.5f;
                Row("all",I ? "aperture_in":"aperture_out",Aperture[I],Aperture[I].Value);
                for (int J:{0,1})
                    Row(J ? "right_boot":"left_boot",I ? "threshold_in":"threshold_out",
                        Threshold[I][J],Threshold[I][J].Value);
            }
        }
        if (Door)
        {
            // Ближайшая вершина кисти не отходит от ручки более чем на 2 мм за весь хват.
            Good&=Contacts>=Hz*(X::Exit::ReleaseMs-X::Exit::GripMs)/1000 && Contacts>0 &&
                  Loose.Value<=.2f*.2f;
            Row("all","lever_cylinder",Barrel,std::sqrt(Barrel.Value)-1.86f);
            Row("left_hand","grip",Hold,std::sqrt(Hold.Value),Contacts);
            Row("left_hand","grip_farthest",Loose,std::sqrt(Loose.Value),Contacts);
        }
        return Good;
    }
};

template<class T> void Read(T& Asset,const std::filesystem::path& Path)
{
    std::ifstream Input(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    assert(Input && Asset.Load(Bytes.data(),Bytes.size()));
}
}

int main(int argc,char** argv)
{
    if (argc!=2 && argc!=3) return 2;
    PosadkaRig::Model Rig;
    PosadkaGait::Library Gait;
    const std::filesystem::path Data=argv[1];
    Read(Gait,Data/"runtime/hero.gait");
    Read(Rig,Data/"runtime/hero.rig");
    const Scene Set;
    const auto Body=GroupByCell(Rig);
    std::puts("hz,phase,frames,group,object,distance_cm,phase_time_s,x_cm,y_cm,z_cm");
    bool Good=true;
    for (int Hz:{30,60,120})
    {
        // Первый вариант HaltReview. Подъём на 10,2 с и выбор на 14 с.
        X::Take V;
        V.Cut(X::Phase::Entry);
        Pass Out,Back,End;
        for (int Tick=0;Tick<(27+X::Exit::ExtraMs*.001)*Hz && V.Now!=X::Phase::After;++Tick)
        {
            if (V.Now==X::Phase::Source && V.T+1.e-6>=4.5) Out.Measure(V,Rig,Gait,Set,Body);
            if (V.Now==X::Phase::Listen)
                (V.T<=2.92+X::Exit::ExtraMs*.001 ? Back:End).Measure(V,Rig,Gait,Set,Body);
            V.Advance(1./Hz,Tick+1==14*Hz ? 1:0,Tick==102*Hz/10);
        }
        assert(V.Caught && V.Pick==1 && V.Now==X::Phase::After);
        Good&=Out.Report(Hz,"Source",true);
        Good&=Back.Report(Hz,"Listen",false,true);
        Good&=End.Report(Hz,"ListenTail");
        std::fflush(stdout);
    }
    return Good ? 0:1;
}
