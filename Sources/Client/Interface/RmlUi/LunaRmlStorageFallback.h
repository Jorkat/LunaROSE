#pragma once
#include <string>
namespace LunaRmlStorage
{
inline std::string StorageFallback()
{
    return R"LRBANK(<rml>
<head>
<title>Storage</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; background-color: #202a40; border-width: 1px;
    border-color: #b7d2ef; overflow: hidden; padding: 0;
}
#panel.storage-panel { width: 366px; height: 417px; }
#panel.money-panel { width: 298px; height: 172px; }
#caption {
    position: absolute; left: 11px; top: 3px; height: 30px; line-height: 30px;
    font-size: 19px; font-weight: bold; color: #f0d483; white-space: nowrap;
}
#owner {
    position: absolute; left: 145px; top: 5px; width: 178px; height: 27px;
    line-height: 27px; text-align: right; color: #a6caf0; overflow: hidden; white-space: nowrap;
}
.divider { position: absolute; left: 11px; height: 1px; background-color: #a68a55; }
.storage-panel .divider { width: 344px; }
.money-panel .divider { width: 276px; }
#divider { top: 35px; }
#footer_divider { top: 340px; }
.button {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #34445f;
    color: #d7e2ee; text-align: center; font-size: 13px; overflow: hidden; white-space: nowrap;
}
.button.is-active { background-color: #475b77; color: #f0d483; border-color: #d6ad62; font-weight: bold; }
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #ffffff; }
.button.is-disabled { background-color: #263248; border-color: #455773; color: #8494ac; }
#close { color: #f0d483; font-size: 12px; }
.gold { background-color: #e6ba64; border-color: #f0d483; color: #202a40; font-weight: bold; }
.gold.is-hover { background-color: #f0d483; color: #202a40; }
.gold.is-pressed { background-color: #86662e; color: #ffffff; }
#page_status {
    position: absolute; left: 229px; top: 45px; width: 126px; height: 28px;
    line-height: 28px; text-align: right; color: #f0d483; font-size: 12px;
}
#donate_usage {
    position: absolute; left: 11px; top: 81px; width: 344px; height: 28px;
    text-align: left; line-height: 28px; color: #a6caf0; font-size: 12px;
}
#hover_fill { position: absolute; height: 3px; background-color: #e6ba64; }
.slot {
    position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30;
}
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
#balance {
    position: absolute; left: 11px; top: 346px; width: 342px; height: 23px;
    border-width: 1px; border-color: #455773; background-color: #131d30;
}
#balance_label { position: absolute; left: 7px; top: 0; height: 23px; line-height: 23px; font-size: 11px; color: #a6caf0; }
#balance_value { position: absolute; left: 100px; right: 7px; top: 0; height: 23px; line-height: 23px; text-align: right; white-space: nowrap; overflow: hidden; color: #f0d483; font-weight: bold; }
#available_label { position: absolute; left: 11px; top: 42px; height: 21px; line-height: 21px; color: #a6caf0; font-size: 11px; }
#available_value { position: absolute; left: 86px; right: 11px; top: 42px; height: 21px; line-height: 21px; color: #f0d483; font-weight: bold; text-align: right; white-space: nowrap; overflow: hidden; }
#amount_label { position: absolute; left: 11px; top: 64px; height: 18px; line-height: 18px; font-size: 12px; color: #a6caf0; }
#amount_field {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #131d30;
}
#amount_field.is-focused { border-color: #e6ba64; }
</style>
</head>
<body>
<div id="panel" class="storage-panel">
  <div id="caption">Storage</div>
  <div id="divider" class="divider"></div>
  <div id="owner"></div><div id="close" class="button">X</div>
  <div id="account" class="button">Account</div><div id="donate" class="button">Donate</div><div id="page_status">Page 1 / 8</div>
  <div id="prev" class="button">&lt;</div>
  <div id="page_0" class="button">1</div>
  <div id="page_1" class="button">2</div>
  <div id="page_2" class="button">3</div>
  <div id="page_3" class="button">4</div>
  <div id="page_4" class="button">5</div>
  <div id="page_5" class="button">6</div>
  <div id="page_6" class="button">7</div>
  <div id="page_7" class="button">8</div>
  <div id="next" class="button">&gt;</div><div id="donate_usage"></div><div id="hover_fill"></div>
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
  <div id="footer_divider" class="divider"></div>
  <div id="balance"><div id="balance_label">Stored Zulie</div><div id="balance_value">0</div></div>
  <div id="deposit" class="button gold">Deposit</div><div id="withdraw" class="button">Withdraw</div>
</div>
</body>
</rml>
)LRBANK";
}
inline std::string MoneyFallback()
{
    return R"LRBANK(<rml>
<head>
<title>Storage</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; background-color: #202a40; border-width: 1px;
    border-color: #b7d2ef; overflow: hidden; padding: 0;
}
#panel.storage-panel { width: 366px; height: 417px; }
#panel.money-panel { width: 298px; height: 172px; }
#caption {
    position: absolute; left: 11px; top: 3px; height: 30px; line-height: 30px;
    font-size: 19px; font-weight: bold; color: #f0d483; white-space: nowrap;
}
#owner {
    position: absolute; left: 145px; top: 5px; width: 178px; height: 27px;
    line-height: 27px; text-align: right; color: #a6caf0; overflow: hidden; white-space: nowrap;
}
.divider { position: absolute; left: 11px; height: 1px; background-color: #a68a55; }
.storage-panel .divider { width: 344px; }
.money-panel .divider { width: 276px; }
#divider { top: 35px; }
#footer_divider { top: 340px; }
.button {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #34445f;
    color: #d7e2ee; text-align: center; font-size: 13px; overflow: hidden; white-space: nowrap;
}
.button.is-active { background-color: #475b77; color: #f0d483; border-color: #d6ad62; font-weight: bold; }
.button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.is-pressed { background-color: #86662e; color: #ffffff; }
.button.is-disabled { background-color: #263248; border-color: #455773; color: #8494ac; }
#close { color: #f0d483; font-size: 12px; }
.gold { background-color: #e6ba64; border-color: #f0d483; color: #202a40; font-weight: bold; }
.gold.is-hover { background-color: #f0d483; color: #202a40; }
.gold.is-pressed { background-color: #86662e; color: #ffffff; }
#page_status {
    position: absolute; left: 229px; top: 45px; width: 126px; height: 28px;
    line-height: 28px; text-align: right; color: #f0d483; font-size: 12px;
}
#donate_usage {
    position: absolute; left: 11px; top: 81px; width: 344px; height: 28px;
    text-align: left; line-height: 28px; color: #a6caf0; font-size: 12px;
}
#hover_fill { position: absolute; height: 3px; background-color: #e6ba64; }
.slot {
    position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30;
}
.slot.is-filled { border-color: #a68a55; background-color: #26364c; }
.slot.is-hover { border-color: #f0d483; background-color: #394b67; }
#balance {
    position: absolute; left: 11px; top: 346px; width: 342px; height: 23px;
    border-width: 1px; border-color: #455773; background-color: #131d30;
}
#balance_label { position: absolute; left: 7px; top: 0; height: 23px; line-height: 23px; font-size: 11px; color: #a6caf0; }
#balance_value { position: absolute; left: 100px; right: 7px; top: 0; height: 23px; line-height: 23px; text-align: right; white-space: nowrap; overflow: hidden; color: #f0d483; font-weight: bold; }
#available_label { position: absolute; left: 11px; top: 42px; height: 21px; line-height: 21px; color: #a6caf0; font-size: 11px; }
#available_value { position: absolute; left: 86px; right: 11px; top: 42px; height: 21px; line-height: 21px; color: #f0d483; font-weight: bold; text-align: right; white-space: nowrap; overflow: hidden; }
#amount_label { position: absolute; left: 11px; top: 64px; height: 18px; line-height: 18px; font-size: 12px; color: #a6caf0; }
#amount_field {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #131d30;
}
#amount_field.is-focused { border-color: #e6ba64; }
</style>
</head>
<body>
<div id="panel" class="money-panel">
  <div id="caption">Deposit Zulie</div>
  <div id="divider" class="divider"></div>
  <div id="available_label">Available</div><div id="available_value">0</div>
  <div id="amount_label">Amount</div><div id="amount_field"></div>
  <div id="cancel" class="button">Cancel</div><div id="ok" class="button gold">Deposit</div>
</div>
</body>
</rml>
)LRBANK";
}
}
