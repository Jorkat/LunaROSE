#pragma once
#include <string>
namespace LunaRmlCrafting { inline std::string Fallback(){
    std::string s;
    s+=R"CRAFT(<rml>
<head><title>Crafting</title><style>
body { position: relative; width: 100%; height: 100%; margin:0; padding:0; font-family:"DejaVu Sans"; font-size:13px; color:#d7e2ee; }
#panel { position:absolute; width:624px; height:458px; background-color:#202a40; border-width:1px; border-color:#b7d2ef; overflow:hidden; }
#caption { position:absolute; left:11px; top:3px; height:30px; line-height:30px; color:#f0d483; font-size:19px; font-weight:bold; }
#skill { position:absolute; left:158px; top:6px; width:416px; height:25px; line-height:25px; color:#a6caf0; font-size:12px; text-align:right; white-space:nowrap; overflow:hidden; }
.line { position:absolute; left:11px; top:35px; width:602px; height:1px; background-color:#a68a55; }
.surface { position:absolute; background-color:#182337; border-width:1px; border-color:#455773; }
#left_panel { left:7px; top:39px; width:305px; height:414px; }
#right_panel { left:319px; top:39px; width:296px; height:414px; }
.button { position:absolute; border-width:1px; border-color:#6d849e; background-color:#34445f; color:#d7e2ee; text-align:center; font-size:12px; white-space:nowrap; overflow:hidden; }
.button.is-hover { background-color:#506685; color:#f0d483; border-color:#e6ba64; }
.button.is-pressed { background-color:#86662e; color:#ffffff; }
.button.is-disabled { background-color:#2b384f; color:#8795a7; border-color:#455773; }
#close { color:#f0d483; }
#search { position:absolute; left:11px; top:43px; width:296px; height:27px; background-color:#101a2b; border-width:1px; border-color:#60728f; }
#search.focused { border-color:#f0d483; }
#placeholder { position:absolute; left:20px; top:48px; width:260px; height:19px; line-height:19px; color:#899bb4; font-size:12px; }
#category { text-align:left; font-size:12px; }
.recipe { position:absolute; left:11px; width:296px; height:41px; background-color:#263247; border-width:1px; border-color:#37465e; overflow:hidden; }
.recipe.is-hover { background-color:#34445f; border-color:#829ab7; }
.recipe.selected { background-color:#403b35; border-color:#d6ad62; }
.recipe_name { position:absolute; left:49px; top:3px; width:194px; height:18px; line-height:18px; font-size:12px; font-weight:bold; color:#e4edf7; white-space:nowrap; overflow:hidden; }
.recipe.selected .recipe_name { color:#f0d483; }
.recipe_detail { position:absolute; left:49px; top:21px; width:191px; height:17px; line-height:17px; font-size:11px; color:#a6caf0; white-space:nowrap; overflow:hidden; }
.recipe_level { position:absolute; right:6px; top:0; width:44px; height:41px; line-height:41px; font-size:11px; color:#bcd1e8; text-align:right; }
#range { position:absolute; left:63px; top:430px; width:194px; height:20px; line-height:20px; color:#a6caf0; font-size:11px; text-align:center; }
)CRAFT";
    s+=R"CRAFT(#empty { position:absolute; left:21px; top:142px; width:280px; height:36px; line-height:18px; color:#a6caf0; font-size:13px; text-align:center; }
.slot { position:absolute; width:40px; height:40px; background-color:#101a2b; border-width:1px; border-color:#536681; }
.slot.filled { border-color:#d6ad62; background-color:#2e405b; }
#target_slot { left:328px; top:49px; }
#target_name { position:absolute; left:378px; top:45px; width:230px; height:39px; line-height:19px; color:#f0d483; font-size:14px; font-weight:bold; overflow:hidden; }
#target_detail { position:absolute; left:378px; top:86px; width:230px; height:17px; line-height:17px; color:#a6caf0; font-size:11px; white-space:nowrap; overflow:hidden; }
#mp { position:absolute; left:329px; top:113px; width:280px; height:22px; line-height:22px; color:#a6caf0; font-size:12px; }
.section { position:absolute; left:328px; top:139px; height:20px; line-height:20px; color:#f0d483; font-size:13px; font-weight:bold; }
#materials_count { position:absolute; left:481px; top:140px; width:128px; height:18px; line-height:18px; font-size:11px; text-align:right; color:#a6caf0; }
.material { position:absolute; left:324px; width:287px; height:41px; border-width:1px; border-color:#455773; background-color:#263247; }
.mat_slot { position:absolute; }
.material_name { color:#d7e2ee; }
.mat_name { position:absolute; left:51px; top:3px; width:164px; height:18px; line-height:18px; font-weight:bold; font-size:12px; white-space:nowrap; overflow:hidden; }
.mat_detail { position:absolute; left:51px; top:22px; width:164px; height:16px; line-height:16px; color:#a6caf0; font-size:10px; white-space:nowrap; overflow:hidden; }
.mat_amount { position:absolute; right:5px; top:0; width:66px; height:41px; line-height:41px; font-size:11px; text-align:right; color:#f38e87; font-weight:bold; }
.mat_amount.ready { color:#9ed5a4; }
#mat_slot_0,#mat_slot_1,#mat_slot_2,#mat_slot_3 { left:328px; }
#empty_materials { position:absolute; left:329px; top:181px; width:280px; line-height:18px; font-size:12px; color:#a6caf0; }
#chance_label { position:absolute; left:328px; top:344px; width:218px; height:19px; line-height:19px; color:#cdd9e7; font-size:12px; }
#chance_value { position:absolute; right:15px; top:341px; width:60px; height:23px; line-height:23px; color:#f0d483; font-size:17px; font-weight:bold; text-align:right; }
#chance_track { position:absolute; left:325px; top:363px; width:285px; height:10px; border-width:1px; background-color:#101a2b; border-color:#455773; }
#chance_fill { position:absolute; left:327px; top:365px; width:0px; height:8px; background-color:#e6ba64; }
#chance_fill.ok { background-color:#9ed5a4; }
#chance_fill.fail { background-color:#f38e87; }
)CRAFT";
    s+=R"CRAFT(#status { position:absolute; left:328px; top:401px; width:281px; height:18px; line-height:18px; color:#a6caf0; font-size:11px; white-space:nowrap; overflow:hidden; }
#status.problem { color:#f38e87; }
#status.ready { color:#9ed5a4; }
#begin { background-color:#e6ba64; color:#202a40; border-color:#f0d483; font-size:14px; font-weight:bold; }
#begin.is-hover { background-color:#f0d483; }
#begin.is-pressed { background-color:#86662e; color:#ffffff; }
#begin.is-disabled { background-color:#34445f; color:#8795a7; border-color:#455773; }
#popup { position:absolute; left:10px; top:106px; width:298px; height:259px; border-width:1px; border-color:#d6ad62; background-color:#101a2b; }
.cat { position:absolute; left:3px; width:290px; height:25px; line-height:25px; background-color:#26364c; color:#d7e2ee; border-width:1px; border-color:#455773; font-size:12px; white-space:nowrap; overflow:hidden; }
.cat.selected { color:#f0d483; border-color:#d6ad62; background-color:#403b35; }
.cat.is-hover { background-color:#506685; }
#cat_up { left:3px; top:230px; width:137px; height:23px; line-height:23px; }
#cat_down { left:147px; top:230px; width:145px; height:23px; line-height:23px; }

#qty_label { position:absolute; left:328px; top:375px; width:57px; height:25px; line-height:25px; color:#a6caf0; font-size:12px; }
#qty_value { position:absolute; left:416px; top:375px; width:63px; height:23px; line-height:23px; text-align:center; font-size:12px; color:#f0d483; background-color:#101a2b; border-width:1px; border-color:#60728f; font-weight:bold; }
#qty_minus, #qty_plus { font-size:14px; font-weight:bold; }
</style></head>
<body><div id="panel">
<div id="caption">Crafting</div>
<div id="skill">Crafting skill</div>
<div id="close" class="button">X</div>
<div id="rule" class="line"></div>
<div id="left_panel" class="surface"></div>
<div id="right_panel" class="surface"></div>
<div id="search" class="search"></div>
<div id="placeholder">Search recipes...</div>
<div id="clear" class="button">X</div>
<div id="category" class="button">All recipe types</div>
<div id="sort" class="button">Level</div>
<div id="empty">No matching recipes.</div>
<div id="recipe_0" class="recipe" style="top: 114px;"><div id="recipe_name_0" class="recipe_name"></div><div id="recipe_detail_0" class="recipe_detail"></div><div id="recipe_level_0" class="recipe_level"></div></div>
<div id="recipe_1" class="recipe" style="top: 158px;"><div id="recipe_name_1" class="recipe_name"></div><div id="recipe_detail_1" class="recipe_detail"></div><div id="recipe_level_1" class="recipe_level"></div></div>
<div id="recipe_2" class="recipe" style="top: 202px;"><div id="recipe_name_2" class="recipe_name"></div><div id="recipe_detail_2" class="recipe_detail"></div><div id="recipe_level_2" class="recipe_level"></div></div>
)CRAFT";
    s+=R"CRAFT(<div id="recipe_3" class="recipe" style="top: 246px;"><div id="recipe_name_3" class="recipe_name"></div><div id="recipe_detail_3" class="recipe_detail"></div><div id="recipe_level_3" class="recipe_level"></div></div>
<div id="recipe_4" class="recipe" style="top: 290px;"><div id="recipe_name_4" class="recipe_name"></div><div id="recipe_detail_4" class="recipe_detail"></div><div id="recipe_level_4" class="recipe_level"></div></div>
<div id="recipe_5" class="recipe" style="top: 334px;"><div id="recipe_name_5" class="recipe_name"></div><div id="recipe_detail_5" class="recipe_detail"></div><div id="recipe_level_5" class="recipe_level"></div></div>
<div id="recipe_6" class="recipe" style="top: 378px;"><div id="recipe_name_6" class="recipe_name"></div><div id="recipe_detail_6" class="recipe_detail"></div><div id="recipe_level_6" class="recipe_level"></div></div>
<div id="up" class="button">Up</div>
<div id="down" class="button">Down</div>
<div id="range">0 recipes</div>
<div id="target_slot" class="slot"></div>
<div id="target_name">Select a recipe</div>
<div id="target_detail"></div>
<div id="mp"></div>
<div id="materials_title" class="section">Materials</div>
<div id="materials_count">Added / Required</div>
<div id="material_0" class="material" style="top: 161px;"><div id="mat_name_0" class="mat_name"></div><div id="mat_detail_0" class="mat_detail"></div><div id="mat_amount_0" class="mat_amount"></div></div>
<div id="mat_slot_0" class="slot" style="top: 162px;"></div>
<div id="material_1" class="material" style="top: 206px;"><div id="mat_name_1" class="mat_name"></div><div id="mat_detail_1" class="mat_detail"></div><div id="mat_amount_1" class="mat_amount"></div></div>
<div id="mat_slot_1" class="slot" style="top: 207px;"></div>
<div id="material_2" class="material" style="top: 251px;"><div id="mat_name_2" class="mat_name"></div><div id="mat_detail_2" class="mat_detail"></div><div id="mat_amount_2" class="mat_amount"></div></div>
<div id="mat_slot_2" class="slot" style="top: 252px;"></div>
<div id="material_3" class="material" style="top: 296px;"><div id="mat_name_3" class="mat_name"></div><div id="mat_detail_3" class="mat_detail"></div><div id="mat_amount_3" class="mat_amount"></div></div>
<div id="mat_slot_3" class="slot" style="top: 297px;"></div>
<div id="empty_materials">Select a recipe to view its materials.</div>
<div id="chance_label">Estimated success rate</div>
<div id="chance_value">--</div>
<div id="chance_track"></div>
<div id="chance_fill"></div>
<div id="qty_label">Quantity</div>
<div id="qty_minus" class="button">-</div>
<div id="qty_value">1</div>
<div id="qty_plus" class="button">+</div>
<div id="qty_max" class="button">Max (0)</div>
<div id="status">Add the required materials.</div>
<div id="begin" class="button">Begin crafting</div>
)CRAFT";
    s+=R"CRAFT(<div id="popup">
<div id="cat_0" class="cat" style="top: 3px;"></div>
<div id="cat_1" class="cat" style="top: 31px;"></div>
<div id="cat_2" class="cat" style="top: 59px;"></div>
<div id="cat_3" class="cat" style="top: 87px;"></div>
<div id="cat_4" class="cat" style="top: 115px;"></div>
<div id="cat_5" class="cat" style="top: 143px;"></div>
<div id="cat_6" class="cat" style="top: 171px;"></div>
<div id="cat_7" class="cat" style="top: 199px;"></div>
<div id="cat_up" class="button">Previous</div>
<div id="cat_down" class="button">Next</div>
</div></div></body></rml>
)CRAFT";
    return s;
} }
