// Не пересчитываем позу. Сразу после Turn.Read сохраняем фактические
// позиции с выхода компонента и нормали, переданные в секцию P35H.
if (const char* Path=std::getenv("P35_CURB_MESH");Path && Partner && Hz==120)
{
    const int Step=I-Frames+1;
    if (Step>=10 && Step<=16)
    {
        std::ofstream Out(Path,std::ios::binary|(Step==10 ? std::ios::trunc:std::ios::app));
        const auto& Index=S.Avatar->Parts[PosadkaRig::Body].Index;
        if (Step==10)
        {
            std::vector<int> Id(Rest.size(),-1);
            int Count=0;
            for (size_t J=0;J<Rest.size();++J) if (Rest[J].P.Y<=.35f) Id[J]=Count++;
            assert(Count>0 && Count<65536);
            std::vector<uint16_t> Tri;
            for (size_t J=0;J<Index.size();J+=3)
            {
                if (Id[Index[J]]<0 || Id[Index[J+1]]<0 || Id[Index[J+2]]<0) continue;
                for (int K=0;K<3;++K) Tri.push_back(uint16_t(Id[Index[J+K]]));
            }
            const uint32_t Header[]={uint32_t(Count),uint32_t(Tri.size())};
            Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
            Out.write(reinterpret_cast<const char*>(Tri.data()),Tri.size()*sizeof(uint16_t));
        }
        for (size_t J=0;J<Rest.size();++J)
        {
            if (Rest[J].P.Y>.35f) continue;
            const auto P=Actor.Transform.TransformPosition(Points[J]);
            const auto N=Actor.Transform.TransformPosition(S.Dynamic[0].N[J])-Actor.Transform.Location;
            const float Position[]={float(P.X-344.),float(P.Z-80.),float(P.Y+209.)};
            const auto Pack=[](double A){return int8_t(std::lround(127.*std::clamp(A,-1.,1.)));};
            const int8_t Info[]={Pack(N.X),Pack(N.Z),Pack(N.Y),int8_t(Rest[J].P.Y<=.125f)};
            Out.write(reinterpret_cast<const char*>(Position),sizeof(Position));
            Out.write(reinterpret_cast<const char*>(Info),sizeof(Info));
        }
        Out.close();
        assert(Out.good());
    }
}
