#pragma once
#include <string>
namespace LunaRmlSocial {
inline std::string Fallback_party()
{
    std::string s;
    s+=R"LRSOC(<rml>
<head><title>Party</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { position: relative; width:100%; height:100%; margin:0; padding:0; font-family:"DejaVu Sans"; font-size:13px; color:#d7e2ee; }
#panel { position:absolute; border-width:1px; border-color:#b7d2ef; background-color:#202a40; overflow:hidden; }
#caption { position:absolute; left:11px; top:3px; height:30px; line-height:30px; font-size:19px; font-weight:bold; color:#f0d483; }
.line { position:absolute; background-color:#a68a55; height:1px; }
#divider { left:11px; top:35px; }
.button { position:absolute; border-width:1px; border-color:#7085a0; background-color:#34445f; color:#d7e2ee; text-align:center; font-size:12px; white-space:nowrap; overflow:hidden; }
.button.hover { background-color:#506685; color:#f0d483; border-color:#e6ba64; }
.button.pressed { background-color:#86662e; color:#fff; }
.button.primary { background-color:#e6ba64; border-color:#f0d483; color:#202a40; font-weight:bold; }
.button.primary.hover { background-color:#f0d483; color:#202a40; }
.button.danger { background-color:#51343f; border-color:#a16c68; color:#efc0b9; }
.button.danger.hover { background-color:#754a4e; border-color:#db8e78; color:#fff0dc; }
.button.disabled { background-color:#29364b; border-color:#455773; color:#8392a7; }
#close { color:#f0d483; }
.slot { position:absolute; border-width:1px; border-color:#546883; background-color:#131d30; }
.slot.filled { border-color:#a68a55; background-color:#26364c; }
.slot.hover { border-color:#f0d483; background-color:#394b67; }
#party_level { position:absolute; left:11px; top:40px; width:140px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#f0d483; }
#party_count { position:absolute; right:11px; top:40px; width:132px; height:17px; line-height:17px; color:#afbdd1; font-size:11px; text-align:right; }
#exp_track { position:absolute; left:47px; top:58px; width:205px; height:10px; background-color:#111a2b; border-width:1px; border-color:#53657d; }
#exp_fill { position:absolute; left:49px; top:60px; height:8px; width:0px; background-color:#e6ba64; }
#exp_text { position:absolute; left:47px; top:55px; width:205px; height:16px; line-height:16px; text-align:center; font-size:10px; color:#f4e2ac; }
.member { position:absolute; border-width:1px; border-color:#455773; background-color:#29364b; }
.member.leader { border-color:#9c8450; }
.member.selected { background-color:#3e493e; border-color:#e6ba64; }
.member.away { background-color:#243044; }
.member_name { position:absolute; left:6px; top:3px; width:158px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#e4e9f2; white-space:nowrap; overflow:hidden; }
.member_name.leader { color:#f0d483; }
.member_name.away { color:#a0aec0; }
.hp_track { position:absolute; left:170px; top:5px; width:97px; height:13px; border-width:1px; border-color:#4b6170; background-color:#141e2e; }
.hp_fill { position:absolute; left:172px; top:7px; height:11px; background-color:#77ab82; }
.hp_fill.low { background-color:#d67b70; }
.hp_text { position:absolute; left:165px; top:3px; width:107px; height:17px; line-height:17px; text-align:center; font-size:10px; color:#f0f3f7; }
.buff_more { position:absolute; right:4px; top:24px; width:27px; height:20px; line-height:20px; color:#a6caf0; text-align:right; font-size:10px; }
.buff_empty { position:absolute; left:6px; top:25px; width:251px; height:17px; line-height:17px; color:#94a4bc; font-size:11px; }
#empty { position:absolute; left:11px; top:77px; width:276px; line-height:45px; text-align:center; color:#a6caf0; }
#rights { position:absolute; left:11px; top:40px; width:326px; line-height:17px; height:17px; font-size:11px; color:#a6caf0; }
.section { position:absolute; left:11px; color:#f0d483; font-weight:bold; line-height:19px; height:19px; font-size:13px; }
#exp_heading { top:55px; } #loot_heading { top:150px; } #display_heading { top:243px; }
.choice { position:absolute; border-width:1px; border-color:#586e89; background-color:#2b3a51; }
.choice.checked { background-color:#37483f; border-color:#b7a061; }
.choice.hover { background-color:#475b76; border-color:#e6ba64; }
.choice.disabled { background-color:#263247; color:#8d9cb0; }
.check { position:absolute; left:8px; top:6px; width:17px; height:17px; line-height:17px; text-align:center; border-width:1px; border-color:#6d849e; background-color:#131d30; color:#f0d483; font-weight:bold; font-size:12px; }
.opt_label { position:absolute; left:35px; top:0px; width:282px; height:29px; line-height:29px; font-size:12px; color:#d7e2ee; white-space:nowrap; overflow:hidden; }
.choice.disabled .opt_label { color:#97a5b8; }
#display_heading { top:244px; }
 .card { position:absolute; background-color:#263247; border-width:1px; border-color:#526782; }
.card.locked { border-color:#91bc91; }
.trade_name { position:absolute; height:21px; line-height:21px; font-weight:bold; color:#f0d483; font-size:13px; white-space:nowrap; overflow:hidden; }
.trade_state {)LRSOC";
    s+=R"LRSOC( position:absolute; height:19px; line-height:19px; text-align:center; color:#bac9dc; background-color:#35435a; font-size:11px; overflow:hidden; }
.trade_state.locked { color:#a9e3c2; background-color:#304b47; }
.trade_money { position:absolute; height:25px; line-height:25px; font-size:13px; font-weight:bold; color:#f0d483; white-space:nowrap; overflow:hidden; }
#status { position:absolute; height:20px; line-height:20px; font-size:12px; color:#a6caf0; text-align:center; white-space:nowrap; overflow:hidden; }
#status.ready { color:#a9e3c2; }
#status.warning { color:#f4be78; }
</style>
</head>
<body><div id="panel"><div id="caption">Party</div><div id="divider" class="line"></div>
<div id="options" class="button ">Settings</div>
<div id="party_level">Party level 1</div><div id="party_count">0 members</div>
<div id="exp_track"></div><div id="exp_fill"></div><div id="exp_text">0.0%</div>
<div id="prev" class="button ">&lt;</div>
<div id="next" class="button ">&gt;</div>
<div id="empty">No party members.</div>
<div id="member_0" class="member"><div id="member_name_0" class="member_name"></div><div id="hp_track_0" class="hp_track"></div><div id="hp_fill_0" class="hp_fill"></div><div id="hp_text_0" class="hp_text"></div><div id="buff_more_0" class="buff_more"></div><div id="buff_empty_0" class="buff_empty"></div></div>
<div id="member_1" class="member"><div id="member_name_1" class="member_name"></div><div id="hp_track_1" class="hp_track"></div><div id="hp_fill_1" class="hp_fill"></div><div id="hp_text_1" class="hp_text"></div><div id="buff_more_1" class="buff_more"></div><div id="buff_empty_1" class="buff_empty"></div></div>
<div id="member_2" class="member"><div id="member_name_2" class="member_name"></div><div id="hp_track_2" class="hp_track"></div><div id="hp_fill_2" class="hp_fill"></div><div id="hp_text_2" class="hp_text"></div><div id="buff_more_2" class="buff_more"></div><div id="buff_empty_2" class="buff_empty"></div></div>
<div id="member_3" class="member"><div id="member_name_3" class="member_name"></div><div id="hp_track_3" class="hp_track"></div><div id="hp_fill_3" class="hp_fill"></div><div id="hp_text_3" class="hp_text"></div><div id="buff_more_3" class="buff_more"></div><div id="buff_empty_3" class="buff_empty"></div></div>
<div id="member_4" class="member"><div id="member_name_4" class="member_name"></div><div id="hp_track_4" class="hp_track"></div><div id="hp_fill_4" class="hp_fill"></div><div id="hp_text_4" class="hp_text"></div><div id="buff_more_4" class="buff_more"></div><div id="buff_empty_4" class="buff_empty"></div></div>
<div id="member_5" class="member"><div id="member_name_5" class="member_name"></div><div id="hp_track_5" class="hp_track"></div><div id="hp_fill_5" class="hp_fill"></div><div id="hp_text_5" class="hp_text"></div><div id="buff_more_5" class="buff_more"></div><div id="buff_empty_5" class="buff_empty"></div></div>
<div id="member_6" class="member"><div id="member_name_6" class="member_name"></div><div id="hp_track_6" class="hp_track"></div><div id="hp_fill_6" class="hp_fill"></div><div id="hp_text_6" class="hp_text"></div><div id="buff_more_6" class="buff_more"></div><div id="buff_empty_6" class="buff_empty"></div></div>
<div id="promote" class="button ">Make leader</div>
<div id="kick" class="button danger">Kick</div>
<div id="leave" class="button danger">Leave party</div>
</div></body></rml>
)LRSOC";
    return s;
}
inline std::string Fallback_party_settings()
{
    std::string s;
    s+=R"LRSOC(<rml>
<head><title>Party Settings</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { position: relative; width:100%; height:100%; margin:0; padding:0; font-family:"DejaVu Sans"; font-size:13px; color:#d7e2ee; }
#panel { position:absolute; border-width:1px; border-color:#b7d2ef; background-color:#202a40; overflow:hidden; }
#caption { position:absolute; left:11px; top:3px; height:30px; line-height:30px; font-size:19px; font-weight:bold; color:#f0d483; }
.line { position:absolute; background-color:#a68a55; height:1px; }
#divider { left:11px; top:35px; }
.button { position:absolute; border-width:1px; border-color:#7085a0; background-color:#34445f; color:#d7e2ee; text-align:center; font-size:12px; white-space:nowrap; overflow:hidden; }
.button.hover { background-color:#506685; color:#f0d483; border-color:#e6ba64; }
.button.pressed { background-color:#86662e; color:#fff; }
.button.primary { background-color:#e6ba64; border-color:#f0d483; color:#202a40; font-weight:bold; }
.button.primary.hover { background-color:#f0d483; color:#202a40; }
.button.danger { background-color:#51343f; border-color:#a16c68; color:#efc0b9; }
.button.danger.hover { background-color:#754a4e; border-color:#db8e78; color:#fff0dc; }
.button.disabled { background-color:#29364b; border-color:#455773; color:#8392a7; }
#close { color:#f0d483; }
.slot { position:absolute; border-width:1px; border-color:#546883; background-color:#131d30; }
.slot.filled { border-color:#a68a55; background-color:#26364c; }
.slot.hover { border-color:#f0d483; background-color:#394b67; }
#party_level { position:absolute; left:11px; top:40px; width:140px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#f0d483; }
#party_count { position:absolute; right:11px; top:40px; width:132px; height:17px; line-height:17px; color:#afbdd1; font-size:11px; text-align:right; }
#exp_track { position:absolute; left:47px; top:58px; width:205px; height:10px; background-color:#111a2b; border-width:1px; border-color:#53657d; }
#exp_fill { position:absolute; left:49px; top:60px; height:8px; width:0px; background-color:#e6ba64; }
#exp_text { position:absolute; left:47px; top:55px; width:205px; height:16px; line-height:16px; text-align:center; font-size:10px; color:#f4e2ac; }
.member { position:absolute; border-width:1px; border-color:#455773; background-color:#29364b; }
.member.leader { border-color:#9c8450; }
.member.selected { background-color:#3e493e; border-color:#e6ba64; }
.member.away { background-color:#243044; }
.member_name { position:absolute; left:6px; top:3px; width:158px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#e4e9f2; white-space:nowrap; overflow:hidden; }
.member_name.leader { color:#f0d483; }
.member_name.away { color:#a0aec0; }
.hp_track { position:absolute; left:170px; top:5px; width:97px; height:13px; border-width:1px; border-color:#4b6170; background-color:#141e2e; }
.hp_fill { position:absolute; left:172px; top:7px; height:11px; background-color:#77ab82; }
.hp_fill.low { background-color:#d67b70; }
.hp_text { position:absolute; left:165px; top:3px; width:107px; height:17px; line-height:17px; text-align:center; font-size:10px; color:#f0f3f7; }
.buff_more { position:absolute; right:4px; top:24px; width:27px; height:20px; line-height:20px; color:#a6caf0; text-align:right; font-size:10px; }
.buff_empty { position:absolute; left:6px; top:25px; width:251px; height:17px; line-height:17px; color:#94a4bc; font-size:11px; }
#empty { position:absolute; left:11px; top:77px; width:276px; line-height:45px; text-align:center; color:#a6caf0; }
#rights { position:absolute; left:11px; top:40px; width:326px; line-height:17px; height:17px; font-size:11px; color:#a6caf0; }
.section { position:absolute; left:11px; color:#f0d483; font-weight:bold; line-height:19px; height:19px; font-size:13px; }
#exp_heading { top:55px; } #loot_heading { top:150px; } #display_heading { top:243px; }
.choice { position:absolute; border-width:1px; border-color:#586e89; background-color:#2b3a51; }
.choice.checked { background-color:#37483f; border-color:#b7a061; }
.choice.hover { background-color:#475b76; border-color:#e6ba64; }
.choice.disabled { background-color:#263247; color:#8d9cb0; }
.check { position:absolute; left:8px; top:6px; width:17px; height:17px; line-height:17px; text-align:center; border-width:1px; border-color:#6d849e; background-color:#131d30; color:#f0d483; font-weight:bold; font-size:12px; }
.opt_label { position:absolute; left:35px; top:0px; width:282px; height:29px; line-height:29px; font-size:12px; color:#d7e2ee; white-space:nowrap; overflow:hidden; }
.choice.disabled .opt_label { color:#97a5b8; }
#display_heading { top:244px; }
 .card { position:absolute; background-color:#263247; border-width:1px; border-color:#526782; }
.card.locked { border-color:#91bc91; }
.trade_name { position:absolute; height:21px; line-height:21px; font-weight:bold; color:#f0d483; font-size:13px; white-space:nowrap; overflow:hidden; }
.trad)LRSOC";
    s+=R"LRSOC(e_state { position:absolute; height:19px; line-height:19px; text-align:center; color:#bac9dc; background-color:#35435a; font-size:11px; overflow:hidden; }
.trade_state.locked { color:#a9e3c2; background-color:#304b47; }
.trade_money { position:absolute; height:25px; line-height:25px; font-size:13px; font-weight:bold; color:#f0d483; white-space:nowrap; overflow:hidden; }
#status { position:absolute; height:20px; line-height:20px; font-size:12px; color:#a6caf0; text-align:center; white-space:nowrap; overflow:hidden; }
#status.ready { color:#a9e3c2; }
#status.warning { color:#f4be78; }
</style>
</head>
<body><div id="panel"><div id="caption">Party Settings</div><div id="divider" class="line"></div>
<div id="close" class="button ">X</div>
<div id="rights"></div>
<div id="exp_heading" class="section">Experience distribution</div><div id="loot_heading" class="section">Loot distribution</div><div id="display_heading" class="section">Personal display</div>
<div id="exp_equal" class="choice"><div id="exp_equal_check" class="check"></div><div class="opt_label">Equal share</div></div>
<div id="exp_level" class="choice"><div id="exp_level_check" class="check"></div><div class="opt_label">Distributed by level</div></div>
<div id="loot_share" class="choice"><div id="loot_share_check" class="check"></div><div class="opt_label">Equal loot distribution</div></div>
<div id="loot_order" class="choice"><div id="loot_order_check" class="check"></div><div class="opt_label">Acquisition order</div></div>
<div id="hp" class="choice"><div id="hp_check" class="check"></div><div class="opt_label">HP bars above party members</div></div>
<div id="cancel" class="button ">Cancel</div>
<div id="save" class="button primary">Save</div>
</div></body></rml>
)LRSOC";
    return s;
}
inline std::string Fallback_trade()
{
    std::string s;
    s+=R"LRSOC(<rml>
<head><title>Trade</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { position: relative; width:100%; height:100%; margin:0; padding:0; font-family:"DejaVu Sans"; font-size:13px; color:#d7e2ee; }
#panel { position:absolute; border-width:1px; border-color:#b7d2ef; background-color:#202a40; overflow:hidden; }
#caption { position:absolute; left:11px; top:3px; height:30px; line-height:30px; font-size:19px; font-weight:bold; color:#f0d483; }
.line { position:absolute; background-color:#a68a55; height:1px; }
#divider { left:11px; top:35px; }
.button { position:absolute; border-width:1px; border-color:#7085a0; background-color:#34445f; color:#d7e2ee; text-align:center; font-size:12px; white-space:nowrap; overflow:hidden; }
.button.hover { background-color:#506685; color:#f0d483; border-color:#e6ba64; }
.button.pressed { background-color:#86662e; color:#fff; }
.button.primary { background-color:#e6ba64; border-color:#f0d483; color:#202a40; font-weight:bold; }
.button.primary.hover { background-color:#f0d483; color:#202a40; }
.button.danger { background-color:#51343f; border-color:#a16c68; color:#efc0b9; }
.button.danger.hover { background-color:#754a4e; border-color:#db8e78; color:#fff0dc; }
.button.disabled { background-color:#29364b; border-color:#455773; color:#8392a7; }
#close { color:#f0d483; }
.slot { position:absolute; border-width:1px; border-color:#546883; background-color:#131d30; }
.slot.filled { border-color:#a68a55; background-color:#26364c; }
.slot.hover { border-color:#f0d483; background-color:#394b67; }
#party_level { position:absolute; left:11px; top:40px; width:140px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#f0d483; }
#party_count { position:absolute; right:11px; top:40px; width:132px; height:17px; line-height:17px; color:#afbdd1; font-size:11px; text-align:right; }
#exp_track { position:absolute; left:47px; top:58px; width:205px; height:10px; background-color:#111a2b; border-width:1px; border-color:#53657d; }
#exp_fill { position:absolute; left:49px; top:60px; height:8px; width:0px; background-color:#e6ba64; }
#exp_text { position:absolute; left:47px; top:55px; width:205px; height:16px; line-height:16px; text-align:center; font-size:10px; color:#f4e2ac; }
.member { position:absolute; border-width:1px; border-color:#455773; background-color:#29364b; }
.member.leader { border-color:#9c8450; }
.member.selected { background-color:#3e493e; border-color:#e6ba64; }
.member.away { background-color:#243044; }
.member_name { position:absolute; left:6px; top:3px; width:158px; height:17px; line-height:17px; font-size:12px; font-weight:bold; color:#e4e9f2; white-space:nowrap; overflow:hidden; }
.member_name.leader { color:#f0d483; }
.member_name.away { color:#a0aec0; }
.hp_track { position:absolute; left:170px; top:5px; width:97px; height:13px; border-width:1px; border-color:#4b6170; background-color:#141e2e; }
.hp_fill { position:absolute; left:172px; top:7px; height:11px; background-color:#77ab82; }
.hp_fill.low { background-color:#d67b70; }
.hp_text { position:absolute; left:165px; top:3px; width:107px; height:17px; line-height:17px; text-align:center; font-size:10px; color:#f0f3f7; }
.buff_more { position:absolute; right:4px; top:24px; width:27px; height:20px; line-height:20px; color:#a6caf0; text-align:right; font-size:10px; }
.buff_empty { position:absolute; left:6px; top:25px; width:251px; height:17px; line-height:17px; color:#94a4bc; font-size:11px; }
#empty { position:absolute; left:11px; top:77px; width:276px; line-height:45px; text-align:center; color:#a6caf0; }
#rights { position:absolute; left:11px; top:40px; width:326px; line-height:17px; height:17px; font-size:11px; color:#a6caf0; }
.section { position:absolute; left:11px; color:#f0d483; font-weight:bold; line-height:19px; height:19px; font-size:13px; }
#exp_heading { top:55px; } #loot_heading { top:150px; } #display_heading { top:243px; }
.choice { position:absolute; border-width:1px; border-color:#586e89; background-color:#2b3a51; }
.choice.checked { background-color:#37483f; border-color:#b7a061; }
.choice.hover { background-color:#475b76; border-color:#e6ba64; }
.choice.disabled { background-color:#263247; color:#8d9cb0; }
.check { position:absolute; left:8px; top:6px; width:17px; height:17px; line-height:17px; text-align:center; border-width:1px; border-color:#6d849e; background-color:#131d30; color:#f0d483; font-weight:bold; font-size:12px; }
.opt_label { position:absolute; left:35px; top:0px; width:282px; height:29px; line-height:29px; font-size:12px; color:#d7e2ee; white-space:nowrap; overflow:hidden; }
.choice.disabled .opt_label { color:#97a5b8; }
#display_heading { top:244px; }
 .card { position:absolute; background-color:#263247; border-width:1px; border-color:#526782; }
.card.locked { border-color:#91bc91; }
.trade_name { position:absolute; height:21px; line-height:21px; font-weight:bold; color:#f0d483; font-size:13px; white-space:nowrap; overflow:hidden; }
.trade_state {)LRSOC";
    s+=R"LRSOC( position:absolute; height:19px; line-height:19px; text-align:center; color:#bac9dc; background-color:#35435a; font-size:11px; overflow:hidden; }
.trade_state.locked { color:#a9e3c2; background-color:#304b47; }
.trade_money { position:absolute; height:25px; line-height:25px; font-size:13px; font-weight:bold; color:#f0d483; white-space:nowrap; overflow:hidden; }
#status { position:absolute; height:20px; line-height:20px; font-size:12px; color:#a6caf0; text-align:center; white-space:nowrap; overflow:hidden; }
#status.ready { color:#a9e3c2; }
#status.warning { color:#f4be78; }
</style>
</head>
<body><div id="panel"><div id="caption">Trade</div><div id="divider" class="line"></div>
<div id="close" class="button ">X</div>
<div id="card_0" class="card"></div><div id="name_0" class="trade_name"></div><div id="state_0" class="trade_state"></div><div id="money_0" class="trade_money"></div>
<div id="slot_0_0" class="slot"></div>
<div id="slot_0_1" class="slot"></div>
<div id="slot_0_2" class="slot"></div>
<div id="slot_0_3" class="slot"></div>
<div id="slot_0_4" class="slot"></div>
<div id="slot_0_5" class="slot"></div>
<div id="slot_0_6" class="slot"></div>
<div id="slot_0_7" class="slot"></div>
<div id="slot_0_8" class="slot"></div>
<div id="slot_0_9" class="slot"></div>
<div id="card_1" class="card"></div><div id="name_1" class="trade_name"></div><div id="state_1" class="trade_state"></div><div id="money_1" class="trade_money"></div>
<div id="slot_1_0" class="slot"></div>
<div id="slot_1_1" class="slot"></div>
<div id="slot_1_2" class="slot"></div>
<div id="slot_1_3" class="slot"></div>
<div id="slot_1_4" class="slot"></div>
<div id="slot_1_5" class="slot"></div>
<div id="slot_1_6" class="slot"></div>
<div id="slot_1_7" class="slot"></div>
<div id="slot_1_8" class="slot"></div>
<div id="slot_1_9" class="slot"></div>
<div id="add_money" class="button ">+ Zulie</div>
<div id="remove_money" class="button ">- Zulie</div>
<div id="status"></div>
<div id="cancel" class="button danger">Cancel</div>
<div id="unlock" class="button ">Unlock</div>
<div id="commit" class="button primary">Ready</div>
</div></body></rml>
)LRSOC";
    return s;
}
}
