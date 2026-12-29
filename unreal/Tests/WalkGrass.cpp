// Replay all P35F blocks, comparing the walked and previous pitch stages.
#include "PosadkaFlora.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

namespace
{
bool Same(const PosadkaFlora::Plant& A,const PosadkaFlora::Plant& B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Yaw==B.Yaw && A.Width==B.Width &&
           A.Height==B.Height && A.Type==B.Type;
}
}

int main(int Argc,char** Argv)
{
    using PosadkaWalk::Inside;
    static_assert(Inside(-20.,-679.) && Inside(-130.,-686.) && !Inside(0.,0.));
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    if(Argc!=2 || Inside(Bad,-681.) || Inside(-51.,Bad)) return 1;
    const double R=std::hypot(110.,7.);
    for(double D:{-1.,1.})
        for(double K:{1.199,1.201})
            if(Inside(-75.+D*K*7./R,-682.5-D*K*110./R)!=(K<1.2) ||
               Inside(-75.+D*(R*.5+K-1.2)*110./R,-682.5+D*(R*.5+K-1.2)*7./R)!=(K<1.2)) return 2;
    std::ifstream File(Argv[1],std::ios::binary|std::ios::ate);
    const std::streamoff Bytes=File.tellg();
    if(Bytes<=0) return 3;
    std::vector<std::uint8_t> Data(static_cast<std::size_t>(Bytes));
    File.seekg(0);
    PosadkaFlora::Field Field;
    if(!File.read(reinterpret_cast<char*>(Data.data()),Bytes) || !Field.Load(Data.data(),Data.size(),{},false,true)) return 4;
    std::array<int,6> Removed{};
    std::size_t Original=0,Total=0;
    std::cout<<std::setprecision(17);
    for(int Id=0;Id<Field.Count();++Id)
    {
        const auto Before=Field.Emit(Id,false,true);
        const auto After=Field.Emit(Id);
        Original+=Before.size();
        Total+=After.size();
        std::size_t K=0;
        for(const auto& P:Before)
        {
            const bool Keep=K<After.size() && Same(P,After[K]);
            if(Keep) ++K;
            else ++Removed.at(P.Type);
            // Also audit unmodified cells around all four edges.
            if(P.X>=-135. && P.X<=-15. && P.Y>=-692. && P.Y<=-673.)
                std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' '<<P.Yaw<<' '<<P.Width<<' '<<P.Height<<' '
                         <<P.Type<<' '<<Keep<<'\n';
            else if(!Keep) return 5;
        }
        if(K!=After.size()) return 6;
    }
    std::cerr<<"P35F blocks "<<Field.Count()<<", plants "<<Original<<" to "<<Total<<'\n';
    return std::cout && Original==Total+113 && Removed==std::array<int,6>{25,28,21,36,3,0} ? 0 : 7;
}
