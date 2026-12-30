#pragma once
#include <string>
namespace LunaRmlSeparation {
inline std::string Fallback()
{
    std::string s;
    s+=R"LRSEP(<rml>
<head>
<title>Separation</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee; }
#panel { position: absolute; width: 378px; height: 446px; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0; }
#caption { position: absolute; left: 11px; top: 3px; height: 30px; line-height: 30px; color: #f0d483; font-size: 19px; font-weight: bold; }
.line { position: absolute; left: 11px; width: 356px; height: 1px; background-color: #a68a55; }
#divider { top: 35px; }
.button { position: absolute; border-width: 1px; border-color: #6d849e; background-color: #34445f; color: #d7e2ee; text-align: center; font-size: 12px; white-space: nowrap; overflow: hidden; }
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #fff; }
.button.is-disabled { background-color: #34445f; border-color: #455773; color: #8795a7; }
#close { color: #f0d483; }
#clear { font-size: 11px; }
#target_card { position: absolute; left: 11px; top: 43px; width: 354px; height: 68px; border-width: 1px; border-color: #60728f; background-color: #2c394f; }
.slot { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; }
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
#target_name { position: absolute; left: 73px; top: 48px; width: 282px; height: 21px; line-height: 21px; color: #f0d483; font-size: 15px; font-weight: bold; white-space: nowrap; overflow: hidden; }
#target_detail { position: absolute; left: 73px; top: 69px; width: 282px; height: 16px; line-height: 16px; color: #b9c9de; font-size: 12px; white-space: nowrap; overflow: hidden; }
.mode { position: absolute; left: 73px; top: 87px; width: 122px; height: 17px; line-height: 17px; font-size: 11px; font-weight: bold; text-align: center; color: #b6c8dd; background-color: #192536; }
.mode.gem { background-color: #304b47; color: #a9e3c2; }
.mode.breakdown { background-color: #4e3740; color: #f5b0a0; }
#output_title { position: absolute; left: 11px; top: 116px; height: 19px; line-height: 19px; color: #f0d483; font-weight: bold; font-size: 13px; }
#output_hint { position: absolute; right: 11px; top: 116px; width: 116px; height: 19px; line-height: 19px; color: #a6caf0; font-size: 11px; text-align: right; }
.empty { position: absolute; left: 11px; top: 137px; width: 354px; height: 188px; border-width: 1px; border-color: #455773; background-color: #182337; text-align: center; }
#empty_title { position: absolute; left: 16px; top: 55px; width: 322px; height: 21px; color: #e6ba64; font-size: 14px; font-weight: bold; }
#empty_detail { position: absolute; left: 24px; top: 87px; width: 306px; line-height: 19px; color: #b9c9de; font-size: 12px; }
.row { position: absolute; background-color: #263247; border-width: 1px; border-color: #455773; }
.result_name { position: absolute; left: 52px; top: 3px; width: 211px; height: 17px; line-height: 17px; color: #e1e9f1; font-weight: bold; font-size: 12px; white-space: nowrap; overflow: hidden; }
.result_detail { position: absolute; left: 52px; top: 21px; width: 212px; height: 15px; line-height: 15px; color: #a6b8cf; font-size: 11px; white-space: nowrap; overflow: hidden; }
.amount { position: absolute; right: 7px; top: 3px; width: 78px; height: 19px; line-height: 19px; font-weight: bold; font-size: 13px; text-align: right; color: #a9e3c2; }
.amount.warning { color: #f4be78; }
.amount.loss { color: #f38e87; }
.track { position: absolute; right: 7px; top: 27px; width: 78px; height: 4px; background-color: #131d30; }
.fill { position: absolute; left: 268px; top: 27px; width: 0; height: 4px; background-color: #a9e3c2; }
.fill.warning { background-color: #e6ba64; }
.fill.loss { background-color: #f38e87; }
#risk { position: absolute; left: 12px; top: 335px; width: 354px; height: 36px; line-height: 17px; font-size: 12px; color: #b9c9de; }
#risk.warning { color: #f4be78; }
#footer_divider { top: 375px; }
#status { position: absolute; left: 11px; top: 378px; width: 356px; height: 18px; line-height: 18px; font-size: 12px; color: #b9c9de; white-space: nowrap; overflow: hidden; }
#status.problem { color: #f38e87; }
#status.ready { color: #a9e3c2; }
#cost_label { position: absolute; left: 11px; top: 400px; width: 141px; height: 15px; line-height: 15px; font-size: 11px; color: #a6caf0; }
#cost_value { position: absolute; left: 11px; top: 417px; width: 141px; height: 20px; line-height: 20px; font-size: 18px; font-weight: bold; color: #f0d483; white-space: nowrap; overflow: hidden; }
#hold_track { position: absolute; background-color: #131d30; }
#hold_fill { position: absolute; background-color: #f0d483; }
#begin { background-color: #e6ba64; color: #202a40; border-color: #f0d483; font-size: 13px; font-weight: bold; }
#begin.breakdown { background-color: #79483e; color: #fff0dc; border-color: #bc826d; }
#begin.is-hover { background-color: #f0d483; color: #202a40; border-color: #f0d483; }
#begin.breakdown.is-hover { background-color: #a76451; color: #fff0dc; border-color: #e6ba64; }
#begin.is-pressed { background-color: #86662e; color: #fff; }
#begin.is-disabled { background-color: #34445f; color: #8795a7; border-color: #455773; }
</style>
</head>
<body>
<div id="panel">
  <div id="caption">Separation</div><div id="close" class="button">X</div>
  <div id="divider" class="line"></div>
  <div id="target_card"></div><div id="target_slot" class="slot"></div>
  <div id="target_name">Select an item</div>
  <div id="target_detail">Drag an item from your inventory.</div>
  <div id="mode" cl)LRSEP";
    s+=R"LRSEP(ass="mode">Target item</div><div id="clear" class="button">Clear</div>
  <div id="output_title">Possible returns</div><div id="output_hint">Amount / chance</div>
  <div id="empty" class="empty">
    <div id="empty_title">Remove a gem or recover materials</div>
    <div id="empty_detail">Add socketed equipment to remove its gem, or add a crafted item to break it down.</div>
  </div>
  <div id="row_0" class="row"><div id="name_0" class="result_name"></div><div id="detail_0" class="result_detail"></div><div id="amount_0" class="amount"></div><div id="track_0" class="track"></div><div id="fill_0" class="fill"></div></div>
  <div id="slot_0" class="slot"></div>
  <div id="row_1" class="row"><div id="name_1" class="result_name"></div><div id="detail_1" class="result_detail"></div><div id="amount_1" class="amount"></div><div id="track_1" class="track"></div><div id="fill_1" class="fill"></div></div>
  <div id="slot_1" class="slot"></div>
  <div id="row_2" class="row"><div id="name_2" class="result_name"></div><div id="detail_2" class="result_detail"></div><div id="amount_2" class="amount"></div><div id="track_2" class="track"></div><div id="fill_2" class="fill"></div></div>
  <div id="slot_2" class="slot"></div>
  <div id="row_3" class="row"><div id="name_3" class="result_name"></div><div id="detail_3" class="result_detail"></div><div id="amount_3" class="amount"></div><div id="track_3" class="track"></div><div id="fill_3" class="fill"></div></div>
  <div id="slot_3" class="slot"></div>
  <div id="risk"></div>
  <div id="footer_divider" class="line"></div>
  <div id="status">Add an item to continue.</div>
  <div id="cost_label">Zulie cost</div><div id="cost_value">--</div>
  <div id="hold_track"></div><div id="hold_fill"></div>
  <div id="begin" class="button">Hold to begin</div>
</div>
</body>
</rml>
)LRSEP";
    return s;
}
}
