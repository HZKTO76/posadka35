// Flora [runtime/flora.bin [--json X Y [X2 Y2 ...] output.json]]. X,Y — метры UE.
#include "../Source/Posadka35/PosadkaFlora.h"
#include <filesystem>
#include <set>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace PosadkaFlora;
using Bytes=std::vector<std::uint8_t>;
static constexpr int Stride=4+256*6;

static void Check(bool Ok,const char* Message)
{
    if (!Ok) throw std::runtime_error(Message);
}

static void Put16(Bytes& Data,int Offset,int Value)
{
    Data[Offset]=std::uint8_t(Value);
    Data[Offset+1]=std::uint8_t(std::uint16_t(Value)>>8);
}

static void Synthetic()
{
    Field F;
    Bytes D={'P','3','5','F',1,0,0,0,3,0,0,0};
    D.resize(12+3*Stride);
    D[16+4]=1;
    Put16(D,12+Stride,-2);
    Put16(D,14+Stride,3);
    const int Cell=16+Stride+6*(4*16+1);
    D[Cell]=255;
    D[Cell+1]=128;
    Put16(D,Cell+2,-1234);
    D[Cell+4]=255;
    Put16(D,12+2*Stride,1); // пустой участок
    Check(F.Load(D.data(),D.size()) && F.Count()==3,"decode");
    Check(F.Find(-2,3)==1 && F.Find(0,0)==0 && F.Find(1,0)==2 &&
          F.Find(3,-2)==-1 && F.Find(65536,0)==-1 && F.Find(0,-65536)==-1,"block lookup");
    Check(F.Emit(-1).empty() && F.Emit(2).empty() && F.Emit(3).empty(),"invalid block id");
    const auto A=F.Emit(0).at(0), B=F.Emit(1).at(0);
    Check(B.X==-31+255./256 && B.Y==52.5 && std::abs(B.Z+1.234)<1e-12,"signed position");
    Check(B.Height==1.3 && A.Height==.4 && A.Type==1 && B.Type==2,"scale / variant");
    // Контрольные значения hs(-1,0,5) и hs(-1,0,6) из js/flora.js.
    Check(std::abs(A.Width-(.75+.45*.3175666232127696))<1e-12 &&
          std::abs(A.Yaw+2*std::numbers::pi*.5896741363685578)<1e-12,"hash mismatch");
    Check(F.Visible(0,0)==std::vector<int>({0,1}) && F.Visible(-16,48)==std::vector<int>({1,0}),"nearest first");
    Check(F.Visible(1.e99,0).empty() && F.Visible(0,std::numeric_limits<double>::quiet_NaN()).empty(),"camera range");
    for (int Offset : {0,4,8,16+5,12+2*Stride})
    {
        Bytes Bad=D;
        Bad[Offset]^=1; // сигнатура, версия, число, неизвестный тип, повтор координат
        Check(!F.Load(Bad.data(),Bad.size()),"invalid data accepted");
    }
    Check(!F.Load(nullptr,0) && !F.Load(D.data(),11) && !F.Load(D.data(),D.size()-1),"truncated data");
    D.push_back(0);
    Check(!F.Load(D.data(),D.size()) && F.Count()==3 && F.Emit(1).at(0).Yaw==B.Yaw,"atomic reload");
    D.resize(12+Stride);
    D[8]=1;
    for (int Type : {0,3,4,5})
    {
        D[16+5]=std::uint8_t(Type);
        const int Radius=Type==5 ? 30 : Type==4 ? 100 : 55;
        Check(F.Load(D.data(),D.size()) && F.Find(-2,3)==-1 && CullRadius(Type)==Radius,"radii");
        Check(F.Visible(-Radius-8.,8).size()==1 && F.Visible(-Radius-8.1,8).empty(),"margin");
    }
    // Полная сетка вокруг границы. После движения на 6 м ни один видимый куст
    // не должен пропасть до очередного обновления окна.
    D[8]=225;
    D.resize(12+225*Stride);
    for (int K=0;K<225;++K)
    {
        const int Offset=12+K*Stride;
        Put16(D,Offset,K%15-7);
        Put16(D,Offset+2,K/15-7);
        D[Offset+8]=128;
        D[Offset+9]=4;
    }
    Check(F.Load(D.data(),D.size()),"grid");
    const auto Ids=F.Visible(-.01,-.01);
    Check(Ids.size()<=Field::MaxVisible && Ids==F.Visible(-.01,-.01),"deterministic grid");
    for (int K=0;K<225;++K)
    {
        const auto P=F.Emit(K).at(0);
        if (std::hypot(P.X-5.99,P.Y+.01)<=100)
            Check(std::find(Ids.begin(),Ids.end(),K)!=Ids.end(),"missing plant after moving camera");
    }
}

static Field Read(const char* Path,bool KeepStream=false,bool KeepSquare=false)
{
    std::ifstream In(Path,std::ios::binary|std::ios::ate);
    const std::streamoff Size=In.tellg();
    Check(Size>0,"missing or empty input");
    In.seekg(0);
    Bytes Data(static_cast<std::size_t>(Size));
    Field F;
    Check(In.read(reinterpret_cast<char*>(Data.data()),Size) && F.Load(Data.data(),Data.size(),{},KeepStream,KeepSquare),"invalid P35F file");
    return F;
}

static void Verify(const Field& F)
{
    std::array<int,6> Counts{};
    for (int Id=0;Id<F.Count();++Id)
    {
        int Last=-1;
        for (const auto& P : F.Emit(Id))
        {
            const int I=int(std::floor(P.X/16)),J=int(std::floor(P.Y/16));
            const int Cell=int(std::floor(P.X))-16*I+16*(int(std::floor(P.Y))-16*J);
            Check(F.Find(I,J)==Id && Cell>Last,"plant outside block or duplicate cell");
            Check(P.Width>=.75 && P.Width<=1.2 && P.Height>=.4 && P.Height<=1.3 &&
                  P.Yaw<=0 && P.Yaw>=-2*std::numbers::pi && P.Type>=0 && P.Type<6,"invalid transform");
            ++Counts[P.Type];
            Last=Cell;
        }
    }
    Check(*std::max_element(Counts.begin(),Counts.end())>0,"no vegetation");
    std::cout<<"blocks="<<F.Count()<<" types";
    for (int N : Counts) std::cout<<' '<<N;
    std::cout<<'\n';
}

static double Coordinate(const std::string& Text)
{
    std::size_t End=0;
    const double Value=std::stod(Text,&End);
    Check(End==Text.size() && std::isfinite(Value),"invalid coordinate");
    return Value;
}

// Все камеры повтора получают одни и те же растения. Записываем пересекающиеся
// блоки только один раз, иначе в месте перекрытия появятся двойные тени.
using Camera=std::array<double,2>;
static void Export(const Field& F,const std::vector<Camera>& Views,const char* Path,bool KeepPitch,bool KeepWalk)
{
    std::ofstream Out(Path);
    Out<<std::setprecision(15)<<'[';
    std::set<int> Ids;
    for (const auto& [X,Y]:Views)
    {
        const auto Nearby=F.Visible(X,Y);
        Ids.insert(Nearby.begin(),Nearby.end());
    }
    int N=0;
    for (int Id : Ids)
    {
        for (const auto& P : F.Emit(Id,KeepPitch,KeepWalk))
        {
            if (std::none_of(Views.begin(),Views.end(),[&](const Camera& Eye){
                return std::hypot(P.X-Eye[0],P.Y-Eye[1])<=CullRadius(P.Type);
            })) continue;
            if (N++) Out<<",\n";
            Out<<'['<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.Yaw<<','<<P.Width<<','<<P.Height<<','<<P.Type<<']';
        }
    }
    Out<<"]\n";
    Out.close();
    Check(Out.good(),"cannot write JSON");
    std::cout<<"nearby blocks="<<Ids.size()<<" visible="<<N<<'\n';
}

int main(int argc,char** argv)
try
{
    Check(argc==1 || argc==2 || (argc>=6 && argc%2==0 && (std::string(argv[2])=="--json" ||
          std::string(argv[2])=="--before-pitch" || std::string(argv[2])=="--before-walk" ||
          std::string(argv[2])=="--before-stream" || std::string(argv[2])=="--before-square")),
          "usage: Flora [flora.bin [--json|--before-pitch|--before-walk|--before-stream|--before-square X Y [X2 Y2 ...] output.json]]");
    Synthetic();
    if (argc==2) Verify(Read(argv[1]));
    if (argc>=6)
    {
        const auto* Out=argv[argc-1];
        Check(!std::filesystem::exists(Out) || !std::filesystem::equivalent(argv[1],Out),"output is input");
        std::vector<Camera> Views;
        for (int I=3;I<argc-1;I+=2) Views.push_back({Coordinate(argv[I]),Coordinate(argv[I+1])});
        const std::string Stage=argv[2];
        const bool KeepStream=Stage!="--json" && Stage!="--before-square";
        Export(Read(argv[1],KeepStream,Stage!="--json"),Views,Out,Stage=="--before-pitch",
               Stage=="--before-walk" || Stage=="--before-pitch");
    }
    std::cout<<"flora OK\n";
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
