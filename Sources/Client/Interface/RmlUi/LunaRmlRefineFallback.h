#pragma once
#include <string>
namespace LunaRmlRefine
{
inline std::string Fallback()
{
    return R"LRREF(<rml>
<head>
<title>Refine</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; width: 358px; height: 470px; background-color: #202a40;
    border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0;
}
#caption {
    position: absolute; left: 11px; top: 3px; height: 30px; line-height: 30px;
    color: #f0d483; font-size: 19px; font-weight: bold;
}
.line { position: absolute; left: 11px; width: 336px; height: 1px; background-color: #a68a55; }
#divider { top: 35px; }
.button {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #34445f;
    color: #d7e2ee; text-align: center; font-size: 13px; white-space: nowrap; overflow: hidden;
}
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #fff; }
.button.is-disabled { background-color: #34445f; border-color: #455773; color: #8795a7; }
#close { color: #f0d483; font-size: 12px; }
#begin { background-color: #e6ba64; color: #202a40; border-color: #f0d483; font-size: 14px; font-weight: bold; }
#begin.is-hover { background-color: #f0d483; color: #202a40; }
#begin.is-pressed { background-color: #86662e; color: #fff; }
#begin.is-disabled { background-color: #34445f; color: #8795a7; border-color: #455773; }
.slot { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; }
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
#target_name { position: absolute; left: 64px; top: 45px; width: 280px; height: 23px; line-height: 23px; color: #f0d483; font-size: 15px; font-weight: bold; white-space: nowrap; overflow: hidden; }
#target_hint { position: absolute; left: 64px; top: 71px; width: 280px; height: 18px; line-height: 18px; color: #a6caf0; font-size: 12px; }
#current_grade, #next_grade {
    position: absolute; top: 70px; width: 55px; height: 21px; line-height: 21px; font-size: 14px;
    font-weight: bold; text-align: center; border-width: 1px; border-color: #60728f; background-color: #34445f;
}
#current_grade { left: 64px; color: #d7e2ee; }
#next_grade { left: 154px; background-color: #63512e; border-color: #d6ad62; color: #f0d483; }
#grade_arrow { position: absolute; left: 123px; top: 70px; width: 28px; height: 22px; line-height: 22px; text-align: center; color: #a6caf0; }
.grade { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; color: #93a2b7; text-align: center; font-size: 12px; font-weight: bold; }
.grade.complete { background-color: #4a4029; color: #e6ba64; border-color: #a68a55; }
.grade.next { background-color: #e6ba64; color: #202a40; border-color: #f0d483; }
.section { position: absolute; left: 11px; height: 19px; line-height: 19px; font-size: 13px; color: #f0d483; font-weight: bold; }
#stats_title { top: 127px; }
#head_current, #head_next { position: absolute; top: 127px; width: 73px; height: 19px; line-height: 19px; text-align: right; font-size: 11px; color: #a6caf0; }
#head_current { left: 191px; }
#head_next { left: 274px; }
.stat { position: absolute; left: 11px; width: 336px; height: 17px; line-height: 17px; font-size: 12px; }
.stat.alt { background-color: #263247; }
.stat_name { position: absolute; left: 4px; top: 0; width: 176px; color: #cdd9e7; }
.stat_current { position: absolute; left: 180px; top: 0; width: 73px; text-align: right; color: #d7e2ee; }
.stat_next { position: absolute; left: 263px; top: 0; width: 73px; text-align: right; color: #cdd9e7; }
.stat_next.increase { color: #9ed5a4; font-weight: bold; }
.stat_next.decrease { color: #f38e87; font-weight: bold; }
#empty_stats { position: absolute; left: 11px; top: 153px; width: 336px; height: 34px; line-height: 17px; font-size: 12px; color: #a6caf0; }
#materials_title { top: 217px; }
#materials_count { position: absolute; left: 225px; top: 217px; width: 122px; height: 19px; line-height: 19px; text-align: right; font-size: 11px; color: #a6caf0; }
.material { position: absolute; border-width: 1px; border-color: #455773; background-color: #263247; }
.material_name { position: absolute; left: 51px; top: 3px; width: 196px; height: 18px; line-height: 18px; color: #d7e2ee; font-weight: bold; font-size: 12px; white-space: nowrap; overflow: hidden; }
.material_detail { position: absolute; left: 51px; top: 21px; width: 196px; height: 17px; line-height: 17px; color: #a6caf0; font-size: 11px; white-space: nowrap; overflow: hidden; }
.material_amount { position: absolute; right: 7px; top: 0; width: 73px; height: 41px; line-height: 41px; text-align: right; color: #f38e87; font-size: 12px; font-weight: bold; }
.material_amount.complete { color: #9ed5a4; }
#empty_materials { position: absolute; left: 11px; top: 243px; width: 336px; height: 30px; line-height: 15px; color: #a6caf0; font-size: 12px; }
#chance_label { position: absolute; height: 18px; line-height: 18px; color: #cdd9e7; font-size: 12px; }
#chance_value { position: absolute; height: 18px; line-height: 18px; text-align: right; color: #f0d483; font-size: 13px; font-weight: bold; }
#chance_track { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; }
#chance_fill { position: absolute; background-color: #e6ba64; }
#chance_fill.result_ok { background-color: #9ed5a4; }
#chance_fill.result_fail { background-color: #f38e87; }
#status { position: absolute; height: 18px; line-height: 18px; color: #a6caf0; font-size: 12px; overflow: hidden; white-space: nowrap; }
#status.problem { color: #f38e87; }
#status.ready { color: #9ed5a4; }
#cost_label { position: absolute; height: 15px; line-height: 15px; font-size: 11px; color: #a6caf0; }
#cost_value { position: absolute; height: 18px; line-height: 18px; font-size: 15px; color: #f0d483; font-weight: bold; white-space: nowrap; overflow: hidden; }
</style>
</head>
<body>
<div id="panel">
  <div id="caption">Refine</div>
  <div id="close" class="button">X</div>
  <div id="divider" class="line"></div>
  <div id="target_slot" class="slot"></div>
  <div id="target_name">Select equipment</div>
  <div id="target_hint">Drag the item from your inventory.</div>
  <div id="current_grade">+0</div><div id="grade_arrow">&gt;</div><div id="next_grade">+1</div>
  <div id="grade_0" class="grade">+1</div>
  <div id="grade_1" class="grade">+2</div>
  <div id="grade_2" class="grade">+3</div>
  <div id="grade_3" class="grade">+4</div>
  <div id="grade_4" class="grade">+5</div>
  <div id="grade_5" class="grade">+6</div>
  <div id="grade_6" class="grade">+7</div>
  <div id="grade_7" class="grade">+8</div>
  <div id="grade_8" class="grade">+9</div>
  <div id="stats_title" class="section">Stats on success</div>
  <div id="head_current">Current</div><div id="head_next">Next</div>
  <div id="empty_stats">Select equipment to preview its refinement bonuses.</div>
  <div id="stat_0" class="stat alt" style="top: 147px;"><div id="stat_name_0" class="stat_name"></div><div id="stat_current_0" class="stat_current"></div><div id="stat_next_0" class="stat_next"></div></div>
  <div id="stat_1" class="stat" style="top: 164px;"><div id="stat_name_1" class="stat_name"></div><div id="stat_current_1" class="stat_current"></div><div id="stat_next_1" class="stat_next"></div></div>
  <div id="stat_2" class="stat alt" style="top: 181px;"><div id="stat_name_2" class="stat_name"></div><div id="stat_current_2" class="stat_current"></div><div id="stat_next_2" class="stat_next"></div></div>
  <div id="stat_3" class="stat" style="top: 198px;"><div id="stat_name_3" class="stat_name"></div><div id="stat_current_3" class="stat_current"></div><div id="stat_next_3" class="stat_next"></div></div>
  <div id="materials_title" class="section">Materials</div>
  <div id="materials_count">Added / Required</div>
  <div id="empty_materials">Required materials appear after adding equipment.</div>
  <div id="material_0" class="material"><div id="mat_name_0" class="material_name"></div><div id="mat_detail_0" class="material_detail"></div><div id="mat_amount_0" class="material_amount"></div></div>
  <div id="mat_slot_0" class="slot"></div>
  <div id="material_1" class="material"><div id="mat_name_1" class="material_name"></div><div id="mat_detail_1" class="material_detail"></div><div id="mat_amount_1" class="material_amount"></div></div>
  <div id="mat_slot_1" class="slot"></div>
  <div id="material_2" class="material"><div id="mat_name_2" class="material_name"></div><div id="mat_detail_2" class="material_detail"></div><div id="mat_amount_2" class="material_amount"></div></div>
  <div id="mat_slot_2" class="slot"></div>
  <div id="chance_label">Estimated success rate</div><div id="chance_value">--</div>
  <div id="chance_track"></div><div id="chance_fill"></div>
  <div id="status">Add equipment to refine.</div>
  <div id="footer_divider" class="line"></div>
  <div id="cost_label">Cost</div><div id="cost_value">--</div>
  <div id="begin" class="button">Begin</div>
</div>
</body>
</rml>
)LRREF";
}
}
