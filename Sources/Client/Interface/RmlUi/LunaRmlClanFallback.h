#pragma once
#include <string>
namespace LunaRmlClan
{
    inline std::string FallbackDocument()
    {
        std::string result;
        result += R"CLAN_RML(<rml>
<head>
<title>LunaROSE - Clan</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel { position:absolute; width:788px; height:512px; background-color:#202a40; border-width:1px; border-color:#b7d2ef; overflow:hidden; padding:0; }
.view { position:absolute; left:0; top:0; width:788px; height:512px; }
.caption { position:absolute; font-size:19px; line-height:30px; color:#f0d483; font-weight:bold; }
.rule { position:absolute; height:1px; background-color:#a68a55; }
.text { position:absolute; color:#d7e2ee; font-size:13px; line-height:19px; overflow:hidden; }
.single { white-space:nowrap; }
.heading { position:absolute; color:#f0d483; font-size:15px; line-height:20px; font-weight:bold; overflow:hidden; }
.name { position:absolute; color:#f0d483; font-size:18px; line-height:23px; font-weight:bold; overflow:hidden; white-space:nowrap; }
.muted { color:#a6bad2; }
.gold { color:#f0d483; }
.green { color:#79cba6; }
.major { font-size:16px; font-weight:bold; }
.button { position:absolute; border-width:1px; border-color:#6d849e; background-color:#394b67; color:#d7e2ee; text-align:center; font-size:13px; overflow:hidden; }
.button.primary,.button.is-active { background-color:#e6ba64; color:#202a40; border-color:#f0d483; font-weight:bold; }
.button.is-hover { border-color:#f0d483; background-color:#506685; color:#f0d483; }
.button.is-pressed { background-color:#86662e; color:#ffffff; }
.button.is-disabled { background-color:#202a40; border-color:#394b67; color:#69798f; }
.button.danger { color:#f0b2aa; }
.button.danger.is-disabled { color:#69798f; }
.button.danger.is-hover { background-color:#67434c; border-color:#edac97; color:#ffffff; }
.scroll-button { font-size:9px; }
.track { position:absolute; background-color:#131d30; border-width:1px; border-color:#394b67; }
.thumb { position:absolute; background-color:#394b67; border-width:1px; border-color:#6d849e; }
.thumb.is-hover { background-color:#506685; border-color:#f0d483; }
.card { position:absolute; background-color:#131d30; border-width:1px; border-color:#455773; overflow:hidden; }
.field { position:absolute; background-color:#131d30; border-width:1px; border-color:#6d849e; }
.field.focus { border-color:#e6ba64; }
.row { position:absolute; background-color:#19243a; border-width:1px; border-color:#34455e; }
.row.alt { background-color:#1d2940; }
.row.is-hover { background-color:#29364b; border-color:#a68a55; }
.row.is-selected { background-color:#394b67; border-color:#e6ba64; }
.cell { position:absolute; font-size:12px; line-height:24px; color:#d7e2ee; overflow:hidden; white-space:nowrap; }
.cell.is-selected { color:#f0d483; }
.cell.right { text-align:right; }
.dot { position:absolute; background-color:#748098; border-radius:4px; }
.dot.online { background-color:#79cba6; }
.rank { color:#a6caf0; }
.rank.master { color:#f0d483; font-weight:bold; }
.bodycopy { position:absolute; font-size:13px; line-height:18px; color:#d7e2ee; white-space:pre-wrap; word-break:break-word; overflow:hidden; }
#notice, #slogan { overflow-y:auto; }
#funds { text-align:right; font-size:14px; }
.empty { position:absolute; color:#a6bad2; font-size:15px; line-height:24px; text-align:center; }
.perm-heading { text-align:center; font-size:12px; }
.perm { position:absolute; background-color:#24334c; border-width:1px; border-color:#455773; text-align:center; font-size:13px; color:#6f8198; line-height:22px; }
.perm.allowed { background-color:#344e49; color:#96dfb9; border-color:#577f6e; font-weight:bold; }
.perm.none { color:#6f8198; }
#edit_overlay { position:absolute; left:11px; top:123px; width:764px; height:376px; background-color:#202a40; border-width:1px; border-color:#b7d2ef; }
.mission-right { text-align:right; }

.mission-fill { position:absolute; background-color:#79cba6; }

.perm.editable { border-color:#6d849e; }
.perm.hover { border-color:#f0d483; background-color:#506685; color:#f0d483; }
.perm.pressed { border-color:#f0d483; background-color:#86662e; color:#ffffff; }
.perm.locked { background-color:#30394a; border-color:#5b6475; color:#e4c780; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
<div id="caption" class="caption" style="left:11px;top:3px;width:730px;height:30px;">Clan</div>
<div id="close" class="button">X</div>
<div id="line" class="rule" style="left:11px;top:35px;width:766px;height:1px;"></div>
<div id="mark_frame" class="card" style="left:11px;top:42px;width:32px;height:32px;"></div>
<div id="clan_name" class="name" style="left:53px;top:40px;width:544px;height:25px;"></div>
<div id="grade" class="text single" style="left:53px;top:64px;width:70px;height:18px;"></div>
<div id="summary" class="text muted single" style="left:126px;top:64px;width:471px;height:18px;"></div>
<div id="funds" class="text gold major single" style="left:603px;top:51px;width:174px;height:25px;"></div>
<div id="tab_0" class="button">Members</div>
<div id="tab_1" class="button">Info</div>
<div id="tab_2" class="button">Missions</div>
<div id="tab_3" class="button">Skills</div>
<div id="tab_4" class="button">Permissions</div>
<div id="members" class="view">
<div id="search" class="field"></div>
<div id="search_hint" class="text muted" style="left:18px;top:128px;width:182px;height:20px;">Search members</div>
<div id="clear_search" class="button">X</div>
<div id="filter_0" class="button">All</div>
<div id="filter_1" class="button">Online</div>
<div id="filter_2" class="button">Officers</div>
<div id="member_panel" class="card"></div>
<div id="detail_panel" class="card"></div>
<div id="col_name" class="text muted single" style="left:34px;top:160px;width:146px;height:20px;">Name</div>
<div id="col_level" class="text muted single" style="left:180px;top:160px;width:42px;height:20px;">Lv</div>
<div id="col_job" class="text muted single" style="left:222px;top:160px;width:111px;height:20px;">Job</div>
<div id="col_rank" class="text muted single" style="left:333px;top:160px;width:110px;height:20px;">Rank</div>
<div id="col_contrib" class="text muted single" style="left:443px;top:160px;width:78px;height:20px;text-align:right;">Points</div>
<div id="row_0" class="row"></div>
<div id="dot_0" class="dot"></div>
<div id="name_0" class="cell"></div>
<div id="level_0" class="cell"></div>
<div id="job_0" class="cell"></div>
<div id="rank_0" class="cell rank"></div>
<div id="contrib_0" class="cell right"></div>
<div id="row_1" class="row"></div>
<div id="dot_1" class="dot"></div>
<div id="name_1" class="cell"></div>
<div id="level_1" class="cell"></div>
<div id="job_1" class="cell"></div>
<div id="rank_1" class="cell rank"></div>
<div id="contrib_1" class="cell right"></div>
<div id="row_2" class="row"></div>
<div id="dot_2" class="dot"></div>
<div id="name_2" class="cell"></div>
<div id="level_2" class="cell"></div>
<div id="job_2" class="cell"></div>
<div id="rank_2" class="cell rank"></div>
<div id="contrib_2" class="cell right"></div>
<div id="row_3" class="row"></div>
<div id="dot_3" class="dot"></div>
<div id="name_3" class="cell"></div>
<div id="level_3" class="cell"></div>
<div id="job_3" class="cell"></div>
<div id="rank_3" class="cell rank"></div>
<div id="contrib_3" class="cell right"></div>
<div id="row_4" class="row"></div>
<div id="dot_4" class="dot"></div>
<div id="name_4" class="cell"></div>
<div id="level_4" class="cell"></div>
<div id="job_4" class="cell"></div>
<div id="rank_4" class="cell rank"></div>
<div id="contrib_4" class="cell right"></div>
<div id="row_5" class="row"></div>
<div id="dot_5" class="dot"></div>
<div id="name_5" class="cell"></div>
<div id="level_5" class="cell"></div>
<div id="job_5" class="cell"></div>
<div id="rank_5" class="cell rank"></div>
<div id="contrib_5" class="cell right"></div>
<div id="row_6" class="row"></div>
<div id="dot_6" class="dot"></div>
<div id="name_6" class="cell"></div>
<div id="level_6" class="cell"></div>
<div id="job_6" class="cell"></div>
<div id="rank_6" class="cell rank"></div>
<div id="contrib_6" class="cell right"></div>
<div id="row_7" class="row"></div>
<div id="dot_7" class="dot"></div>
<div id="name_7" class="cell"></div>
<div id="level_7" class="cell"></div>
)CLAN_RML";
        result += R"CLAN_RML(<div id="job_7" class="cell"></div>
<div id="rank_7" class="cell rank"></div>
<div id="contrib_7" class="cell right"></div>
<div id="row_8" class="row"></div>
<div id="dot_8" class="dot"></div>
<div id="name_8" class="cell"></div>
<div id="level_8" class="cell"></div>
<div id="job_8" class="cell"></div>
<div id="rank_8" class="cell rank"></div>
<div id="contrib_8" class="cell right"></div>
<div id="row_9" class="row"></div>
<div id="dot_9" class="dot"></div>
<div id="name_9" class="cell"></div>
<div id="level_9" class="cell"></div>
<div id="job_9" class="cell"></div>
<div id="rank_9" class="cell rank"></div>
<div id="contrib_9" class="cell right"></div>
<div id="row_10" class="row"></div>
<div id="dot_10" class="dot"></div>
<div id="name_10" class="cell"></div>
<div id="level_10" class="cell"></div>
<div id="job_10" class="cell"></div>
<div id="rank_10" class="cell rank"></div>
<div id="contrib_10" class="cell right"></div>
<div id="scroll_up" class="button scroll-button">&#9650;</div>
<div id="scroll_track" class="track"></div>
<div id="scroll_thumb" class="thumb"></div>
<div id="scroll_down" class="button scroll-button">&#9660;</div>
<div id="no_members" class="empty" style="left:15px;top:299px;width:510px;height:25px;"></div>
<div id="selected_name" class="heading" style="left:568px;top:135px;width:197px;height:23px;"></div>
<div id="selected_status" class="text green" style="left:568px;top:158px;width:197px;height:20px;"></div>
<div id="selected_rank" class="text gold" style="left:568px;top:182px;width:197px;height:20px;"></div>
<div id="selected_level" class="text" style="left:568px;top:203px;width:197px;height:20px;"></div>
<div id="selected_points" class="text muted" style="left:568px;top:224px;width:197px;height:20px;"></div>
<div id="member_btn_0" class="button">Whisper</div>
<div id="member_btn_1" class="button">Invite to Party</div>
<div id="member_btn_2" class="button">Promote</div>
<div id="member_btn_3" class="button">Demote</div>
<div id="member_btn_4" class="button danger">Kick</div>
<div id="member_btn_5" class="button danger">Entrust Master</div>
<div id="invite" class="button primary">Invite to Clan</div>
<div id="leave" class="button danger">Leave Clan</div>
<div id="member_count" class="text muted" style="left:153px;top:478px;width:393px;height:21px;"></div>
</div>
<div id="info" class="view">
<div id="notice_label" class="heading" style="left:11px;top:124px;width:442px;height:22px;">Notice</div>
<div id="notice_box" class="card"></div>
<div id="notice" class="bodycopy" style="left:20px;top:156px;width:422px;height:81px;"></div>
<div id="notice_edit" class="button">Edit Notice</div>
<div id="slogan_label" class="heading" style="left:11px;top:284px;width:442px;height:22px;">Slogan</div>
<div id="slogan_box" class="card"></div>
<div id="slogan" class="bodycopy" style="left:20px;top:315px;width:422px;height:41px;"></div>
<div id="slogan_edit" class="button">Edit Slogan</div>
<div id="mark_label" class="heading" style="left:11px;top:404px;width:442px;height:22px;">Clan mark</div>
<div id="mark_box" class="card"></div>
<div id="current_mark" class="card" style="left:22px;top:438px;width:38px;height:38px;"></div>
<div id="preview_mark" class="card" style="left:69px;top:438px;width:38px;height:38px;"></div>
<div id="mark_hint" class="text muted" style="left:119px;top:435px;width:322px;height:22px;">Mark.bmp (20 × 20 pixels)</div>
<div id="mark_current_label" class="text muted" style="left:18px;top:478px;width:57px;height:20px;">Current</div>
<div id="mark_preview_label" class="text muted" style="left:69px;top:478px;width:65px;height:20px;">Preview</div>
<div id="preview" class="button">Preview</div>
<div id="apply_mark" class="button">Apply Mark</div>
<div id="right_info" class="card"></div>
<div id="rank_heading" class="heading" style="left:476px;top:135px;width:289px;height:22px;">Rank slots</div>
<div id="rank_slot_0" class="text single" style="left:477px;top:164px;width:285px;height:22px;"></div>
<div id="rank_slot_1" class="text single" style="left:477px;top:187px;width:285px;height:22px;"></div>
<div id="rank_slot_2" class="text single" style="left:477px;top:210px;width:285px;height:22px;"></div>
<div id="rank_slot_3" class="text single" style="left:477px;top:233px;width:285px;height:22px;"></div>
<div id="rank_slot_4" class="text single" style="left:477px;top:256px;width:285px;height:22px;"></div>
<div id="alliance_heading" class="heading" style="left:476px;top:287px;width:289px;height:22px;">Alliance</div>
<div id="alliance" class="bodycopy" style="left:477px;top:312px;width:285px;height:45px;"></div>
<div id="personal_heading" class="heading" style="left:476px;top:368px;width:289px;height:22px;">Your membership</div>
<div id="personal" class="bodycopy" style="left:477px;top:394px;width:285px;height:54px;"></div>
<div id="disband" class="button danger">Disband Clan</div>
</div>
<div id="missions" class="view">
<div id="mission_box" class="card"></div>
<div id="mission_available" class="button">Available</div>
<div id="mission_active" class="button">Active</div>
<div id="mission_status" class="text muted single mission-right" style="left:367px;top:137px;width:398px;height:20px;"></div>
<div id="mission_title" class="empty" style="left:19px;top:281px;width:750px;height:28px;"></div>
<div id="mission_row_0" class="row"></div>
<div id="mission_name_0" class="heading single"></div>
<div id="mission_desc_0" class="bodycopy"></div>
<div id="mission_meta_0" class="text muted mission-right single"></div>
<div id="mission_amount_0" class="text mission-right single"></div>
<div id="mission_reward_0" class="text gold mission-right single"></div>
<div id="mission_owned_0" class="text muted mission-right single"></div>
<div id="mission_activate_0" class="button">Activate</div>
<div id="mission_track_0" class="track"></div>
<div id="mission_fill_0" class="mission-fill"></div>
<div id="mission_row_1" class="row"></div>
<div id="mission_name_1" class="heading single"></div>
<div id="mission_desc_1" class="bodycopy"></div>
<div id="mission_meta_1" class="text muted mission-right single"></div>
<div id="mission_amount_1" class="text mission-right single"></div>
<div id="mission_reward_1" class="text gold mission-right single"></div>
<div id="mission_owned_1" class="text muted mission-right single"></div>
<div id="mission_activate_1" class="button">Activate</div>
<div id="mission_track_1" class="track"></div>
<div id="mission_fill_1" class="mission-fill"></div>
<div id="mission_row_2" class="row"></div>
<div id="mission_name_2" class="heading single"></div>
<div id="mission_desc_2" class="bodycopy"></div>
<div id="mission_meta_2" class="text muted mission-right single"></div>
<div id="mission_amount_2" class="text mission-right single"></div>
<div id="mission_reward_2" class="text gold mission-right single"></div>
<div id="mission_owned_2" class="text muted mission-right single"></div>
<div id="mission_activate_2" class="button">Activate</div>
<div id="mission_track_2" class="track"></div>
<div id="mission_fill_2" class="mission-fill"></div>
<div id="mission_row_3" class="row"></div>
<div id="mission_name_3" class="heading single"></div>
<div id="mission_desc_3" class="bodycopy"></div>
<div id="mission_meta_3" class="text muted mission-right single"></div>
<div id="mission_amount_3" class="text mission-right single"></div>
<div id="mission_reward_3" class="text gold mission-right single"></div>
<div id="mission_owned_3" class="text muted mission-right single"></div>
<div id="mission_activate_3" class="button">Activate</div>
<div id="mission_track_3" class="track"></div>
<div id="mission_fill_3" class="mission-fill"></div>
<div id="mission_prev" class="button">Previous</div>
<div id="mission_next" class="button">Next</div>
<div id="mission_page" class="text muted single" style="left:130px;top:469px;width:530px;height:22px;text-align:center;"></div>
</div>
<div id="skills" class="view">
<div id="skills_panel" class="card"></div>
<div id="skills_empty" class="empty" style="left:19px;top:289px;width:742px;height:30px;">The clan has no skills yet.</div>
<div id="skill_row_0" class="row"></div>
<div id="skill_icon_0" class="card"></div>
<div id="skill_name_0" class="heading"></div>
<div id="skill_meta_0" class="text muted"></div>
)CLAN_RML";
        result += R"CLAN_RML(<div id="skill_row_1" class="row"></div>
<div id="skill_icon_1" class="card"></div>
<div id="skill_name_1" class="heading"></div>
<div id="skill_meta_1" class="text muted"></div>
<div id="skill_row_2" class="row"></div>
<div id="skill_icon_2" class="card"></div>
<div id="skill_name_2" class="heading"></div>
<div id="skill_meta_2" class="text muted"></div>
<div id="skill_row_3" class="row"></div>
<div id="skill_icon_3" class="card"></div>
<div id="skill_name_3" class="heading"></div>
<div id="skill_meta_3" class="text muted"></div>
<div id="skill_row_4" class="row"></div>
<div id="skill_icon_4" class="card"></div>
<div id="skill_name_4" class="heading"></div>
<div id="skill_meta_4" class="text muted"></div>
<div id="skill_row_5" class="row"></div>
<div id="skill_icon_5" class="card"></div>
<div id="skill_name_5" class="heading"></div>
<div id="skill_meta_5" class="text muted"></div>
<div id="skill_row_6" class="row"></div>
<div id="skill_icon_6" class="card"></div>
<div id="skill_name_6" class="heading"></div>
<div id="skill_meta_6" class="text muted"></div>
<div id="skill_up" class="button scroll-button">&#9650;</div>
<div id="skill_track" class="track"></div>
<div id="skill_thumb" class="thumb"></div>
<div id="skill_down" class="button scroll-button">&#9660;</div>
)CLAN_RML";
        result += R"CLAN_RML(<div id="stat_nav_0" class="button"></div>
<div id="stat_nav_1" class="button"></div>
<div id="stat_nav_2" class="button"></div>
<div id="stat_nav_3" class="button"></div>
<div id="stat_content">
<div id="stat_list">
<div id="stat_left" class="card" style="left:19px;top:163px;width:416px;height:299px;"></div>
<div id="stat_empty" class="empty" style="left:25px;top:273px;width:404px;height:65px;"></div>
<div id="stat_row_0" class="row"></div>
<div id="stat_icon_0" class="card"></div>
<div id="stat_name_0" class="heading single"></div>
<div id="stat_meta_0" class="text muted single"></div>
<div id="stat_row_1" class="row"></div>
<div id="stat_icon_1" class="card"></div>
<div id="stat_name_1" class="heading single"></div>
<div id="stat_meta_1" class="text muted single"></div>
<div id="stat_row_2" class="row"></div>
<div id="stat_icon_2" class="card"></div>
<div id="stat_name_2" class="heading single"></div>
<div id="stat_meta_2" class="text muted single"></div>
<div id="stat_row_3" class="row"></div>
<div id="stat_icon_3" class="card"></div>
<div id="stat_name_3" class="heading single"></div>
<div id="stat_meta_3" class="text muted single"></div>
<div id="stat_row_4" class="row"></div>
<div id="stat_icon_4" class="card"></div>
<div id="stat_name_4" class="heading single"></div>
<div id="stat_meta_4" class="text muted single"></div>
<div id="stat_detail">
<div class="card" style="left:453px;top:163px;width:313px;height:334px;"></div>
<div class="card" style="left:467px;top:179px;width:46px;height:46px;"></div>
<div id="stat_detail_name" class="heading single"></div>
<div id="stat_detail_level" class="text muted"></div>
<div id="stat_reward" class="heading green" style="left:467px;top:237px;width:294px;height:24px;"></div>
<div id="stat_description" class="bodycopy" style="left:467px;top:266px;width:292px;height:68px;"></div>
<div class="rule" style="left:467px;top:335px;width:294px;height:1px;"></div>
<div id="stat_next_reward" class="heading" style="left:467px;top:344px;width:292px;height:23px;"></div>
<div id="stat_material" class="bodycopy" style="left:467px;top:370px;width:292px;height:39px;"></div>
<div id="stat_price" class="text gold major" style="left:467px;top:416px;width:292px;height:25px;"></div>
<div id="stat_buy" class="button primary"></div>
<div id="stat_upgrade_note" class="text muted"></div>
<div id="stat_progress_track" class="mission-track card"></div>
<div id="stat_progress_fill" class="mission-fill"></div>
<div id="stat_contribute" class="button primary"></div>
</div></div>
<div id="stat_history"><div id="stat_hist_empty" class="empty" style="left:25px;top:275px;width:733px;height:30px;"></div>
<div id="stat_hist_row_0" class="row"></div>
<div id="stat_hist_actor_0" class="heading single"></div>
<div id="stat_hist_skill_0" class="text single"></div>
<div id="stat_hist_date_0" class="text muted single"></div>
<div id="stat_hist_amount_0" class="text gold single"></div>
<div id="stat_hist_row_1" class="row"></div>
<div id="stat_hist_actor_1" class="heading single"></div>
<div id="stat_hist_skill_1" class="text single"></div>
<div id="stat_hist_date_1" class="text muted single"></div>
<div id="stat_hist_amount_1" class="text gold single"></div>
<div id="stat_hist_row_2" class="row"></div>
<div id="stat_hist_actor_2" class="heading single"></div>
<div id="stat_hist_skill_2" class="text single"></div>
<div id="stat_hist_date_2" class="text muted single"></div>
<div id="stat_hist_amount_2" class="text gold single"></div>
<div id="stat_hist_row_3" class="row"></div>
<div id="stat_hist_actor_3" class="heading single"></div>
<div id="stat_hist_skill_3" class="text single"></div>
<div id="stat_hist_date_3" class="text muted single"></div>
<div id="stat_hist_amount_3" class="text gold single"></div>
<div id="stat_hist_row_4" class="row"></div>
<div id="stat_hist_actor_4" class="heading single"></div>
<div id="stat_hist_skill_4" class="text single"></div>
<div id="stat_hist_date_4" class="text muted single"></div>
<div id="stat_hist_amount_4" class="text gold single"></div>
<div id="stat_hist_row_5" class="row"></div>
<div id="stat_hist_actor_5" class="heading single"></div>
<div id="stat_hist_skill_5" class="text single"></div>
<div id="stat_hist_date_5" class="text muted single"></div>
<div id="stat_hist_amount_5" class="text gold single"></div>
<div id="stat_hist_row_6" class="row"></div>
<div id="stat_hist_actor_6" class="heading single"></div>
<div id="stat_hist_skill_6" class="text single"></div>
<div id="stat_hist_date_6" class="text muted single"></div>
<div id="stat_hist_amount_6" class="text gold single"></div>
<div id="stat_hist_row_7" class="row"></div>
<div id="stat_hist_actor_7" class="heading single"></div>
<div id="stat_hist_skill_7" class="text single"></div>
<div id="stat_hist_date_7" class="text muted single"></div>
<div id="stat_hist_amount_7" class="text gold single"></div>
</div>
<div id="stat_prev" class="button">Previous</div>
<div id="stat_next" class="button">Next</div>
<div id="stat_page" class="text muted" style="left:113px;top:476px;width:233px;height:20px;text-align:center;"></div>
<div id="stat_status" class="text muted" style="left:20px;top:499px;width:747px;height:13px;font-size:12px;line-height:13px;"></div>
</div>
)CLAN_RML";
        result += R"CLAN_RML(</div>
<div id="permissions" class="view">
<div id="perm_panel" class="card" style="left:11px;top:123px;width:766px;height:378px;"></div>
<div id="perm_label" class="heading" style="left:23px;top:134px;width:740px;height:22px;">Rank permissions</div>
<div id="perm_note" class="text muted" style="left:23px;top:158px;width:740px;height:20px;"></div>
<div id="perm_action" class="text gold" style="left:23px;top:181px;width:168px;height:20px;">Action</div>
<div id="perm_rank_1" class="text gold single perm-heading" style="left:193px;top:181px;width:85px;height:18px;">Junior</div>
<div id="perm_rank_2" class="text gold single perm-heading" style="left:283px;top:181px;width:85px;height:18px;">Senior</div>
<div id="perm_rank_3" class="text gold single perm-heading" style="left:373px;top:181px;width:85px;height:18px;">Lander</div>
<div id="perm_rank_4" class="text gold single perm-heading" style="left:463px;top:181px;width:85px;height:18px;">Commander</div>
<div id="perm_rank_5" class="text gold single perm-heading" style="left:553px;top:181px;width:85px;height:18px;">Sub Master</div>
<div id="perm_rank_6" class="text gold single perm-heading" style="left:643px;top:181px;width:85px;height:18px;">Master</div>
<div class="row" style="left:20px;top:202px;width:749px;height:31px;"></div>
<div id="perm_name_0" class="text single" style="left:27px;top:209px;width:177px;height:21px;">Invite to clan</div>
<div id="perm_0_1" class="perm" style="left:221px;top:205px;width:27px;height:23px;"></div>
<div id="perm_0_2" class="perm" style="left:311px;top:205px;width:27px;height:23px;"></div>
<div id="perm_0_3" class="perm" style="left:401px;top:205px;width:27px;height:23px;"></div>
<div id="perm_0_4" class="perm" style="left:491px;top:205px;width:27px;height:23px;"></div>
<div id="perm_0_5" class="perm" style="left:581px;top:205px;width:27px;height:23px;"></div>
<div id="perm_0_6" class="perm" style="left:671px;top:205px;width:27px;height:23px;"></div>
<div class="row alt" style="left:20px;top:236px;width:749px;height:31px;"></div>
<div id="perm_name_1" class="text single" style="left:27px;top:243px;width:177px;height:21px;">Kick</div>
<div id="perm_1_1" class="perm" style="left:221px;top:239px;width:27px;height:23px;"></div>
<div id="perm_1_2" class="perm" style="left:311px;top:239px;width:27px;height:23px;"></div>
<div id="perm_1_3" class="perm" style="left:401px;top:239px;width:27px;height:23px;"></div>
<div id="perm_1_4" class="perm" style="left:491px;top:239px;width:27px;height:23px;"></div>
<div id="perm_1_5" class="perm" style="left:581px;top:239px;width:27px;height:23px;"></div>
<div id="perm_1_6" class="perm" style="left:671px;top:239px;width:27px;height:23px;"></div>
<div class="row" style="left:20px;top:270px;width:749px;height:31px;"></div>
<div id="perm_name_2" class="text single" style="left:27px;top:277px;width:177px;height:21px;">Promote</div>
<div id="perm_2_1" class="perm" style="left:221px;top:273px;width:27px;height:23px;"></div>
<div id="perm_2_2" class="perm" style="left:311px;top:273px;width:27px;height:23px;"></div>
<div id="perm_2_3" class="perm" style="left:401px;top:273px;width:27px;height:23px;"></div>
<div id="perm_2_4" class="perm" style="left:491px;top:273px;width:27px;height:23px;"></div>
<div id="perm_2_5" class="perm" style="left:581px;top:273px;width:27px;height:23px;"></div>
<div id="perm_2_6" class="perm" style="left:671px;top:273px;width:27px;height:23px;"></div>
<div class="row alt" style="left:20px;top:304px;width:749px;height:31px;"></div>
<div id="perm_name_3" class="text single" style="left:27px;top:311px;width:177px;height:21px;">Demote</div>
<div id="perm_3_1" class="perm" style="left:221px;top:307px;width:27px;height:23px;"></div>
<div id="perm_3_2" class="perm" style="left:311px;top:307px;width:27px;height:23px;"></div>
<div id="perm_3_3" class="perm" style="left:401px;top:307px;width:27px;height:23px;"></div>
<div id="perm_3_4" class="perm" style="left:491px;top:307px;width:27px;height:23px;"></div>
<div id="perm_3_5" class="perm" style="left:581px;top:307px;width:27px;height:23px;"></div>
<div id="perm_3_6" class="perm" style="left:671px;top:307px;width:27px;height:23px;"></div>
<div class="row" style="left:20px;top:338px;width:749px;height:31px;"></div>
<div id="perm_name_4" class="text single" style="left:27px;top:345px;width:177px;height:21px;">Edit slogan / notice</div>
<div id="perm_4_1" class="perm" style="left:221px;top:341px;width:27px;height:23px;"></div>
<div id="perm_4_2" class="perm" style="left:311px;top:341px;width:27px;height:23px;"></div>
<div id="perm_4_3" class="perm" style="left:401px;top:341px;width:27px;height:23px;"></div>
<div id="perm_4_4" class="perm" style="left:491px;top:341px;width:27px;height:23px;"></div>
<div id="perm_4_5" class="perm" style="left:581px;top:341px;width:27px;height:23px;"></div>
<div id="perm_4_6" class="perm" style="left:671px;top:341px;width:27px;height:23px;"></div>
<div class="row alt" style="left:20px;top:372px;width:749px;height:31px;"></div>
<div id="perm_name_5" class="text single" style="left:27px;top:379px;width:177px;height:21px;">Change clan mark</div>
<div id="perm_5_1" class="perm" style="left:221px;top:375px;width:27px;height:23px;"></div>
<div id="perm_5_2" class="perm" style="left:311px;top:375px;width:27px;height:23px;"></div>
<div id="perm_5_3" class="perm" style="left:401px;top:375px;width:27px;height:23px;"></div>
<div id="perm_5_4" class="perm" style="left:491px;top:375px;width:27px;height:23px;"></div>
<div id="perm_5_5" class="perm" style="left:581px;top:375px;width:27px;height:23px;"></div>
<div id="perm_5_6" class="perm" style="left:671px;top:375px;width:27px;height:23px;"></div>
<div class="row" style="left:20px;top:406px;width:749px;height:31px;"></div>
<div id="perm_name_6" class="text single" style="left:27px;top:413px;width:177px;height:21px;">Start missions</div>
<div id="perm_6_1" class="perm" style="left:221px;top:409px;width:27px;height:23px;"></div>
<div id="perm_6_2" class="perm" style="left:311px;top:409px;width:27px;height:23px;"></div>
<div id="perm_6_3" class="perm" style="left:401px;top:409px;width:27px;height:23px;"></div>
<div id="perm_6_4" class="perm" style="left:491px;top:409px;width:27px;height:23px;"></div>
<div id="perm_6_5" class="perm" style="left:581px;top:409px;width:27px;height:23px;"></div>
<div id="perm_6_6" class="perm" style="left:671px;top:409px;width:27px;height:23px;"></div>
<div class="row alt" style="left:20px;top:440px;width:749px;height:31px;"></div>
<div id="perm_name_7" class="text single" style="left:27px;top:447px;width:177px;height:21px;">Buy clan skills</div>
<div id="perm_7_1" class="perm" style="left:221px;top:443px;width:27px;height:23px;"></div>
<div id="perm_7_2" class="perm" style="left:311px;top:443px;width:27px;height:23px;"></div>
<div id="perm_7_3" class="perm" style="left:401px;top:443px;width:27px;height:23px;"></div>
<div id="perm_7_4" class="perm" style="left:491px;top:443px;width:27px;height:23px;"></div>
<div id="perm_7_5" class="perm" style="left:581px;top:443px;width:27px;height:23px;"></div>
<div id="perm_7_6" class="perm" style="left:671px;top:443px;width:27px;height:23px;"></div>
<div class="text muted" style="left:23px;top:486px;width:740px;height:17px;font-size:12px;">Master rights are permanent. Members can only manage lower ranks.</div>
</div>
<div id="no_clan" class="empty" style="left:11px;top:283px;width:766px;height:26px;">You are not in a clan.</div>
<div id="editor" class="view">
<div id="edit_overlay" class=""></div>
<div id="edit_title" class="heading" style="left:23px;top:136px;width:742px;height:22px;"></div>
<div id="edit_field" class="field"></div>
<div id="edit_hint" class="text muted" style="left:23px;top:419px;width:742px;height:21px;"></div>
<div id="save_text" class="button primary">Save</div>
<div id="cancel_text" class="button">Cancel</div>
</div>
</div>
</body>
</rml>
)CLAN_RML";
        return result;
    }
}
