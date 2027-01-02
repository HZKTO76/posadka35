// №41–46. Ключ выбирается по фазе и варианту сцены. Тексты и роли берём
// из самой сцены на границах реплик, а не из локализованных титров.
#pragma once
#include "PosadkaDuetRun.h"
#include "PosadkaLetterRun.h"
#include "PosadkaWallRun.h"
#include "PosadkaLatchRun.h"
#include "PosadkaSpareRun.h"
#include "PosadkaSidingRun.h"
#include <initializer_list>
#include <vector>

namespace PosadkaChapterCues
{
struct Cue
{
    const char* Key;
    const char* Speaker;
    const char* Text;
    int Chapter; // папка исходного дубля, в том числе при повторах №43
    int StartMs; // от начала текущего звукового события
    int LimitMs; // допустимая длина записи вместе с паузами
};

namespace Detail
{
template<class Take>
inline const char* Actor(const Take& V)
{
    const auto Role=V.Speaker();
    using Voice=decltype(V.Speaker());
    if (Role==Voice::Utug) return "Utug";
    if (Role==Voice::Tsarev) return "Tsarev";
    if constexpr (requires { Voice::Mother; }) if (Role==Voice::Mother) return "Mama";
    if constexpr (requires { Voice::Expert; }) if (Role==Voice::Expert) return "Halifax";
    if constexpr (requires { Voice::Cashier; }) if (Role==Voice::Cashier) return "Cashier";
    if constexpr (requires { Voice::Viper; }) if (Role==Voice::Viper) return "Viper";
    if constexpr (requires { Voice::Dyusha; }) if (Role==Voice::Dyusha) return "Dyusha";
    if constexpr (requires { Voice::Neighbour; }) if (Role==Voice::Neighbour) return "Neighbour";
    return nullptr;
}

// У переезда нет перечисления Voice. Для выбора голоса используем фазу
// и номер реплики, чтобы смена надписи в HUD не меняла озвучку.
inline const char* Actor(const PosadkaSiding::Take& V)
{
    using P=PosadkaSiding::Phase;
    const int I=V.Part();
    switch (V.Now)
    {
    case P::Call:return !I ? "Utug":I==1 ? "Dyusha":"Tsarev";
    case P::Hold:return I ? "Utug":"Dyusha";
    case P::Preview:case P::Play:return !I ? "Viper":V.Muted() ? nullptr:"Dyusha";
    case P::Answer:return I!=1 ? "Dyusha":V.Pick==3 ? "Utug":"Tsarev";
    default:return nullptr;
    }
}

template<class Take>
inline std::vector<Cue> Sequence(Take V,int Chapter,int LimitMs,std::initializer_list<const char*> Keys,
                                 int OffsetMs=0)
{
    std::vector<Cue> Out;
    Out.reserve(Keys.size());
    int StartMs=0;
    for (const auto* Key:Keys)
    {
        V.T=(StartMs+OffsetMs)*.001;
        const auto* Role=Actor(V);
        if (Role && Key) Out.push_back({Key,Role,V.Line(),Chapter,StartMs,LimitMs});
        StartMs+=LimitMs==1500 ? 1600:2000;
    }
    return Out;
}
}

inline std::vector<Cue> Lines(const PosadkaDuet::Take& V)
{
    using P=PosadkaDuet::Phase;
    using E=PosadkaDuet::Event;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Arrival:return Sequence(V,41,3100,{V.Partner ? "m41_first_beat":"m41_first_rap"});
    case P::Brief:
        switch (V.Ending())
        {
        case E::Deal:return Sequence(V,41,3100,{V.Partner ? "m41_close_door_tsarev":"m41_close_door_utug"});
        case E::Read:return Sequence(V,41,3100,{V.Partner ? "m41_read_tsarev":"m41_read_utug"});
        case E::Refund:return Sequence(V,41,3100,{V.Partner ? "m41_slip_tsarev":"m41_slip_utug"});
        default:return Sequence(V,41,3100,{V.Partner ? "m41_clicks":"m41_mashup"});
        }
    case P::Miss:return Sequence(V,41,PosadkaChapters::RetryLine::LimitMs,{V.Partner ? "m41_retry_tsarev":"m41_retry_utug"});
    case P::Play:
        switch (V.Ending())
        {
        case E::Deal:return Sequence(V,41,1500,{"m41_demand","m41_erase","m41_promise","m41_paid"});
        case E::Remix:return Sequence(V,41,1900,{"m41_objects","m41_recorded","m41_third_take","m41_returned"});
        case E::Read:return Sequence(V,41,1900,{"m41_discs","m41_wait","m41_pension","m41_transfers"});
        case E::Refund:return Sequence(V,41,1900,{"m41_second_receipt","m41_card",
            V.Masked ? "m41_anonymous":"m41_floor","m41_refund"});
        case E::Receipts:return Sequence(V,41,1900,{V.Mark ? "m41_act":V.Chime ? "m41_creak":"m41_copies",
            "m41_recorded",V.Chime && !V.Mark ? "m41_sync":"m41_number","m41_everyone"});
        default:return {};
        }
    case P::Call:return Sequence(V,41,3100,{V.Private() ? "m41_phone_private":"m41_phone_stage"});
    case P::Close:return Sequence(V,41,3100,{V.Edit==1 ? "m41_home":"m41_ask_home"});
    default:return {};
    }
}

inline std::vector<Cue> Lines(const PosadkaMothersYard::Take& V)
{
    using P=PosadkaMothersYard::Phase;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Arrival:return Sequence(V,42,1900,{V.Joint ? "m42_brought":"m42_horn",V.Foyer ? "m42_tea":"m42_heard"});
    case P::Miss:return Sequence(V,42,PosadkaChapters::RetryLine::LimitMs,{"m42_retry"});
    case P::Open:return Sequence(V,42,1500,{"m42_snare","m42_private"});
    case P::Ask:return Sequence(V,42,3500,{"m42_ask"});
    case P::Talk:
        if (V.Pick==1) return Sequence(V,42,1900,{"m42_truth","m42_knew","m42_shame"});
        if (V.Pick==2) return Sequence(V,42,1900,{"m42_shift","m42_stamp","m42_why"});
        return Sequence(V,42,1900,{"m42_address","m42_letter_gate","m42_letter_fix","m42_kept"});
    case P::Key:return Sequence(V,42,1900,{"m42_key",V.Fire && V.Pick==3 ? "m42_mail":"m42_gates"});
    case P::Leave:return Sequence(V,42,1500,{"m42_open",V.Pick==2 ? "m42_letters":"m42_listen"});
    default:return {};
    }
}

inline std::vector<Cue> Lines(const PosadkaWall::Take& V)
{
    using P=PosadkaWall::Phase;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Arrival:return Sequence(V,43,1900,{V.Fire && V.Read ? "m43_van":V.Truth ? "m43_pipe":"m43_shift","m43_wall"});
    case P::Miss:return Sequence(V,43,1900,{"m43_retry"});
    case P::Voices:return Sequence(V,43,1900,{"m43_protection","m43_paid","m43_recognise","m43_mother"});
    case P::Preview:return Sequence(V,43,1900,{"m43_protection",V.Pick==2 ? nullptr:"m43_paid"});
    case P::Copy:
        if (V.Pick==1) return Sequence(V,43,1900,{"m43_original","m43_ask"});
        return Sequence(V,43,1900,{"m43_edit","m43_pause"});
    case P::Walk:return Sequence(V,43,1500,{"m43_keys","m43_signal"});
    default:return {};
    }
}

inline std::vector<Cue> Lines(const PosadkaLatch::Take& V)
{
    using P=PosadkaLatch::Phase;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Arrival:return Sequence(V,44,1900,{"m44_rates","m44_shift","m44_rehearse"});
    case P::Replay:return Sequence(V,43,1900,{"m43_protection",V.Edited ? nullptr:"m43_paid"});
    case P::Miss:return Sequence(V,44,1900,{"m44_retry"});
    case P::Answer:
        if (V.Pick==1) return Sequence(V,44,1900,{"m44_ask","m44_proof","m44_surrender"});
        if (V.Pick==2) return Sequence(V,44,1900,{"m44_hands_off","m44_fight_stop","m44_stop"});
        if (V.Neighbour) return Sequence(V,44,1900,{"m44_van","m44_quiet","m44_tea"});
        return Sequence(V,44,1900,{"m44_fire","m44_silence","m44_copy"});
    case P::Tray:return Sequence(V,44,1900,{V.Pick==2 ? "m44_back":"m44_tray","m44_label"});
    case P::Exit:
        if (V.Pick==2) return Sequence(V,44,1900,{"m44_return","m44_lock"});
        if (V.Honest) return Sequence(V,44,1900,{"m44_beat","m44_ours"});
        return Sequence(V,44,1900,{"m44_regret","m44_wait"});
    default:return {};
    }
}

inline std::vector<Cue> Lines(const PosadkaSpare::Take& V)
{
    using P=PosadkaSpare::Phase;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Arrival:return Sequence(V,45,1880,{V.Jammed ? "m45_arrival_replace":"m45_arrival_shift",
        "m45_arrival_blue","m45_arrival_memory"});
    case P::Inspect:return Sequence(V,45,1880,{V.Item==1 ? "m45_inspect_blue":
        V.Item==2 ? "m45_inspect_red":"m45_inspect_coin"});
    case P::Return:return Sequence(V,45,1880,{V.Jammed ? "m45_return_replace":
        V.Share ? "m45_return_share":"m45_return_shift","m45_return_beat"});
    case P::Miss:return Sequence(V,45,1880,{"m45_miss_help"});
    case P::Listen:return Sequence(V,45,1880,{"m45_listen_two","m45_listen_title"});
    case P::Hand:
        if (V.Pick==1) return Sequence(V,45,1880,{"m45_friend_give","m45_friend_lost","m45_friend_found"});
        if (V.Pick==2) return Sequence(V,45,1880,{"m45_glove_keep","m45_glove_knock","m45_glove_promise"});
        return Sequence(V,45,1880,{"m45_crew_saturday","m45_crew_key","m45_crew_sign"});
    case P::Exit:
        if (V.Recorded()) return Sequence(V,45,1880,{"m45_exit_verse","m45_exit_crowd"});
        return Sequence(V,45,1880,{"m45_exit_recording","m45_exit_dyusha"});
    default:return {};
    }
}

inline std::vector<Cue> Lines(const PosadkaSiding::Take& V)
{
    using P=PosadkaSiding::Phase;
    using Detail::Sequence;
    switch (V.Now)
    {
    case P::Call:return Sequence(V,46,1920,{V.Trusted ? "m46_call_key":V.Shared ? "m46_call_duty":"m46_call_glove",
        V.Fight ? "m46_call_fight":"m46_call_mama","m46_call_closer"});
    case P::Hold:return Sequence(V,46,1920,{"m46_hold_train",V.Edited ? "m46_hold_edit":"m46_hold_full"});
    case P::Preview:case P::Play:
        // У Дюши своя очередь звука. При смене решения до второй секунды
        // игра прерывает первую и не запускает ответ, даже если копия полная.
        if (!V.Part()) return Sequence(V,43,1900,{"m43_protection"});
        if (V.Part()==1 && !V.Muted()) return Sequence(V,43,1900,{"m43_paid"},2000);
        return {};
    case P::Answer:
        if (V.Pick==1) return Sequence(V,46,1920,{"m46_card_voice","m46_card_erase","m46_card_anton"});
        if (V.Pick==2) return Sequence(V,46,1920,{"m46_keep_engineer","m46_keep_bpan","m46_keep_deliver"});
        return Sequence(V,46,1920,{"m46_number_memory","m46_number_recall","m46_number_witness"});
    default:return {};
    }
}
}
