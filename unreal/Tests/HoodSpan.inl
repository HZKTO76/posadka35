// A glancing strike followed by prescribed travel along a stationary post.
// Replay each sample from the same initial state so Refresh never feeds back.
namespace SlidingTrial
{
int Span(const fs::path& Src,const fs::path& Out)
{
    const auto Mesh=DebrisFixture::Mesh(Src/"torp_1.p35");
    Surface Road;
    Road.Samples=PosadkaPanels::SampleSkin(Mesh);
    struct Placement { int Angle,Offset; };
    constexpr Placement Cases[]={{85,71},{87,99},{87,100}};
    std::cout<<"angle_deg,post_cm,width_cm,side,mode,hz,tick,time_ms,along_cm,"
               "initial_inside,initial_gap_mm,control_27,control_36,pitch_27,pitch_36,mask_27,mask_36,"
               "hit,queries,hits,peak_queries,inside,gap_mm,pitch,mask,fold_36_mm";
    if constexpr (CountsSpans<World>) std::cout<<",span_boxes,low_boxes,separate_boxes";
    std::cout<<'\n'<<std::setprecision(17);
    for (const auto [Angle,Offset]:Cases) for (int Width:{4,6}) for (int Side:{1,-1})
    {
        const Ridge Post{double(Angle),double(Offset),double(Width),110.};
        const auto Trial=[&](std::string_view Mode){return Run(Road,Mesh,Src,{},Side,0,Mode,Post);};
        const auto Low=Trial("low"),Other=Trial("nearby"),Strike=Trial("post");
        if (Low.Inside || Other.Inside || !Strike.Inside || !(Strike.Gap<0.) ||
            Other.Angle!=Low.Angle || Other.FinalAngle!=Low.FinalAngle ||
            Other.Mask!=Low.Mask || Other.FinalMask!=Low.FinalMask)
            throw std::runtime_error("invalid overlap or unrelated post impulse");
        for (const auto* R:{&Strike,&Other})
        {
            if (R->Tyres!=Low.Tyres || R->Air!=Low.Air || R->Frame.size()!=Low.Frame.size())
                throw std::runtime_error("tyres or chassis changed");
            for (std::size_t I=0;I<Low.Frame.size();++I)
                if ((R->Frame[I]-Low.Frame[I]).Squared()!=0.) throw std::runtime_error("frame impulse");
        }
        if (std::max({Strike.Boxes,Low.Boxes,Other.Boxes})>1)
            throw std::runtime_error("multiple span queries");
        const bool Hit=std::abs(Strike.Angle-Low.Angle)>.0001 || std::abs(Strike.FinalAngle-Low.FinalAngle)>.0001 ||
                       Strike.Mask!=Low.Mask || Strike.FinalMask!=Low.FinalMask;
        const auto Clear=Drive(Road,Mesh,Src,Side,0,Post,"clear",120,{});
        for (std::string_view Mode:{"slow","back"})
        {
            const auto Path=Out.empty() ? fs::path{} :
                Out/(std::to_string(Angle)+"-"+std::to_string(Offset)+"-"+std::to_string(Width))/
                (std::string(Mode)+"-"+std::to_string(Side));
            for (int Tick=1;Tick<=12;++Tick)
            {
                Readout Reference;
                for (int Hz:{120,60,30})
                {
                    if ((Tick*Hz)%120) continue;
                    const auto R=Drive(Road,Mesh,Src,Side,0,Post,Mode,Hz,Hz==120 ? Path:fs::path{},Tick,true);
                    if (!std::isfinite(R.Gap) || !std::isfinite(R.Deg) || (!Hit && R.Queries))
                        throw std::runtime_error("invalid post response");
                    if (Hz==120) Reference=R;
                    else if (Compare(Reference,R)!=0. || R.Queries!=Reference.Queries ||
                             R.Hits!=Reference.Hits || R.Peak!=Reference.Peak ||
                             R.Gap!=Reference.Gap || R.Inside!=Reference.Inside)
                        throw std::runtime_error("different motion at shared time");
                    const double Along=Side*(Mode=="slow" ? 80.:-80.)*Tick/120.;
                    std::cout<<Angle<<','<<-Side*Offset<<','<<Width<<','<<Side<<','<<Mode<<','<<Hz<<','<<Tick
                             <<','<<1000.*Tick/120.<<','<<Along<<','<<Strike.Inside<<','<<Strike.Gap
                             <<','<<Low.Angle<<','<<Low.FinalAngle<<','<<Strike.Angle<<','<<Strike.FinalAngle
                             <<','<<Strike.Mask<<','<<Strike.FinalMask<<','<<Hit<<','<<R.Queries<<','<<R.Hits
                             <<','<<R.Peak<<','<<R.Inside<<',';
                    if (R.Gap<1.e5) std::cout<<R.Gap;
                    std::cout<<','<<R.Deg<<','<<R.Mask<<',';
                    if (Tick==12)
                    {
                        const double Fold=Compare(Clear,R);
                        if (!std::isfinite(Fold) || Fold>220.001 || (!Hit && Fold))
                            throw std::runtime_error("invalid sustained load");
                        std::cout<<Fold;
                    }
                    if constexpr (CountsSpans<World>) std::cout<<','<<Strike.Boxes<<','<<Low.Boxes<<','<<Other.Boxes;
                    std::cout<<std::endl;
                }
            }
        }
    }
    return std::cout.flush() ? 0:1;
}
}
