// Canopy and supports, baked in isolation after the door. C++20, no Unreal headers.
#include "P35Awning.h"
#include "TownVerify.h"
using namespace StadiumTests;

int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Before(Argv[1]),After(Argv[2]);
    Check(fs::weakly_canonical(Before)!=fs::weakly_canonical(After));
    constexpr auto FileName="city_39.p35";
    const auto City=Load(Before/FileName),Detail=Load(Before/"detail_39.p35");
    Mesh S,D;
    Check(!Parse(City,S) && !Parse(Detail,D));
    const auto Original=S;
    std::vector<Platform::Part> T(S.size());
    Check(!Awning::Prepare("detail_39",Original,3,S[3],T[3]));
    auto Bad=S;
    Bad[14].NumVertices--;
    Check(!Awning::Prepare("city_39",Bad,2,Bad[2],T[2]));
    Bad=S;
    Bad[3].Indices=nullptr;
    Check(!Awning::Prepare("city_39",Original,3,Bad[3],T[3]));
    Platform::Part Moved;
    Forecourt::Copy(S[3],Moved);
    Moved.V[3714].Position[2]+=2;
    Bad[3]=Moved.View(66);
    Check(!Awning::Prepare("city_39",Original,3,Bad[3],T[3]));
    for(unsigned J=0;J<S.size();++J)
    {
        Check(Awning::Prepare("city_39",Original,J,S[J],T[J]));
        if(J==2 || J==3)
            Check(!Awning::Prepare("city_39",Original,J,S[J],T[J]));
    }
    unsigned Faces=0;
    for(unsigned J=0;J<S.size();++J)
    {
        Inspect(Original[J],S[J],J==2 ? 752 : J==3 ? 3714 : 0,J==2 ? 24 : J==3 ? 48 : 0);
        Faces+=S[J].NumIndices/3;
    }
    std::cout<<"city_39 total "<<Faces<<" faces"<<std::endl;
    if(Argc==3)
    {
        Save(After/FileName,S);
        Save(After/"detail_39.p35",D);
    }
    const auto Result=Load(After/FileName);
    Mesh Compare;
    Check(!Parse(Result,Compare) && Compare.size()==S.size());
    for(unsigned J=0;J<S.size();++J) Inspect(Compare[J],S[J],0,0);
    Check(Detail==Load(After/"detail_39.p35"));
}
