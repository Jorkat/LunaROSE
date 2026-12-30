#pragma once
#include <string>
namespace LunaRmlAchievement {
inline std::string FallbackDashboard() {
    std::string result;
    result += R"ACH_RML(<rml>
<head>
<title>LunaROSE - Achievements</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size:15px; color:#ffffff; }
div { display:block; }
body { position:relative; width:100%; height:100%; margin:0; padding:0; }
#panel { position:absolute; width:788px; height:534px; background-color:#202a40; border-width:1px; border-color:#b7d2ef; overflow:hidden; padding:0; }
#toast { position:absolute; width:418px; height:92px; background-color:#202a40; border-width:1px; border-color:#e6ba64; overflow:hidden; padding:0; }
.caption { position:absolute; font-size:19px; line-height:30px; color:#f0d483; font-weight:bold; }
.rule { position:absolute; height:1px; background-color:#a68a55; }
.text { position:absolute; font-size:13px; line-height:20px; color:#d7e2ee; overflow:hidden; }
.single { white-space:nowrap; }
.heading { position:absolute; font-size:15px; line-height:20px; color:#f0d483; font-weight:bold; overflow:hidden; }
.large { font-size:21px; line-height:28px; font-weight:bold; color:#f0d483; }
.muted { color:#a6bad2; }
.green { color:#83d6ac; }
.gold { color:#e6ba64; }
.locked { color:#a6bad2; }
.right { text-align:right; }
.center { text-align:center; }
.button { position:absolute; background-color:#394b67; border-width:1px; border-color:#6d849e; color:#d7e2ee; text-align:center; font-size:13px; overflow:hidden; }
.button.is-active { background-color:#e6ba64; color:#202a40; font-weight:bold; border-color:#f0d483; }
.button.is-hover { border-color:#f0d483; background-color:#506685; color:#f0d483; }
.button.is-pressed { background-color:#86662e; color:#ffffff; }
.button.is-disabled { background-color:#202a40; color:#75839a; border-color:#394b67; }
.card { position:absolute; background-color:#131d30; border-width:1px; border-color:#455773; overflow:hidden; }
.field { position:absolute; background-color:#131d30; border-width:1px; border-color:#6d849e; }
.field.focus { border-color:#e6ba64; }
.row { position:absolute; background-color:#1a2539; border-width:1px; border-color:#34455e; }
.row.is-hover { background-color:#2b3b56; border-color:#a68a55; }
.row.is-selected { background-color:#394b67; border-color:#e6ba64; }
.row.locked { background-color:#171f30; }
.row.locked.is-selected { background-color:#303c50; }
.icon { position:absolute; border-width:1px; border-color:#889fb7; background-color:#10192a; }
.icon.locked { border-color:#4b5c72; }
.track { position:absolute; background-color:#10192a; border-width:1px; border-color:#455773; }
.thumb { position:absolute; background-color:#394b67; border-width:1px; border-color:#6d849e; }
.thumb.is-hover { background-color:#506685; border-color:#f0d483; }
.bar { position:absolute; background-color:#34445c; }
.fill { position:absolute; background-color:#d4ad58; }
.fill.complete { background-color:#78be9a; }
.bodycopy { position:absolute; font-size:13px; line-height:19px; color:#d7e2ee; white-space:pre-wrap; word-break:break-word; overflow-y:auto; }
.empty { position:absolute; text-align:center; font-size:14px; color:#a6bad2; line-height:22px; }
.toasttitle { position:absolute; font-size:16px; font-weight:bold; color:#ece1cc; line-height:21px; overflow:hidden; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
<div id="caption" class="caption" style="left:11px;top:3px;width:730px;height:30px;">Achievements</div>
<div id="close" class="button">X</div>
<div id="line" class="rule" style="left:11px;top:35px;width:766px;height:1px;"></div>
<div id="overview" class="card" style="left:11px;top:45px;width:165px;height:77px;"></div>
<div id="total" class="text large" style="left:21px;top:50px;width:146px;height:28px;"></div>
<div id="total_label" class="text muted" style="left:21px;top:80px;width:146px;height:20px;">Unlocked</div>
<div id="total_track" class="bar" style="left:21px;top:104px;width:144px;height:6px;"></div>
<div id="total_fill" class="fill"></div>
<div id="cat_0" class="row"></div>
<div id="cat_name_0" class="text single" style="left:23px;top:135px;width:141px;height:20px;"></div>
<div id="cat_count_0" class="text muted right" style="left:23px;top:154px;width:141px;height:19px;"></div>
<div id="cat_track_0" class="bar" style="left:23px;top:171px;width:95px;height:4px;"></div>
<div id="cat_fill_0" class="fill"></div>
<div id="cat_1" class="row"></div>
<div id="cat_name_1" class="text single" style="left:23px;top:189px;width:141px;height:20px;"></div>
<div id="cat_count_1" class="text muted right" style="left:23px;top:208px;width:141px;height:19px;"></div>
<div id="cat_track_1" class="bar" style="left:23px;top:225px;width:95px;height:4px;"></div>
<div id="cat_fill_1" class="fill"></div>
<div id="cat_2" class="row"></div>
<div id="cat_name_2" class="text single" style="left:23px;top:243px;width:141px;height:20px;"></div>
<div id="cat_count_2" class="text muted right" style="left:23px;top:262px;width:141px;height:19px;"></div>
<div id="cat_track_2" class="bar" style="left:23px;top:279px;width:95px;height:4px;"></div>
<div id="cat_fill_2" class="fill"></div>
<div id="cat_3" class="row"></div>
<div id="cat_name_3" class="text single" style="left:23px;top:297px;width:141px;height:20px;"></div>
<div id="cat_count_3" class="text muted right" style="left:23px;top:316px;width:141px;height:19px;"></div>
<div id="cat_track_3" class="bar" style="left:23px;top:333px;width:95px;height:4px;"></div>
<div id="cat_fill_3" class="fill"></div>
<div id="cat_4" class="row"></div>
<div id="cat_name_4" class="text single" style="left:23px;top:351px;width:141px;height:20px;"></div>
<div id="cat_count_4" class="text muted right" style="left:23px;top:370px;width:141px;height:19px;"></div>
<div id="cat_track_4" class="bar" style="left:23px;top:387px;width:95px;height:4px;"></div>
<div id="cat_fill_4" class="fill"></div>
<div id="cat_5" class="row"></div>
<div id="cat_name_5" class="text single" style="left:23px;top:405px;width:141px;height:20px;"></div>
<div id="cat_count_5" class="text muted right" style="left:23px;top:424px;width:141px;height:19px;"></div>
<div id="cat_track_5" class="bar" style="left:23px;top:441px;width:95px;height:4px;"></div>
<div id="cat_fill_5" class="fill"></div>
<div id="cat_6" class="row"></div>
<div id="cat_name_6" class="text single" style="left:23px;top:459px;width:141px;height:20px;"></div>
<div id="cat_count_6" class="text muted right" style="left:23px;top:478px;width:141px;height:19px;"></div>
<div id="cat_track_6" class="bar" style="left:23px;top:495px;width:95px;height:4px;"></div>
<div id="cat_fill_6" class="fill"></div>
<div id="category_heading" class="heading" style="left:189px;top:45px;width:346px;height:25px;"></div>
<div id="search" class="field"></div>
<div id="search_hint" class="text muted" style="left:196px;top:79px;width:302px;height:20px;">Search achievements</div>
<div id="clear_search" class="button">X</div>
<div id="filter_0" class="button">All</div>
<div id="filter_1" class="button">Unlocked</div>
<div id="filter_2" class="button">Locked</div>
<div id="list" class="card"></div>
<div id="empty" class="empty" style="left:197px;top:302px;width:312px;height:34px;">No matching achievements</div>
<div id="row_0" class="row"></div>
<div id="icon_0" class="icon"></div>
<div id="name_0" class="heading single"></div>
<div id="desc_0" class="text muted single"></div>
<div id="state_0" class="text right single"></div>
<div id="reward_hint_0" class="text gold right single"></div>
<div id="row_track_0" class="bar"></div>
<div id="row_fill_0" class="fill"></div>
<div id="row_1" class="row"></div>
<div id="icon_1" class="icon"></div>
<div id="name_1" class="heading single"></div>
<div id="desc_1" class="text muted single"></div>
<div id="state_1" class="text right single"></div>
<div id="reward_hint_1" class="text gold right single"></div>
<div id="row_track_1" class="bar"></div>
<div id="row_fill_1" class="fill"></div>
<div id="row_2" class="row"></div>
<div id="icon_2" class="icon"></div>
<div id="name_2" class="heading single"></div>
<div id="desc_2" class="text muted single"></div>
<div id="state_2" class="text right single"></div>
<div id="reward_hint_2" class="text gold right single"></div>
<div id="row_track_2" class="bar"></div>
<div id="row_fill_2" class="fill"></div>
<div id="row_3" class="row"></div>
<div id="icon_3" class="icon"></div>
<div id="name_3" class="heading single"></div>
<div id="desc_3" class="text muted single"></div>
<div id="state_3" class="text right single"></div>
<div id="reward_hint_3" class="text gold right single"></div>
<div id="row_track_3" class="bar"></div>
<div id="row_fill_3" class="fill"></div>
<div id="row_4" class="row"></div>
<div id="icon_4" class="icon"></div>
<div id="name_4" class="heading single"></div>
<div id="desc_4" class="text muted single"></div>
<div id="state_4" class="text right single"></div>
<div id="reward_hint_4" class="text gold right single"></div>
<div id="row_track_4" class="bar"></div>
<div id="row_fill_4" class="fill"></div>
<div id="row_5" class="row"></div>
<div id="icon_5" class="icon"></div>
<div id="name_5" class="heading single"></div>
<div id="desc_5" class="text muted single"></div>
<div id="state_5" class="text right single"></div>
<div id="reward_hint_5" class="text gold right single"></div>
<div id="row_track_5" class="bar"></div>
<div id="row_fill_5" class="fill"></div>
<div id="row_6" class="row"></div>
<div id="icon_6" class="icon"></div>
<div id="name_6" class="heading single"></div>
<div id="desc_6" class="text muted single"></div>
<div id="state_6" class="text right single"></div>
<div id="reward_hint_6" class="text gold right single"></div>
<div id="row_track_6" class="bar"></div>
<div id="row_fill_6" class="fill"></div>
<div id="scroll_up" class="button">&#9650;</div>
<div id="scroll_track" class="track"></div>
<div id="scroll_thumb" class="thumb"></div>
<div id="scroll_down" class="button">&#9660;</div>
<div id="detail_panel" class="card" style="left:546px;top:45px;width:230px;height:478px;"></div>
<div id="detail_empty" class="empty" style="left:558px;top:258px;width:208px;height:28px;">Select an achievement</div>
<div id="detail" class="" style="position:absolute;left:0;top:0;width:788px;height:534px;">
<div id="detail_icon" class="icon"></div>
<div id="detail_status" class="text" style="left:628px;top:65px;width:136px;height:20px;"></div>
<div id="detail_category" class="text muted single" style="left:628px;top:90px;width:136px;height:20px;"></div>
<div id="detail_name" class="heading" style="left:558px;top:122px;width:208px;height:42px;"></div>
<div id="detail_desc" class="bodycopy" style="left:558px;top:168px;width:208px;height:125px;"></div>
<div id="progress_label" class="heading" style="left:558px;top:301px;width:208px;height:22px;">Progress</div>
<div id="progress_text" class="text right" style="left:558px;top:328px;width:208px;height:20px;"></div>
<div id="progress_track" class="bar" style="left:558px;top:353px;width:208px;height:8px;"></div>
<div id="progress_fill" class="fill"></div>
)ACH_RML";
    result += R"ACH_RML(<div id="reward_label" class="heading" style="left:558px;top:301px;width:208px;height:22px;">Title reward</div>
<div id="reward_card" class="card" style="left:558px;top:329px;width:208px;height:83px;"></div>
<div id="reward_player" class="text center single" style="left:566px;top:342px;width:192px;height:21px;"></div>
<div id="reward_title" class="bodycopy center" style="left:566px;top:367px;width:192px;height:37px;"></div>
</div>
</div>
</body>
</rml>
)ACH_RML";
    return result;
}
inline std::string FallbackToast() {
    std::string result;
    result += R"ACH_RML(<rml>
<head>
<title>LunaROSE - Unlock notification</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size:15px; color:#ffffff; }
div { display:block; }
body { position:relative; width:100%; height:100%; margin:0; padding:0; }
#panel { position:absolute; width:788px; height:534px; background-color:#202a40; border-width:1px; border-color:#b7d2ef; overflow:hidden; padding:0; }
#toast { position:absolute; width:418px; height:92px; background-color:#202a40; border-width:1px; border-color:#e6ba64; overflow:hidden; padding:0; }
.caption { position:absolute; font-size:19px; line-height:30px; color:#f0d483; font-weight:bold; }
.rule { position:absolute; height:1px; background-color:#a68a55; }
.text { position:absolute; font-size:13px; line-height:20px; color:#d7e2ee; overflow:hidden; }
.single { white-space:nowrap; }
.heading { position:absolute; font-size:15px; line-height:20px; color:#f0d483; font-weight:bold; overflow:hidden; }
.large { font-size:21px; line-height:28px; font-weight:bold; color:#f0d483; }
.muted { color:#a6bad2; }
.green { color:#83d6ac; }
.gold { color:#e6ba64; }
.locked { color:#a6bad2; }
.right { text-align:right; }
.center { text-align:center; }
.button { position:absolute; background-color:#394b67; border-width:1px; border-color:#6d849e; color:#d7e2ee; text-align:center; font-size:13px; overflow:hidden; }
.button.is-active { background-color:#e6ba64; color:#202a40; font-weight:bold; border-color:#f0d483; }
.button.is-hover { border-color:#f0d483; background-color:#506685; color:#f0d483; }
.button.is-pressed { background-color:#86662e; color:#ffffff; }
.button.is-disabled { background-color:#202a40; color:#75839a; border-color:#394b67; }
.card { position:absolute; background-color:#131d30; border-width:1px; border-color:#455773; overflow:hidden; }
.field { position:absolute; background-color:#131d30; border-width:1px; border-color:#6d849e; }
.field.focus { border-color:#e6ba64; }
.row { position:absolute; background-color:#1a2539; border-width:1px; border-color:#34455e; }
.row.is-hover { background-color:#2b3b56; border-color:#a68a55; }
.row.is-selected { background-color:#394b67; border-color:#e6ba64; }
.row.locked { background-color:#171f30; }
.row.locked.is-selected { background-color:#303c50; }
.icon { position:absolute; border-width:1px; border-color:#889fb7; background-color:#10192a; }
.icon.locked { border-color:#4b5c72; }
.track { position:absolute; background-color:#10192a; border-width:1px; border-color:#455773; }
.thumb { position:absolute; background-color:#394b67; border-width:1px; border-color:#6d849e; }
.thumb.is-hover { background-color:#506685; border-color:#f0d483; }
.bar { position:absolute; background-color:#34445c; }
.fill { position:absolute; background-color:#d4ad58; }
.fill.complete { background-color:#78be9a; }
.bodycopy { position:absolute; font-size:13px; line-height:19px; color:#d7e2ee; white-space:pre-wrap; word-break:break-word; overflow-y:auto; }
.empty { position:absolute; text-align:center; font-size:14px; color:#a6bad2; line-height:22px; }
.toasttitle { position:absolute; font-size:16px; font-weight:bold; color:#ece1cc; line-height:21px; overflow:hidden; }
</style>
</head>
<body>
<div id="toast" class="lr-window">
<div id="toast_icon" class="icon" style="left:11px;top:12px;width:56px;height:56px;"></div>
<div id="toast_caption" class="heading" style="left:79px;top:7px;width:328px;height:22px;">Achievement unlocked</div>
<div id="toast_title" class="toasttitle" style="left:79px;top:30px;width:328px;height:23px;"></div>
<div id="toast_reward" class="text muted single" style="left:79px;top:54px;width:328px;height:19px;"></div>
<div id="toast_track" class="bar" style="left:11px;top:79px;width:396px;height:5px;"></div>
<div id="toast_fill" class="fill"></div>
</div>
</body>
</rml>
)ACH_RML";
    return result;
}
}
