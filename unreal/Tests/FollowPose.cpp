// Из unreal/ после Prepare, без загрузки UE. Ровный участок, прямая видимость.
// c++ -std=c++20 -O2 Tests/Follow.cpp -o Saved/FollowTrace
// Saved/FollowTrace > route.csv
// c++ -std=c++20 -O2 Tests/FollowPose.cpp -o Saved/FollowPose
// Saved/FollowPose Content/PosadkaData route.csv Saved/Follow 1.5 7.5 [UtugData]
#include "../Source/Posadka35/PosadkaDuoPose.h"
#include "../Source/Posadka35/PosadkaPlant.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;
using Library=PosadkaGait::Library;
using Bones=std::array<float,27*12>;
constexpr float Radians=.017453292519943f;

void Check(bool Success,const char* Message)
{
    if (!Success) throw std::runtime_error(Message);
}
template<class T> void Load(T& Item,const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    if (!Item.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

struct BodyState
{
    float X=0,Y=0,Yaw=0,Speed=0;
    Vec Origin() const { return {100*X,100*Y,0}; }
    Vec Rotate(Vec P,float Direction=1) const
    {
        const float C=std::cos(Yaw*Radians),S=Direction*std::sin(Yaw*Radians);
        return {P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};
    }
};
struct Row
{
    double Time=0;
    BodyState Both[2];
    int Lead=0;
};

std::vector<Row> ReadTrack(const fs::path& Path)
{
    std::ifstream Input(Path);
    std::string Line;
    std::getline(Input,Line);
    if (Line.ends_with('\r')) Line.pop_back();
    Check(Line=="time,tsarev_x,tsarev_y,tsarev_yaw,tsarev_mps,utug_x,utug_y,utug_yaw,utug_mps,lead,phase",
          "expected partner walk telemetry");
    std::vector<Row> Rows;
    while (std::getline(Input,Line))
    {
        if (Line.empty()) continue;
        std::replace(Line.begin(),Line.end(),',',' ');
        std::istringstream In(Line);
        Row R;
        In>>R.Time;
        for (auto& B:R.Both)
        {
            In>>B.X>>B.Y>>B.Yaw>>B.Speed;
            Check(In && std::isfinite(B.X+B.Y+B.Yaw+B.Speed) && B.Speed>=0,"invalid actor");
        }
        std::string Phase;
        In>>R.Lead>>Phase;
        Check(In && (R.Lead==0 || R.Lead==1) && std::isfinite(R.Time),"invalid role");
        Check(Rows.empty() ? std::abs(R.Time)<1.e-6 :
              R.Time>Rows.back().Time && R.Time-Rows.back().Time<=.10001,"expected timestamps from zero at >=10 Hz");
        Rows.push_back(R);
    }
    Check(Rows.size()>1,"missing route");
    return Rows;
}

Transform Read(const Bones& M,int I)
{
    Transform T;
    std::memcpy(T.M,M.data()+I*12,sizeof(T.M));
    return T;
}

// На каждом отсчёте повторяем UPosadkaHero::Advance для ходьбы по плоскости.
// Оба накопителя фазы переживают смену ведущего. Снимок слева останавливает
// только ведомого в точке начала текущего отрезка.
struct Actor
{
    BodyState At;
    bool Grounding=true;
    PosadkaDuoPose::State Duo;
    PosadkaLocomotion::State Walk;
    PosadkaLocomotion::Feet Ground;
    Bones Live{};
    float Phase=0,Move=0,Run=0,Time=0;
    double Metres=0,Cycles=0;
    void Tick(const Library& G,const Model& Rig,float Dt,const BodyState& Next,const BodyState* Leader,bool Utug)
    {
        At=Next;
        const auto Focus=Leader ? At.Rotate(Leader->Origin()+At.Origin()*(-1),-1) : Vec{};
        Duo.Advance(Dt,Utug,Focus.X,Focus.Y,0);
        Time=std::fmod(Time+Dt,2512.f);
        const float PreviousPhase=Walk.Phase,PreviousRun=Walk.Run;
        Walk.Advance({100.*At.X,100.*At.Y,0,At.Yaw},Dt,false,0);
        Check(Dt==0 || std::abs(Walk.Distance-At.Speed*100*Dt)<.003f,"path discontinuity");
        Phase=Walk.Phase;
        Move=Walk.Move;
        Run=Walk.Run;
        Metres+=At.Speed*Dt;
        const float Step=std::remainder(Phase-PreviousPhase-Walk.Centre(Run)+Walk.Centre(PreviousRun),1.f);
        const float Nominal=Walk.Speed>1.f ? std::min(2.3f*Dt,
            Walk.Distance*Walk.StepWeight/(Library::StrideCm(Run)*std::max(.12f,Move)*Walk.Amplitude)):0.f;
        Check(std::abs(Step-Nominal)<.00001f,"phase discontinuity");
        Cycles+=Step;

        // Подтягиваем стопы ровно один раз за такт. Аудит и экспорт
        // одного кадра не должны дважды сдвигать опору.
        auto L=Duo.Frame(Time,Utug,false);
        Walk.Act(L.Posture);
        G.Sample(Time,Phase,Move*Walk.Amplitude,Run,0,0,2.f,Live.data(),&L.Posture);
        Raw=Live;
        PosadkaFooting::Align(Rig,Live.data(),Run,0.f,0.f);
        Ground.Apply(Walk,Live.data(),Rig,0,[](Vec){return PosadkaLocomotion::Floor{};});
    }

    Bones Raw{};
    Bones Sample(const Model& Rig,bool Utug,float& Closed) const
    {
        Bones M=Grounding ? Live:Raw;
        const auto L=Duo.Frame(Time,Utug,false);
        L.Gaze(Rig,M.data(),2.f);
        Closed=L.Closed;
        const auto Head=Read(M,4);
        // Глаза принадлежат компоненту головы. Переносим их в ту же
        // систему координат, что у остальных секций WALK.
        for (int J=0;J<2;++J)
        {
            const auto Eye=Read(M,25+J);
            for (int I=0;I<4;++I)
            {
                const Vec V{Eye.M[I],Eye.M[4+I],Eye.M[8+I]};
                const auto R=I<3 ? Head.Rotate(V) : Head.Point(V);
                auto* Out=M.data()+12*(25+J)+I;
                Out[0]=R.X; Out[4]=R.Y; Out[8]=R.Z;
            }
            const auto C=Rig.Centers[J];
            Check((Head.Point(C)+Read(M,25+J).Point(C)*(-1)).Size2()<1.e-12f,"eye pivot");
        }
        return M;
    }

    float Write(const fs::path& Dest,const Model& Rig,bool Utug,Vec Towards) const
    {
        float Closed;
        const auto M=Sample(Rig,Utug,Closed);
        std::ofstream File(Dest,std::ios::binary);
        File.write("WALK",4);
        float Reach=0;
        for (int L=0;L<LayerCount;++L)
            Skin(Rig.Parts[L],M.data(),Closed,[&](size_t,Vec P,Vec N,Vec)
            {
                Check(P.Valid(220) && std::abs(N.Size2()-1)<.0001f,"non-finite WALK");
                P=At.Rotate(P);
                if (L!=Glasses) Reach=std::max(Reach,P.Dot(Towards));
                P=P+At.Origin();
                N=At.Rotate(N);
                File.write(reinterpret_cast<const char*>(&P),sizeof(P));
                File.write(reinterpret_cast<const char*>(&N),sizeof(N));
            });
        File.close();
        Check(File.good(),"WALK write");
        return Reach;
    }
};

struct Audit
{
    int Windows=0,Foot=-1;
    float Slip=0,PreviousYaw=0;
    Vec Last{},Previous{};
    float FloorMm=0,Low=2000,High=-2000,SpanCm=0;
    double AbsoluteMm=0;
    int BeyondFive=0;
    double Path=0;
    void Test(const Actor& A,const Model& Rig,bool Utug,float Dt)
    {
        const auto Here=A.At.Origin();
        if (Dt>0) Path+=std::sqrt((Here+Previous*(-1)).Size2())*.01;
        Previous=Here;
        float Lid;
        const auto M=A.Sample(Rig,Utug,Lid);
        // Самая низкая видимая точка обеих подошв относительно плоскости
        // капсулы. Диагностика не сдвигает актёра и не выравнивает обувь.
        FloorMm=2000.f;
        for (const auto& V:Rig.Parts[Body].Rest)
            FloorMm=std::min(FloorMm,Bone(M.data(),V).Point(V.P).Y*1000.f);
        Low=std::min(Low,FloorMm);
        High=std::max(High,FloorMm);
        AbsoluteMm+=std::abs(FloorMm);
        if (std::abs(FloorMm)>5.f) ++BeyondFive;
        SpanCm=0;
        int Now=-1;
        for (int Side=0;Side<2;++Side)
        {
            const float X=Side ? -.095f : .095f;
            const int Joint=13+4*Side;
            const Vec Hip=Read(M,Joint).Point({X,.94f,0});
            const Vec Knee=Read(M,Joint+1).Point({X,.50f,0});
            const Vec Boot=Read(M,Joint+2).Point({X,.08f,0});
            SpanCm+=(Side ? 100.f : -100.f)*Boot.Z;
            Check(std::abs(std::sqrt((Hip+Knee*(-1)).Size2())-.44f)<.00002f &&
                  std::abs(std::sqrt((Knee+Boot*(-1)).Size2())-.42f)<.00002f,"leg length");
            // Фаза устойчивой опоры из Tests/Gait.cpp. Считаем также сдвиг
            // стопы в координатах трассы, только на прямых без смены темпа.
            const float Start=(A.Run==1 ? .08f : .22f)+.5f*Side;
            // Трасса записана до 0,01 мм. После дифференцирования даже
            // 2 м/с дают вес порядка 0,99995. Включаем также эти отсчёты.
            if (A.Move<.995f || (A.Run!=0 && A.Run!=1) || A.Phase<Start || A.Phase>Start+.08f) continue;
            Now=Side;
            const Vec Point=A.At.Rotate(Boot.UE(100))+Here;
            if (Now==Foot && std::abs(PreviousYaw-A.At.Yaw)<.1f)
            {
                ++Windows;
                const Vec Delta=Point+Last*(-1);
                Slip=std::max(Slip,10*std::hypot(Delta.X,Delta.Y));
            }
            Last=Point;
        }
        PreviousYaw=A.At.Yaw;
        Foot=Now;
    }
};

void Export(const Actor (&Group)[2],const Model (&Cast)[2],const fs::path& Out,
            const std::string& Tag,std::ostream& Detail,const Row& R)
{
    const auto Delta=Group[1].At.Origin()+Group[0].At.Origin()*(-1);
    const float Gap=std::sqrt(Delta.Size2());
    float Free=Gap;
    for (int I=0;I<2;++I)
    {
        const auto& A=Group[I];
        Free-=A.Write(Out/(Tag+(I ? "-utug.bin":"-hero.bin")),Cast[I],I!=0,Delta.Unit()*(I ? -1 : 1));
        const auto& P=A.At;
        Detail<<Tag<<','<<R.Time<<','<<R.Lead<<','<<I<<','<<P.X<<','<<P.Y<<','<<P.Yaw<<','
              <<P.Speed<<','<<A.Phase<<','<<A.Move<<','<<A.Run<<','<<A.Metres<<'\n';
    }
    std::cout<<Tag<<" t="<<R.Time<<" s, lead "<<R.Lead<<", distance "<<Gap*.01f
             <<" m, mesh gap along centres "<<Free<<" cm\n";
    Check(Free>0,"overlapping mesh projections");
}

int Run(int Argc,char** Argv)
{
    if (Argc!=6 && Argc!=7) return 2;
    const fs::path Data=Argv[1],Out=Argv[3],Witness=Argc==7 ? Argv[6] : Argv[1];
    const auto Rows=ReadTrack(Argv[2]);
    const double Times[]={std::stod(Argv[4]),std::stod(Argv[5])};
    Check(Times[0]>0 && Times[1]>Times[0] && Times[1]<=Rows.back().Time,"comparison times");
    Model Cast[2];
    Library G;
    Load(G,Data/"runtime/hero.gait");
    Load(Cast[0],Data/"runtime/hero.rig");
    Load(Cast[1],Witness/"runtime/utug.rig");
    Check(!PosadkaUtug::IsWitness(Cast[0]) && PosadkaUtug::IsWitness(Cast[1]) &&
          PosadkaPortrait::Fit(Cast[0]) && PosadkaScalp::Fit(Cast[0]),"role or rig");
    fs::create_directories(Out);
    std::ofstream Detail(Out/"FollowPose.csv"),Trace(Out/"Footfall.csv");
    Detail<<"tag,time,lead,actor,x,y,yaw,mps,phase,move,run,metres\n"<<std::setprecision(10);
    Trace<<"time,lead,tsarev_phase,utug_phase,tsarev_m,utug_m,tsarev_low_before_mm,utug_low_before_mm,tsarev_low_after_mm,utug_low_after_mm,tsarev_span_cm,utug_span_cm\n"<<std::setprecision(10);
    Actor Live[2],Still[2];
    Audit Base[2],QA[2];
    int Shot=0;
    for (size_t K=0;K<Rows.size();++K)
    {
        const auto& R=Rows[K];
        const float Dt=K ? float(R.Time-Rows[K-1].Time) : 0;
        if (!K || R.Lead!=Rows[K-1].Lead)
        {
            for (int J=0;J<2;++J)
            {
                Still[J]=Live[J];
                Still[J].At=R.Both[J];
                Still[J].At.Speed=0;
            }
        }
        for (int I=0;I<2;++I)
        {
            const auto* Target=I==R.Lead ? nullptr : &R.Both[R.Lead];
            Live[I].Tick(G,Cast[I],Dt,R.Both[I],Target,I!=0);
            // Отдельный контроль на полном движущемся маршруте. Отличие
            // только в коррекции опоры, без остановки ведомого как в левой панели.
            Actor Raw=Live[I];
            Raw.Grounding=false;
            Base[I].Test(Raw,Cast[I],I!=0,Dt);
            QA[I].Test(Live[I],Cast[I],I!=0,Dt);
            if (!Target) Still[I]=Live[I];
            else Still[I].Tick(G,Cast[I],Dt,Still[I].At,Target,I!=0);
            Still[I].Grounding=false;
        }
        Trace<<R.Time<<','<<R.Lead<<','<<Live[0].Phase<<','<<Live[1].Phase<<','
             <<Live[0].Metres<<','<<Live[1].Metres<<','<<Base[0].FloorMm<<','<<Base[1].FloorMm<<','
             <<QA[0].FloorMm<<','<<QA[1].FloorMm<<','
             <<QA[0].SpanCm<<','<<QA[1].SpanCm<<'\n';
        if (Shot>=2 || R.Time+1.e-6<Times[Shot]) continue;
        Check(R.Lead==Shot && Live[1-Shot].Move>.2f,"expected moving partner and opposite leaders");
        const float Offset=std::abs(Live[0].Phase-Live[1].Phase);
        Check(std::min(Offset,1.f-Offset)>.1f,"expected distinct gait phases");
        const std::string Key=Shot ? "utug":"tsarev";
        Export(Still,Cast,Out,Key+"-before",Detail,R);
        Export(Live,Cast,Out,Key+"-after",Detail,R);
        ++Shot;
    }
    for (int I=0;I<2;++I)
    {
        Check(std::abs(QA[I].Path-Live[I].Metres)<.005,"route does not match integrated speed");
        std::cout<<(I ? "utug":"tsarev")<<" route "<<QA[I].Path<<" m, integrated speed "
                 <<Live[I].Metres<<" m, cycles "<<Live[I].Cycles<<", straight midstance pairs "
                 <<QA[I].Windows<<", peak ankle XY delta "<<QA[I].Slip<<" mm\n";
        for (const auto* A:{&Base[I],&QA[I]})
        {
            std::cout<<(A==&Base[I] ? "base":"aligned")<<" lowest shoe vertex "<<A->Low<<".."
                     <<A->High<<" mm, mean absolute "<<A->AbsoluteMm/Rows.size()<<" mm, >5 mm "
                     <<A->BeyondFive<<"/"<<Rows.size()<<'\n';
        }
        Check(QA[I].AbsoluteMm<Base[I].AbsoluteMm && QA[I].Low>-.1f && QA[I].High<.1f,
              "walking support drift");
        Check(QA[I].Windows>0 && QA[I].Slip<1.f,"midstance ankle slip");
    }
    Check(Shot==2 && Detail.flush() && Trace.flush(),"incomplete trace");
    return 0;
}
}

int main(int Argc,char** Argv)
{
    try { return Run(Argc,Argv); }
    catch (const std::exception& E) { std::cerr<<E.what()<<'\n'; return 1; }
}
