#pragma once
#include <string>
namespace LunaRmlShop
{
inline std::string ShopFallback()
{
    return R"LRSHOP(<rml>
<head>
<title>NPC Shop</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; height: 384px; background-color: #202a40;
    border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0;
}
#panel.store-panel { width: 366px; }
#panel.deal-panel { width: 250px; }
#caption {
    position: absolute; left: 11px; top: 3px; height: 30px;
    line-height: 30px; font-size: 19px; font-weight: bold; color: #f0d483;
}
.divider { position: absolute; left: 11px; height: 1px; background-color: #a68a55; }
.store-panel .divider { width: 344px; }
.deal-panel .divider { width: 228px; }
#divider { top: 35px; }
#role {
    position: absolute; left: 11px; top: 39px; width: 344px; height: 18px;
    line-height: 18px; font-size: 12px; text-align: center; color: #ffceae; overflow: hidden;
}
#name {
    position: absolute; left: 11px; top: 56px; width: 344px; height: 24px;
    line-height: 24px; font-size: 16px; font-weight: bold; text-align: center;
    color: #e7ffae; overflow: hidden; white-space: nowrap;
}
#name.no-role { top: 48px; color: #00ff00; }
.button {
    position: absolute; border-width: 1px; border-color: #6d849e;
    background-color: #34445f; color: #d7e2ee; text-align: center;
    white-space: nowrap; overflow: hidden; font-size: 12px;
}
.button.is-active { background-color: #475b77; color: #f0d483; border-color: #d6ad62; font-weight: bold; }
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #ffffff; }
#close { color: #f0d483; }
#confirm { background-color: #e6ba64; border-color: #f0d483; color: #202a40; font-weight: bold; font-size: 14px; }
#confirm.is-hover { background-color: #f0d483; }
#confirm.is-pressed { background-color: #86662e; color: #ffffff; }
#confirm.is-disabled { background-color: #34445f; border-color: #455773; color: #8494ac; }
.slot {
    position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30;
}
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
.section {
    position: absolute; left: 11px; width: 228px; height: 22px;
    line-height: 22px; font-size: 14px; font-weight: bold; color: #f0d483;
}
#buy_label { top: 41px; }
#sell_label { top: 176px; }
.total-box {
    position: absolute; left: 11px; width: 226px; height: 23px;
    border-width: 1px; border-color: #455773; background-color: #131d30;
}
#buy_box { top: 151px; }
#sell_box { top: 286px; }
.amount-label { position: absolute; left: 7px; top: 0; height: 23px; line-height: 23px; font-size: 11px; color: #a6caf0; }
.amount { position: absolute; right: 7px; top: 0; width: 126px; height: 23px; line-height: 23px;
    text-align: right; white-space: nowrap; overflow: hidden; font-size: 13px; font-weight: bold; color: #f0d483;
}
#sell_total { color: #9ed5a4; }
#summary_divider { top: 318px; }
#net_label { position: absolute; left: 11px; top: 322px; height: 18px; line-height: 18px; font-size: 11px; color: #a6caf0; }
#net_total { position: absolute; right: 11px; top: 322px; height: 18px; line-height: 18px; font-size: 12px; color: #f0d483; font-weight: bold; text-align: right; }
#net_total.receive { color: #9ed5a4; }
</style>
</head>
<body>
<div id="panel" class="store-panel">
  <div id="caption">NPC Shop</div>
  <div id="close" class="button">X</div>
  <div id="divider" class="divider"></div>
  <div id="role"></div><div id="name">NPC</div>
  <div id="tab_0" class="button"></div>
  <div id="tab_1" class="button"></div>
  <div id="tab_2" class="button"></div>
  <div id="tab_3" class="button"></div>
  <div id="slot_0" class="slot"></div>
  <div id="slot_1" class="slot"></div>
  <div id="slot_2" class="slot"></div>
  <div id="slot_3" class="slot"></div>
  <div id="slot_4" class="slot"></div>
  <div id="slot_5" class="slot"></div>
  <div id="slot_6" class="slot"></div>
  <div id="slot_7" class="slot"></div>
  <div id="slot_8" class="slot"></div>
  <div id="slot_9" class="slot"></div>
  <div id="slot_10" class="slot"></div>
  <div id="slot_11" class="slot"></div>
  <div id="slot_12" class="slot"></div>
  <div id="slot_13" class="slot"></div>
  <div id="slot_14" class="slot"></div>
  <div id="slot_15" class="slot"></div>
  <div id="slot_16" class="slot"></div>
  <div id="slot_17" class="slot"></div>
  <div id="slot_18" class="slot"></div>
  <div id="slot_19" class="slot"></div>
  <div id="slot_20" class="slot"></div>
  <div id="slot_21" class="slot"></div>
  <div id="slot_22" class="slot"></div>
  <div id="slot_23" class="slot"></div>
  <div id="slot_24" class="slot"></div>
  <div id="slot_25" class="slot"></div>
  <div id="slot_26" class="slot"></div>
  <div id="slot_27" class="slot"></div>
  <div id="slot_28" class="slot"></div>
  <div id="slot_29" class="slot"></div>
  <div id="slot_30" class="slot"></div>
  <div id="slot_31" class="slot"></div>
  <div id="slot_32" class="slot"></div>
  <div id="slot_33" class="slot"></div>
  <div id="slot_34" class="slot"></div>
  <div id="slot_35" class="slot"></div>
  <div id="slot_36" class="slot"></div>
  <div id="slot_37" class="slot"></div>
  <div id="slot_38" class="slot"></div>
  <div id="slot_39" class="slot"></div>
  <div id="slot_40" class="slot"></div>
  <div id="slot_41" class="slot"></div>
  <div id="slot_42" class="slot"></div>
  <div id="slot_43" class="slot"></div>
  <div id="slot_44" class="slot"></div>
  <div id="slot_45" class="slot"></div>
  <div id="slot_46" class="slot"></div>
  <div id="slot_47" class="slot"></div>
</div>
</body>
</rml>
)LRSHOP";
}
inline std::string DealFallback()
{
    return R"LRSHOP(<rml>
<head>
<title>Exchange</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; height: 384px; background-color: #202a40;
    border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0;
}
#panel.store-panel { width: 366px; }
#panel.deal-panel { width: 250px; }
#caption {
    position: absolute; left: 11px; top: 3px; height: 30px;
    line-height: 30px; font-size: 19px; font-weight: bold; color: #f0d483;
}
.divider { position: absolute; left: 11px; height: 1px; background-color: #a68a55; }
.store-panel .divider { width: 344px; }
.deal-panel .divider { width: 228px; }
#divider { top: 35px; }
#role {
    position: absolute; left: 11px; top: 39px; width: 344px; height: 18px;
    line-height: 18px; font-size: 12px; text-align: center; color: #ffceae; overflow: hidden;
}
#name {
    position: absolute; left: 11px; top: 56px; width: 344px; height: 24px;
    line-height: 24px; font-size: 16px; font-weight: bold; text-align: center;
    color: #e7ffae; overflow: hidden; white-space: nowrap;
}
#name.no-role { top: 48px; color: #00ff00; }
.button {
    position: absolute; border-width: 1px; border-color: #6d849e;
    background-color: #34445f; color: #d7e2ee; text-align: center;
    white-space: nowrap; overflow: hidden; font-size: 12px;
}
.button.is-active { background-color: #475b77; color: #f0d483; border-color: #d6ad62; font-weight: bold; }
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #ffffff; }
#close { color: #f0d483; }
#confirm { background-color: #e6ba64; border-color: #f0d483; color: #202a40; font-weight: bold; font-size: 14px; }
#confirm.is-hover { background-color: #f0d483; }
#confirm.is-pressed { background-color: #86662e; color: #ffffff; }
#confirm.is-disabled { background-color: #34445f; border-color: #455773; color: #8494ac; }
.slot {
    position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30;
}
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
.section {
    position: absolute; left: 11px; width: 228px; height: 22px;
    line-height: 22px; font-size: 14px; font-weight: bold; color: #f0d483;
}
#buy_label { top: 41px; }
#sell_label { top: 176px; }
.total-box {
    position: absolute; left: 11px; width: 226px; height: 23px;
    border-width: 1px; border-color: #455773; background-color: #131d30;
}
#buy_box { top: 151px; }
#sell_box { top: 286px; }
.amount-label { position: absolute; left: 7px; top: 0; height: 23px; line-height: 23px; font-size: 11px; color: #a6caf0; }
.amount { position: absolute; right: 7px; top: 0; width: 126px; height: 23px; line-height: 23px;
    text-align: right; white-space: nowrap; overflow: hidden; font-size: 13px; font-weight: bold; color: #f0d483;
}
#sell_total { color: #9ed5a4; }
#summary_divider { top: 318px; }
#net_label { position: absolute; left: 11px; top: 322px; height: 18px; line-height: 18px; font-size: 11px; color: #a6caf0; }
#net_total { position: absolute; right: 11px; top: 322px; height: 18px; line-height: 18px; font-size: 12px; color: #f0d483; font-weight: bold; text-align: right; }
#net_total.receive { color: #9ed5a4; }
</style>
</head>
<body>
<div id="panel" class="deal-panel">
  <div id="caption">Exchange</div>
  <div id="close" class="button">X</div>
  <div id="divider" class="divider"></div>
  <div id="buy_label" class="section">Buy</div>
  <div id="buy_0" class="slot"></div>
  <div id="buy_1" class="slot"></div>
  <div id="buy_2" class="slot"></div>
  <div id="buy_3" class="slot"></div>
  <div id="buy_4" class="slot"></div>
  <div id="buy_5" class="slot"></div>
  <div id="buy_6" class="slot"></div>
  <div id="buy_7" class="slot"></div>
  <div id="buy_8" class="slot"></div>
  <div id="buy_9" class="slot"></div>
  <div id="buy_box" class="total-box"><div id="buy_currency" class="amount-label">Zulie</div><div id="buy_total" class="amount">0</div></div>
  <div id="sell_label" class="section">Sell</div>
  <div id="sell_0" class="slot"></div>
  <div id="sell_1" class="slot"></div>
  <div id="sell_2" class="slot"></div>
  <div id="sell_3" class="slot"></div>
  <div id="sell_4" class="slot"></div>
  <div id="sell_5" class="slot"></div>
  <div id="sell_6" class="slot"></div>
  <div id="sell_7" class="slot"></div>
  <div id="sell_8" class="slot"></div>
  <div id="sell_9" class="slot"></div>
  <div id="sell_box" class="total-box"><div id="sell_currency" class="amount-label">Zulie</div><div id="sell_total" class="amount">0</div></div>
  <div id="summary_divider" class="divider"></div>
  <div id="net_label">Net total</div><div id="net_total">0 Zulie</div>
  <div id="confirm" class="button">Confirm trade</div>
</div>
</body>
</rml>
)LRSHOP";
}
}
