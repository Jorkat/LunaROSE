#pragma once
#include <string>
namespace LunaRmlOptions { inline std::string FallbackDocument() { std::string doc;
doc += R"OPT_RML(<rml><head><title>Game Options</title><link type="text/rcss" href="../RCSS/theme.rcss" /><style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel { position: absolute; width: 628px; height: 438px; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0; color: #d7e2ee; }
.page { position: absolute; left: 0; top: 0; width: 628px; height: 438px; overflow: visible; display: none; }
.caption { position: absolute; font-size: 19px; line-height: 30px; font-weight: bold; color: #f0d483; }
.sidebar { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
.section { position: absolute; font-size: 18px; font-weight: bold; line-height: 26px; color: #f0d483; }
.label { position: absolute; font-size: 14px; font-weight: bold; line-height: 22px; color: #d7e2ee; overflow: hidden; }
.muted, .nav-sub, .center-muted { position: absolute; font-size: 12px; line-height: 17px; color: #a6b8cf; overflow: hidden; }
.nav-sub { font-size: 11px; }
.center-muted { text-align: center; }
.rule { position: absolute; background-color: #455773; }
.gold-rule { position: absolute; background-color: #a68a55; }
.opt-button { position: absolute; border-width: 1px; border-color: #6d849e; background-color: #2e405b; color: #d7e2ee; font-size: 13px; text-align: center; overflow: hidden; }
.opt-button.is-active { color: #f0d483; background-color: #48566b; border-color: #e6ba64; font-weight: bold; }
.opt-button.is-hover { color: #f0d483; border-color: #e6ba64; background-color: #455a78; }
.opt-button.is-pressed { background-color: #806334; border-color: #e6ba64; color: #ffffff; }
.opt-button.is-disabled { background-color: #202a40; border-color: #455773; color: #6b7b91; }
.nav { text-align: left; font-size: 14px; line-height: 27px; padding-left: 9px; }
.nav.is-active { background-color: #394b67; }
.choice, .drop-item { text-align: left; padding-left: 9px; }
.primary { color: #f0d483; font-weight: bold; border-color: #a68a55; }
.opt-select { color: #d7e2ee; background-color: #131d30; }
#close { color: #f0d483; }
.value { position: absolute; color: #f0d483; font-size: 14px; font-weight: bold; text-align: right; line-height: 22px; }
.track { position: absolute; background-color: #101927; border-width: 1px; border-color: #455773; }
.fill { position: absolute; background-color: #e6ba64; }
.knob { position: absolute; background-color: #e1cc91; border-width: 1px; border-color: #a68a55; }
.popup { position: absolute; background-color: #131d30; border-width: 1px; border-color: #a68a55; }
</style></head><body><div id="panel">
<div class="caption" style="left:11px; top:3px; width:565px; height:30px;">Game Options</div>
<div id="close" class="opt-button" style="left:594px; top:7px; width:22px; height:22px;line-height:22px;">X</div>
<div class="gold-rule" style="left:11px; top:35px; width:606px; height:1px;"></div>
<div class="sidebar" style="left:11px; top:47px; width:158px; height:330px;"></div>
<div class="rule" style="left:177px; top:45px; width:1px; height:333px;"></div>
<div id="nav_0" class="opt-button nav" style="left:15px; top:51px; width:139px; height:47px;line-height:27px;">Display</div>
<div id="nav_sub_0" class="nav-sub" style="left:25px; top:78px; width:129px; height:17px;">Screen &amp; window</div>
<div id="nav_1" class="opt-button nav" style="left:15px; top:104px; width:139px; height:47px;line-height:27px;">Graphics</div>
<div id="nav_sub_1" class="nav-sub" style="left:25px; top:131px; width:129px; height:17px;">Quality &amp; effects</div>
<div id="nav_2" class="opt-button nav" style="left:15px; top:157px; width:139px; height:47px;line-height:27px;">Audio</div>
<div id="nav_sub_2" class="nav-sub" style="left:25px; top:184px; width:129px; height:17px;">Music &amp; effects</div>
<div id="nav_3" class="opt-button nav" style="left:15px; top:210px; width:139px; height:47px;line-height:27px;">Gameplay</div>
<div id="nav_sub_3" class="nav-sub" style="left:25px; top:237px; width:129px; height:17px;">Targeting &amp; names</div>
<div id="nav_4" class="opt-button nav" style="left:15px; top:263px; width:139px; height:47px;line-height:27px;">Social</div>
<div id="nav_sub_4" class="nav-sub" style="left:25px; top:290px; width:129px; height:17px;">Incoming requests</div>
<div id="nav_5" class="opt-button nav" style="left:15px; top:316px; width:139px; height:47px;line-height:27px;">Chat</div>
<div id="nav_sub_5" class="nav-sub" style="left:25px; top:343px; width:129px; height:17px;">Keyboard input</div>
<div class="gold-rule" style="left:11px; top:386px; width:606px; height:1px;"></div>
<div id="reset_ui" class="opt-button" style="left:11px; top:397px; width:149px; height:29px;line-height:29px;">Reset UI positions</div>
<div id="cancel" class="opt-button" style="left:386px; top:397px; width:97px; height:29px;line-height:29px;">Cancel</div>
<div id="save" class="opt-button primary" style="left:492px; top:397px; width:124px; height:29px;line-height:29px;">Save &amp; Close</div>
<div class="muted" style="left:175px; top:403px; width:203px; height:21px;">Changes apply on save.</div>
<div id="page_0" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Display</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Choose a supported resolution and display mode.</div>
<div class="rule" style="left:186px; top:159px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:111px; width:215px; height:22px;">Resolution</div>
<div class="muted" style="left:186px; top:134px; width:215px; height:21px;">Screen size and color depth</div>
<div id="resolution" class="opt-button opt-select" style="left:414px; top:117px; width:192px; height:29px;line-height:29px;"></div>
<div class="rule" style="left:186px; top:220px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:172px; width:215px; height:22px;">Refresh rate</div>
<div class="muted" style="left:186px; top:195px; width:215px; height:21px;">Available for this resolution</div>
<div id="frequency" class="opt-button opt-select" style="left:414px; top:178px; width:192px; height:29px;line-height:29px;"></div>
<div class="rule" style="left:186px; top:281px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:233px; width:215px; height:22px;">Display mode</div>
<div class="muted" style="left:186px; top:256px; width:215px; height:21px;">Windowed or fullscreen</div>
<div id="screen_a" class="opt-button" style="left:414px; top:239px; width:89px; height:29px;line-height:29px;">Windowed</div>
<div id="screen_b" class="opt-button" style="left:511px; top:239px; width:95px; height:29px;line-height:29px;">Fullscreen</div>
</div>
<div id="page_1" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Graphics</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Balance visual quality and performance.</div>
<div class="label" style="left:186px; top:107px; width:300px; height:22px;">Graphics quality</div>
<div id="quality_value" class="value" style="left:498px; top:107px; width:110px; height:22px;"></div>
<div class="muted" style="left:186px; top:131px; width:420px; height:21px;">Performance on the left, quality on the right.</div>
<div id="quality_track" class="track" style="left:186px; top:165px; width:422px; height:7px;"></div>
<div id="quality_fill" class="fill" style="left:186px; top:165px; width:0px; height:7px;"></div>
<div id="quality_knob" class="knob" style="left:181px; top:157px; width:12px; height:23px;"></div>
<div class="rule" style="left:186px; top:194px; width:422px; height:1px;"></div>
<div class="rule" style="left:186px; top:265px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:217px; width:215px; height:22px;">Background rendering</div>
)OPT_RML";
doc += R"OPT_RML(<div class="muted" style="left:186px; top:240px; width:215px; height:21px;">Render while the game is inactive</div>
<div id="background_a" class="opt-button" style="left:414px; top:223px; width:89px; height:29px;line-height:29px;">Off</div>
<div id="background_b" class="opt-button" style="left:511px; top:223px; width:95px; height:29px;line-height:29px;">On</div>
</div>
<div id="page_2" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Audio</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Adjust music and sound effects independently.</div>
<div class="label" style="left:186px; top:110px; width:300px; height:22px;">Music volume</div>
<div id="music_value" class="value" style="left:498px; top:110px; width:110px; height:22px;"></div>
<div class="muted" style="left:186px; top:134px; width:420px; height:21px;">Background music (BGM)</div>
<div id="music_track" class="track" style="left:186px; top:168px; width:422px; height:7px;"></div>
<div id="music_fill" class="fill" style="left:186px; top:168px; width:0px; height:7px;"></div>
<div id="music_knob" class="knob" style="left:181px; top:160px; width:12px; height:23px;"></div>
<div class="rule" style="left:186px; top:197px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:224px; width:300px; height:22px;">Sound effects volume</div>
<div id="effects_value" class="value" style="left:498px; top:224px; width:110px; height:22px;"></div>
<div class="muted" style="left:186px; top:248px; width:420px; height:21px;">Game sound effects (SE)</div>
<div id="effects_track" class="track" style="left:186px; top:282px; width:422px; height:7px;"></div>
<div id="effects_fill" class="fill" style="left:186px; top:282px; width:0px; height:7px;"></div>
<div id="effects_knob" class="knob" style="left:181px; top:274px; width:12px; height:23px;"></div>
<div class="rule" style="left:186px; top:311px; width:422px; height:1px;"></div>
<div class="muted" style="left:186px; top:339px; width:422px; height:21px;">Volumes preview live. Cancel restores saved volumes.</div>
</div>
<div id="page_3" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Gameplay</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Choose how you target and what names are visible.</div>
<div class="label" style="left:186px; top:110px; width:422px; height:22px;">Targeting</div>
<div id="target_a" class="opt-button choice" style="left:186px; top:138px; width:411px; height:38px;line-height:38px;">Single click: Target  |  Double click: Attack</div>
<div id="target_b" class="opt-button choice" style="left:186px; top:184px; width:411px; height:38px;line-height:38px;">Single click: Target and Attack</div>
<div class="rule" style="left:186px; top:289px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:241px; width:215px; height:22px;">Other player names</div>
<div class="muted" style="left:186px; top:264px; width:215px; height:21px;">Display names above other players</div>
<div id="pc_a" class="opt-button" style="left:414px; top:247px; width:89px; height:29px;line-height:29px;">Hide</div>
<div id="pc_b" class="opt-button" style="left:511px; top:247px; width:95px; height:29px;line-height:29px;">Show</div>
<div class="rule" style="left:186px; top:350px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:302px; width:215px; height:22px;">NPC names</div>
<div class="muted" style="left:186px; top:325px; width:215px; height:21px;">Display names above NPCs</div>
<div id="npc_a" class="opt-button" style="left:414px; top:308px; width:89px; height:29px;line-height:29px;">Hide</div>
<div id="npc_b" class="opt-button" style="left:511px; top:308px; width:95px; height:29px;line-height:29px;">Show</div>
</div>
<div id="page_4" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Social</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Control which incoming requests you accept.</div>
<div class="rule" style="left:186px; top:155px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:107px; width:215px; height:22px;">Whispers</div>
<div class="muted" style="left:186px; top:130px; width:215px; height:21px;">Private chat messages</div>
<div id="request_0_a" class="opt-button" style="left:414px; top:113px; width:89px; height:29px;line-height:29px;">Accept</div>
<div id="request_0_b" class="opt-button" style="left:511px; top:113px; width:95px; height:29px;line-height:29px;">Reject</div>
<div class="rule" style="left:186px; top:208px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:160px; width:215px; height:22px;">Friend requests</div>
<div class="muted" style="left:186px; top:183px; width:215px; height:21px;">Add friend invitations</div>
<div id="request_1_a" class="opt-button" style="left:414px; top:166px; width:89px; height:29px;line-height:29px;">Accept</div>
<div id="request_1_b" class="opt-button" style="left:511px; top:166px; width:95px; height:29px;line-height:29px;">Reject</div>
<div class="rule" style="left:186px; top:261px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:213px; width:215px; height:22px;">Trade requests</div>
<div class="muted" style="left:186px; top:236px; width:215px; height:21px;">Item exchange invitations</div>
<div id="request_2_a" class="opt-button" style="left:414px; top:219px; width:89px; height:29px;line-height:29px;">Accept</div>
<div id="request_2_b" class="opt-button" style="left:511px; top:219px; width:95px; height:29px;line-height:29px;">Reject</div>
<div class="rule" style="left:186px; top:314px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:266px; width:215px; height:22px;">Party requests</div>
<div class="muted" style="left:186px; top:289px; width:215px; height:21px;">Party invitations</div>
<div id="request_3_a" class="opt-button" style="left:414px; top:272px; width:89px; height:29px;line-height:29px;">Accept</div>
<div id="request_3_b" class="opt-button" style="left:511px; top:272px; width:95px; height:29px;line-height:29px;">Reject</div>
<div class="rule" style="left:186px; top:367px; width:422px; height:1px;"></div>
<div class="label" style="left:186px; top:319px; width:215px; height:22px;">Messenger</div>
<div class="muted" style="left:186px; top:342px; width:215px; height:21px;">Messenger requests</div>
<div id="request_4_a" class="opt-button" style="left:414px; top:325px; width:89px; height:29px;line-height:29px;">Accept</div>
<div id="request_4_b" class="opt-button" style="left:511px; top:325px; width:95px; height:29px;line-height:29px;">Reject</div>
</div>
<div id="page_5" class="page">
<div class="section" style="left:186px; top:49px; width:423px; height:26px;">Chat</div>
<div class="muted" style="left:186px; top:78px; width:425px; height:24px;">Choose how keyboard input enters the chat box.</div>
<div class="label" style="left:186px; top:113px; width:422px; height:22px;">Chat input mode</div>
<div id="chat_a" class="opt-button choice" style="left:186px; top:145px; width:411px; height:36px;line-height:36px;">Enter Chat Mode</div>
<div class="muted" style="left:196px; top:188px; width:410px; height:21px;">Press Enter to focus the chat box.</div>
<div id="chat_b" class="opt-button choice" style="left:186px; top:235px; width:411px; height:36px;line-height:36px;">Normal Chat Mode</div>
<div class="muted" style="left:196px; top:278px; width:410px; height:21px;">Chat input is automatically focused.</div>
</div>
<div id="dropdown" class="page">
<div class="popup" style="left:290px; top:102px; width:326px; height:274px;"></div>
<div id="drop_title" class="section" style="left:300px; top:110px; width:305px; height:23px;"></div>
<div id="drop_0" class="opt-button drop-item" style="left:299px; top:139px; width:296px; height:27px;line-height:27px;"></div>
)OPT_RML";
doc += R"OPT_RML(<div id="drop_1" class="opt-button drop-item" style="left:299px; top:171px; width:296px; height:27px;line-height:27px;"></div>
<div id="drop_2" class="opt-button drop-item" style="left:299px; top:203px; width:296px; height:27px;line-height:27px;"></div>
<div id="drop_3" class="opt-button drop-item" style="left:299px; top:235px; width:296px; height:27px;line-height:27px;"></div>
<div id="drop_4" class="opt-button drop-item" style="left:299px; top:267px; width:296px; height:27px;line-height:27px;"></div>
<div id="drop_5" class="opt-button drop-item" style="left:299px; top:299px; width:296px; height:27px;line-height:27px;"></div>
<div id="drop_up" class="opt-button" style="left:299px; top:338px; width:51px; height:26px;line-height:26px;">Up</div>
<div id="drop_down" class="opt-button" style="left:553px; top:338px; width:51px; height:26px;line-height:26px;">Down</div>
<div id="drop_count" class="center-muted" style="left:362px; top:341px; width:181px; height:22px;"></div>
</div></div></body></rml>
)OPT_RML";
return doc; } }
