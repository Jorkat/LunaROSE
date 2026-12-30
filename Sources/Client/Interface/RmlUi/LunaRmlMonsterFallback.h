#pragma once
#include <string>
namespace LunaRmlMonster { inline std::string FallbackDocument() { std::string doc;
doc += R"MON_RML(<rml><head><title>Monster Database</title><link type="text/rcss" href="../RCSS/theme.rcss" /><style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel { position: absolute; width: 628px; height: 438px; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; color: #d7e2ee; }
.caption { position: absolute; color: #f0d483; font-size: 19px; line-height: 30px; font-weight: bold; }
.gold-rule { position: absolute; background-color: #a68a55; }
.rule { position: absolute; background-color: #455773; }
.button { position: absolute; border-width: 1px; border-color: #6d849e; background-color: #394b67; color: #d7e2ee; text-align: center; font-size: 12px; }
.button.is-hover { border-color: #e6ba64; color: #f0d483; background-color: #506685; }
.button.is-pressed { background-color: #806334; border-color: #e6ba64; }
.button.is-disabled { background-color: #202a40; color: #69798f; border-color: #455773; }
#close { color: #f0d483; }
#list_up, #list_down, #drop_up, #drop_down { font-size: 10px; }
.frame, .search { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
.search.is-focus { border-color: #e6ba64; }
.label { position: absolute; font-size: 13px; font-weight: bold; color: #d7e2ee; line-height: 21px; }
.muted { position: absolute; font-size: 12px; color: #a6b8cf; line-height: 20px; overflow: hidden; }
#search_hint { font-size: 12px; }
.center { text-align: center; }
.right { text-align: right; }
.monster-row { position: absolute; border-width: 1px; border-color: #28374e; background-color: #192437; }
.monster-row.is-hover { background-color: #2a3c55; border-color: #a68a55; }
.monster-row.is-active { background-color: #394b67; border-color: #e6ba64; }
.name { position: absolute; font-size: 12px; line-height: 20px; color: #d7e2ee; overflow: hidden; white-space: nowrap; }
.name.is-active { color: #f0d483; font-weight: bold; }
.level { position: absolute; font-size: 12px; line-height: 20px; color: #a6b8cf; text-align: right; }
.level.is-active { color: #f0d483; }
.monster-title { position: absolute; font-size: 18px; font-weight: bold; line-height: 29px; color: #f0d483; overflow: hidden; white-space: nowrap; }
.section { position: absolute; font-size: 14px; font-weight: bold; line-height: 24px; color: #f0d483; }
.stat-label { position: absolute; font-size: 12px; line-height: 22px; color: #a6b8cf; }
.stat-value { position: absolute; font-size: 13px; font-weight: bold; line-height: 22px; text-align: right; color: #e1e9f2; overflow: hidden; }
.item { position: absolute; background-color: #202a40; border-width: 1px; border-color: #455773; }
.item.has-item { border-color: #a68a55; }
.item.is-hover { border-color: #f0d483; background-color: #394b67; }
.scroll-track { position: absolute; background-color: #101927; border-width: 1px; border-color: #394b67; }
.scroll-thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
.scroll-thumb.is-hover { background-color: #506685; border-color: #f0d483; }
</style></head><body><div id="panel">
<div id="caption" class="caption" style="left:11px; top:3px; width:565px; height:30px;">Monster Database</div>
<div id="close" class="button" style="left:594px; top:7px; width:22px; height:22px;line-height:22px;">X</div>
<div class="gold-rule" style="left:11px; top:35px; width:606px; height:1px;"></div>
<div class="rule" style="left:224px; top:45px; width:1px; height:382px;"></div>
<div id="search_bg" class="search" style="left:11px; top:48px; width:205px; height:30px;"></div>
<div id="search_hint" class="muted" style="left:19px; top:54px; width:164px; height:22px;">Search name or ID</div>
<div id="clear" class="button" style="left:190px; top:52px; width:22px; height:22px;line-height:22px;">X</div>
<div class="label" style="left:13px; top:83px; width:130px; height:21px;">Monster</div>
<div class="muted right" style="left:151px; top:83px; width:48px; height:21px;">Level</div>
<div id="list_bg" class="frame" style="left:11px; top:106px; width:205px; height:296px;"></div>
<div id="row_0" class="monster-row" style="left:12px; top:107px; width:186px; height:24px;"></div>
<div id="name_0" class="name" style="left:18px; top:110px; width:136px; height:20px;"></div>
<div id="level_0" class="level" style="left:155px; top:110px; width:39px; height:20px;"></div>
<div id="row_1" class="monster-row" style="left:12px; top:134px; width:186px; height:24px;"></div>
<div id="name_1" class="name" style="left:18px; top:137px; width:136px; height:20px;"></div>
<div id="level_1" class="level" style="left:155px; top:137px; width:39px; height:20px;"></div>
<div id="row_2" class="monster-row" style="left:12px; top:161px; width:186px; height:24px;"></div>
<div id="name_2" class="name" style="left:18px; top:164px; width:136px; height:20px;"></div>
<div id="level_2" class="level" style="left:155px; top:164px; width:39px; height:20px;"></div>
<div id="row_3" class="monster-row" style="left:12px; top:188px; width:186px; height:24px;"></div>
<div id="name_3" class="name" style="left:18px; top:191px; width:136px; height:20px;"></div>
<div id="level_3" class="level" style="left:155px; top:191px; width:39px; height:20px;"></div>
<div id="row_4" class="monster-row" style="left:12px; top:215px; width:186px; height:24px;"></div>
<div id="name_4" class="name" style="left:18px; top:218px; width:136px; height:20px;"></div>
<div id="level_4" class="level" style="left:155px; top:218px; width:39px; height:20px;"></div>
<div id="row_5" class="monster-row" style="left:12px; top:242px; width:186px; height:24px;"></div>
<div id="name_5" class="name" style="left:18px; top:245px; width:136px; height:20px;"></div>
<div id="level_5" class="level" style="left:155px; top:245px; width:39px; height:20px;"></div>
<div id="row_6" class="monster-row" style="left:12px; top:269px; width:186px; height:24px;"></div>
<div id="name_6" class="name" style="left:18px; top:272px; width:136px; height:20px;"></div>
<div id="level_6" class="level" style="left:155px; top:272px; width:39px; height:20px;"></div>
<div id="row_7" class="monster-row" style="left:12px; top:296px; width:186px; height:24px;"></div>
<div id="name_7" class="name" style="left:18px; top:299px; width:136px; height:20px;"></div>
<div id="level_7" class="level" style="left:155px; top:299px; width:39px; height:20px;"></div>
<div id="row_8" class="monster-row" style="left:12px; top:323px; width:186px; height:24px;"></div>
<div id="name_8" class="name" style="left:18px; top:326px; width:136px; height:20px;"></div>
<div id="level_8" class="level" style="left:155px; top:326px; width:39px; height:20px;"></div>
<div id="row_9" class="monster-row" style="left:12px; top:350px; width:186px; height:24px;"></div>
<div id="name_9" class="name" style="left:18px; top:353px; width:136px; height:20px;"></div>
<div id="level_9" class="level" style="left:155px; top:353px; width:39px; height:20px;"></div>
<div id="row_10" class="monster-row" style="left:12px; top:377px; width:186px; height:24px;"></div>
<div id="name_10" class="name" style="left:18px; top:380px; width:136px; height:20px;"></div>
<div id="level_10" class="level" style="left:155px; top:380px; width:39px; height:20px;"></div>
<div id="list_empty" class="muted center" style="left:16px; top:220px; width:181px; height:48px;">No monsters found.</div>
<div id="list_count" class="muted" style="left:12px; top:413px; width:205px; height:20px;"></div>
<div id="monster_name" class="monster-title" style="left:234px; top:47px; width:384px; height:29px;"></div>
<div id="monster_meta" class="muted" style="left:234px; top:76px; width:384px; height:20px;"></div>
<div id="stat_bg" class="frame" style="left:232px; top:99px; width:383px; height:93px;"></div>
<div id="stat_label_0" class="stat-label" style="left:240px; top:101px; width:104px; height:22px;">HP</div>
)MON_RML";
doc += R"MON_RML(<div id="stat_value_0" class="stat-value" style="left:345px; top:101px; width:70px; height:22px;"></div>
<div id="stat_rule_0" class="rule" style="left:240px; top:123px; width:175px; height:1px;"></div>
<div id="stat_label_1" class="stat-label" style="left:427px; top:101px; width:104px; height:22px;">Attack speed</div>
<div id="stat_value_1" class="stat-value" style="left:532px; top:101px; width:70px; height:22px;"></div>
<div id="stat_rule_1" class="rule" style="left:427px; top:123px; width:175px; height:1px;"></div>
<div id="stat_label_2" class="stat-label" style="left:240px; top:124px; width:104px; height:22px;">Attack</div>
<div id="stat_value_2" class="stat-value" style="left:345px; top:124px; width:70px; height:22px;"></div>
<div id="stat_rule_2" class="rule" style="left:240px; top:146px; width:175px; height:1px;"></div>
<div id="stat_label_3" class="stat-label" style="left:427px; top:124px; width:104px; height:22px;">Accuracy</div>
<div id="stat_value_3" class="stat-value" style="left:532px; top:124px; width:70px; height:22px;"></div>
<div id="stat_rule_3" class="rule" style="left:427px; top:146px; width:175px; height:1px;"></div>
<div id="stat_label_4" class="stat-label" style="left:240px; top:147px; width:104px; height:22px;">Defense</div>
<div id="stat_value_4" class="stat-value" style="left:345px; top:147px; width:70px; height:22px;"></div>
<div id="stat_rule_4" class="rule" style="left:240px; top:169px; width:175px; height:1px;"></div>
<div id="stat_label_5" class="stat-label" style="left:427px; top:147px; width:104px; height:22px;">Magic defense</div>
<div id="stat_value_5" class="stat-value" style="left:532px; top:147px; width:70px; height:22px;"></div>
<div id="stat_rule_5" class="rule" style="left:427px; top:169px; width:175px; height:1px;"></div>
<div id="stat_label_6" class="stat-label" style="left:240px; top:170px; width:104px; height:22px;">Dodge</div>
<div id="stat_value_6" class="stat-value" style="left:345px; top:170px; width:70px; height:22px;"></div>
<div id="stat_label_7" class="stat-label" style="left:427px; top:170px; width:104px; height:22px;">Move speed</div>
<div id="stat_value_7" class="stat-value" style="left:532px; top:170px; width:70px; height:22px;"></div>
<div id="drop_title" class="section" style="left:233px; top:199px; width:245px; height:24px;">Possible drops</div>
<div id="drop_count" class="muted right" style="left:479px; top:201px; width:138px; height:20px;"></div>
<div id="drop_bg" class="frame" style="left:232px; top:228px; width:383px; height:178px;"></div>
<div id="item_0" class="item" style="left:236px; top:231px; width:40px; height:40px;"></div>
<div id="item_1" class="item" style="left:280px; top:231px; width:40px; height:40px;"></div>
<div id="item_2" class="item" style="left:324px; top:231px; width:40px; height:40px;"></div>
<div id="item_3" class="item" style="left:368px; top:231px; width:40px; height:40px;"></div>
<div id="item_4" class="item" style="left:412px; top:231px; width:40px; height:40px;"></div>
<div id="item_5" class="item" style="left:456px; top:231px; width:40px; height:40px;"></div>
<div id="item_6" class="item" style="left:500px; top:231px; width:40px; height:40px;"></div>
<div id="item_7" class="item" style="left:544px; top:231px; width:40px; height:40px;"></div>
<div id="item_8" class="item" style="left:236px; top:275px; width:40px; height:40px;"></div>
<div id="item_9" class="item" style="left:280px; top:275px; width:40px; height:40px;"></div>
<div id="item_10" class="item" style="left:324px; top:275px; width:40px; height:40px;"></div>
<div id="item_11" class="item" style="left:368px; top:275px; width:40px; height:40px;"></div>
<div id="item_12" class="item" style="left:412px; top:275px; width:40px; height:40px;"></div>
<div id="item_13" class="item" style="left:456px; top:275px; width:40px; height:40px;"></div>
<div id="item_14" class="item" style="left:500px; top:275px; width:40px; height:40px;"></div>
<div id="item_15" class="item" style="left:544px; top:275px; width:40px; height:40px;"></div>
<div id="item_16" class="item" style="left:236px; top:319px; width:40px; height:40px;"></div>
<div id="item_17" class="item" style="left:280px; top:319px; width:40px; height:40px;"></div>
<div id="item_18" class="item" style="left:324px; top:319px; width:40px; height:40px;"></div>
<div id="item_19" class="item" style="left:368px; top:319px; width:40px; height:40px;"></div>
<div id="item_20" class="item" style="left:412px; top:319px; width:40px; height:40px;"></div>
<div id="item_21" class="item" style="left:456px; top:319px; width:40px; height:40px;"></div>
<div id="item_22" class="item" style="left:500px; top:319px; width:40px; height:40px;"></div>
<div id="item_23" class="item" style="left:544px; top:319px; width:40px; height:40px;"></div>
<div id="item_24" class="item" style="left:236px; top:363px; width:40px; height:40px;"></div>
<div id="item_25" class="item" style="left:280px; top:363px; width:40px; height:40px;"></div>
<div id="item_26" class="item" style="left:324px; top:363px; width:40px; height:40px;"></div>
<div id="item_27" class="item" style="left:368px; top:363px; width:40px; height:40px;"></div>
<div id="item_28" class="item" style="left:412px; top:363px; width:40px; height:40px;"></div>
<div id="item_29" class="item" style="left:456px; top:363px; width:40px; height:40px;"></div>
<div id="item_30" class="item" style="left:500px; top:363px; width:40px; height:40px;"></div>
<div id="item_31" class="item" style="left:544px; top:363px; width:40px; height:40px;"></div>
<div id="drop_empty" class="muted center" style="left:239px; top:299px; width:349px; height:32px;">No listed item drops.</div>
<div id="drop_range" class="muted" style="left:233px; top:414px; width:384px; height:20px;"></div>
<div id="detail_empty" class="muted center" style="left:235px; top:202px; width:376px; height:54px;">Select a monster to view its stats and drops.</div>
<div id="list_up" class="button" style="left:203px; top:108px; width:13px; height:14px;line-height:14px;">^</div>
<div id="list_down" class="button" style="left:203px; top:386px; width:13px; height:14px;line-height:14px;">v</div>
<div id="list_track" class="scroll-track" style="left:203px; top:126px; width:13px; height:256px;"></div>
<div id="list_thumb" class="scroll-thumb" style="left:203px; top:126px; width:13px; height:18px;"></div>
<div id="drop_up" class="button" style="left:600px; top:231px; width:13px; height:14px;line-height:14px;">^</div>
<div id="drop_down" class="button" style="left:600px; top:389px; width:13px; height:14px;line-height:14px;">v</div>
<div id="drop_track" class="scroll-track" style="left:600px; top:249px; width:13px; height:136px;"></div>
<div id="drop_thumb" class="scroll-thumb" style="left:600px; top:249px; width:13px; height:18px;"></div>
</div></body></rml>
)MON_RML";
return doc; } }
