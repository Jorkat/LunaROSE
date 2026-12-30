#pragma once
#include <string>
namespace LunaRmlVending
{
inline std::string ShopFallback()
{
    std::string out;
    out+=R"LRVEND(<rml>
<head>
    <title>Vending Shop</title>
    <link type="text/rcss" href="../RCSS/theme.rcss" />
    <style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel { position: absolute; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; }
#caption { position: absolute; left: 11px; top: 7px; height: 26px; line-height: 26px; font-size: 19px; color: #efd38a; font-weight: bold; }
#divider { position: absolute; top: 36px; left: 11px; height: 1px; background-color: #a68a55; }
#status { position: absolute; font-size: 12px; height: 20px; line-height: 20px; text-align: right; color: #a7b8cc; font-weight: bold; }
#status.open { color: #a2dc9e; }
.label { position: absolute; color: #a7b8cc; font-size: 12px; line-height: 18px; }
.field { position: absolute; background-color: #131d30; border-width: 1px; border-color: #526785; }
.field.focused { border-color: #e6ba64; }
.field.locked { background-color: #25334a; border-color: #495c76; }
#name_text { position: absolute; color: #e2eaf4; font-size: 13px; font-weight: bold; line-height: 22px; word-break: break-word; overflow: hidden; }
#grid { position: absolute; background-color: #151f31; border-width: 1px; border-color: #495c76; }
.slot { position: absolute; background-color: #27354b; border-width: 1px; border-color: #4a5e79; }
.slot.filled { background-color: #31415a; border-color: #7187a0; }
.slot.order { border-color: #8bc69a; }
.slot.selected { border-color: #e6ba64; background-color: #544d38; }
.slot.hover { border-color: #e6ba64; background-color: #3e506c; }
.button {
    position: absolute; padding: 0; background-color: #34445f;
    border-width: 1px; border-color: #6d849e; color: #dce5f0; text-align: center; font-size: 12px;
}
.button.selected { background-color: #43536b; color: #efd38a; )LRVEND";
    out+=R"LRVEND(border-color: #c6a15a; font-weight: bold; }
.button.hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; }
.button.primary { background-color: #b18b46; color: #172033; border-color: #e6ba64; font-weight: bold; }
.button.primary.hover { background-color: #e6ba64; color: #172033; }
.button.primary.pressed { background-color: #9c7538; color: #ffffff; }
.button.danger { background-color: #4c3541; color: #f1c3bd; border-color: #91636a; font-weight: bold; }
.button.danger.hover { background-color: #78505b; border-color: #e8a08d; }
.button.disabled { background-color: #263248; color: #8190a3; border-color: #465672; }
#hint { position: absolute; font-size: 11px; line-height: 14px; color: #a7b8cc; word-break: break-word; overflow: hidden; }
#goods_item { position: absolute; font-size: 15px; font-weight: bold; line-height: 19px; color: #efd38a; word-break: break-word; overflow: hidden; }
#goods_slot { position: absolute; background-color: #31415a; border-width: 1px; border-color: #7187a0; }
    </style>
</head>
<body>
<div id="panel">
    <div id="caption">Vending Shop</div><div id="close" class="button">X</div><div id="divider"></div>
    <div id="status"></div>
    <div id="name_label" class="label">Shop name</div><div id="name_field" class="field"></div><div id="name_text"></div>
    <div id="sale" class="button">Sale</div><div id="buy" class="button">Buy</div><div id="grid"></div>
    <div id="hint"></div><div id="order" class="button"></div>
    <div id="offline" class="button">Offline vending</div><div id="toggle" class="button primary">Start vending</div>
    <div id="slot_0" class="slot"></div>
    <div id="slot_1" class="slot"></div>
    <div id="slot_2" class="slot"></div>
    <div id="slot_3" class="slot"></div>
    <div id="slot_4" class="slot"></div>
    <div )LRVEND";
    out+=R"LRVEND(id="slot_5" class="slot"></div>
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
</div>
</body>
</rml>
)LRVEND";
    return out;
}
inline std::string GoodsFallback()
{
    std::string out;
    out+=R"LRVEND(<rml>
<head>
    <title>Vending Shop</title>
    <link type="text/rcss" href="../RCSS/theme.rcss" />
    <style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel { position: absolute; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; }
#caption { position: absolute; left: 11px; top: 7px; height: 26px; line-height: 26px; font-size: 19px; color: #efd38a; font-weight: bold; }
#divider { position: absolute; top: 36px; left: 11px; height: 1px; background-color: #a68a55; }
#status { position: absolute; font-size: 12px; height: 20px; line-height: 20px; text-align: right; color: #a7b8cc; font-weight: bold; }
#status.open { color: #a2dc9e; }
.label { position: absolute; color: #a7b8cc; font-size: 12px; line-height: 18px; }
.field { position: absolute; background-color: #131d30; border-width: 1px; border-color: #526785; }
.field.focused { border-color: #e6ba64; }
.field.locked { background-color: #25334a; border-color: #495c76; }
#name_text { position: absolute; color: #e2eaf4; font-size: 13px; font-weight: bold; line-height: 22px; word-break: break-word; overflow: hidden; }
#grid { position: absolute; background-color: #151f31; border-width: 1px; border-color: #495c76; }
.slot { position: absolute; background-color: #27354b; border-width: 1px; border-color: #4a5e79; }
.slot.filled { background-color: #31415a; border-color: #7187a0; }
.slot.order { border-color: #8bc69a; }
.slot.selected { border-color: #e6ba64; background-color: #544d38; }
.slot.hover { border-color: #e6ba64; background-color: #3e506c; }
.button {
    position: absolute; padding: 0; background-color: #34445f;
    border-width: 1px; border-color: #6d849e; color: #dce5f0; text-align: center; font-size: 12px;
}
.button.selected { background-color: #43536b; color: #efd38a; )LRVEND";
    out+=R"LRVEND(border-color: #c6a15a; font-weight: bold; }
.button.hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; }
.button.primary { background-color: #b18b46; color: #172033; border-color: #e6ba64; font-weight: bold; }
.button.primary.hover { background-color: #e6ba64; color: #172033; }
.button.primary.pressed { background-color: #9c7538; color: #ffffff; }
.button.danger { background-color: #4c3541; color: #f1c3bd; border-color: #91636a; font-weight: bold; }
.button.danger.hover { background-color: #78505b; border-color: #e8a08d; }
.button.disabled { background-color: #263248; color: #8190a3; border-color: #465672; }
#hint { position: absolute; font-size: 11px; line-height: 14px; color: #a7b8cc; word-break: break-word; overflow: hidden; }
#goods_item { position: absolute; font-size: 15px; font-weight: bold; line-height: 19px; color: #efd38a; word-break: break-word; overflow: hidden; }
#goods_slot { position: absolute; background-color: #31415a; border-width: 1px; border-color: #7187a0; }
    </style>
</head>
<body>
<div id="panel">
    <div id="caption">Vending Shop</div><div id="close" class="button">X</div><div id="divider"></div>
    <div id="goods_slot"></div><div id="goods_item"></div>
    <div id="price_label" class="label">Unit price (Zulie)</div><div id="price" class="field"></div>
    <div id="quantity_label" class="label">Quantity</div><div id="quantity" class="field"></div>
    <div id="cancel" class="button">Cancel</div><div id="confirm" class="button primary">Confirm</div>
</div>
</body>
</rml>
)LRVEND";
    return out;
}
}
