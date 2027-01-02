// Те же прогоны и измерения, что в PivotPaths. Две последовательности
// по 31 и 121 позе. Положение задано в метрах от начала поворота.
#define P35_PIVOT_PATHS_LIBRARY
#include "PivotPaths.cpp"

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    for (bool Friend:{false,true})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+int(Friend)])/"runtime"/(Friend ? "utug.rig":"hero.rig"));
        std::vector<const Vertex*> Mesh;
        for (const auto& V:M.Parts[Body].Rest) if (V.P.Y<=.125f) Mesh.push_back(&V);
        const int Hz=Friend ? 120:30;
        Trial Path;
        Totals Full;
        Path.Run(M,G,Mesh,Hz,Friend ? -90:-45,Friend,Friend ? .85f:.60f,Full,true);
        assert(int(Path.Steps.size())==Hz+1);
        const auto& Start=Path.Steps.front();
        // Измеряем отдельно каждый такт на тех же матрицах. Для разности
        // скоростей нужны два полных интервала после нулевого такта.
        Trial Probe;
        Probe.Previous=Start.Pose;
        Probe.Last=Start.At;
        for (int I=0;I<=Hz;++I)
        {
            const auto& P=Path.Steps[I];
            Totals Now;
            Probe.R=P.At;
            if (I) Probe.Measure(Mesh,P.Pose,Hz,Now,true);
            const float Info[]={float((P.At.X-Start.At.X)*.01),float((P.At.Y-Start.At.Y)*.01),
                float(P.At.Yaw),P.Phase,Now.Knee,I>1 ? Now.DeltaVelocity:0.f};
            if (std::fwrite(Info,sizeof(Info),1,stdout)!=1 ||
                std::fwrite(P.Pose.data(),sizeof(float),P.Pose.size(),stdout)!=P.Pose.size()) return 1;
        }
    }
    return 0;
}
