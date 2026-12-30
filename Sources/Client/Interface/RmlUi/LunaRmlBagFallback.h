#pragma once
#include <string>
namespace LunaRmlBag
{
inline std::string FallbackDocument()
{
    std::string out;
    out+=R"LRBAG(<rml>
<head>
    <title>Bag Preview</title>
    <link type="text/rcss" href="../RCSS/theme.rcss" />
    <style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; background-color: #202a40; border-width: 1px;
    border-color: #b7d2ef; overflow: hidden;
}
#caption {
    position: absolute; font-size: 17px; line-height: 20px;
    font-weight: bold; color: #efd38a; word-break: break-word; overflow: hidden;
}
#divider { position: absolute; background-color: #a68a55; height: 1px; }
#search { position: absolute; background-color: #131d30; border-width: 1px; border-color: #526785; }
#search.focused { border-color: #e6ba64; }
#placeholder { position: absolute; left: 7px; top: 4px; height: 20px; line-height: 20px; color: #91a3bb; font-size: 12px; }
#grid { position: absolute; background-color: #151f31; border-width: 1px; border-color: #495c76; }
#empty { position: absolute; text-align: center; color: #a7b8cc; font-size: 13px; line-height: 20px; }
#count { position: absolute; font-size: 12px; line-height: 20px; color: #efd38a; font-weight: bold; }
#range { position: absolute; font-size: 11px; line-height: 20px; color: #a7b8cc; text-align: right; }
.tile { position: absolute; background-color: #25334a; border-width: 1px; border-color: #526785; }
.tile.hover { background-color: #3e506c; border-color: #e6ba64; }
.quantity { position: absolute; color: #d7e2ee; text-align: right; font-size: 10px; line-height: 12px; }
.button {
    position: absolute; padding: 0; background-color: #34445f;
    border-width: 1px; border-color: #6d849e; color: #e4d094; text-align: center; font-size: 12px;
}
.button.hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; })LRBAG";
    out+=R"LRBAG(
.button.disabled { background-color: #253247; color: #8795a7; border-color: #455773; }
.arrow { font-size: 9px; color: #d7e2ee; }
#track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
#thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
#thumb.hover,#thumb.pressed { background-color: #506685; border-color: #e6ba64; }
    </style>
</head>
<body>
<div id="panel">
    <div id="caption">Bag Preview</div><div id="close" class="button">X</div>
    <div id="divider"></div>
    <div id="search"><div id="placeholder">Search items...</div></div><div id="clear" class="button">X</div>
    <div id="grid"></div><div id="empty">No items available.</div>
    <div id="up" class="button arrow">^</div><div id="track"></div><div id="thumb"></div><div id="down" class="button arrow">v</div>
    <div id="count"></div><div id="range"></div>
    <div id="tile_0" class="tile"></div><div id="qty_0" class="quantity"></div>
    <div id="tile_1" class="tile"></div><div id="qty_1" class="quantity"></div>
    <div id="tile_2" class="tile"></div><div id="qty_2" class="quantity"></div>
    <div id="tile_3" class="tile"></div><div id="qty_3" class="quantity"></div>
    <div id="tile_4" class="tile"></div><div id="qty_4" class="quantity"></div>
    <div id="tile_5" class="tile"></div><div id="qty_5" class="quantity"></div>
    <div id="tile_6" class="tile"></div><div id="qty_6" class="quantity"></div>
    <div id="tile_7" class="tile"></div><div id="qty_7" class="quantity"></div>
    <div id="tile_8" class="tile"></div><div id="qty_8" class="quantity"></div>
    <div id="tile_9" class="tile"></div><div id="qty_9" class="quantity"></div>
    <div id="tile_10" class="tile"></div><div id="qty_10" class="quantity"></div>
    <div id="tile_11" class="tile"></div><div id="qty_11" class="quantity"></div>
    <div id=")LRBAG";
    out+=R"LRBAG(tile_12" class="tile"></div><div id="qty_12" class="quantity"></div>
    <div id="tile_13" class="tile"></div><div id="qty_13" class="quantity"></div>
    <div id="tile_14" class="tile"></div><div id="qty_14" class="quantity"></div>
    <div id="tile_15" class="tile"></div><div id="qty_15" class="quantity"></div>
    <div id="tile_16" class="tile"></div><div id="qty_16" class="quantity"></div>
    <div id="tile_17" class="tile"></div><div id="qty_17" class="quantity"></div>
    <div id="tile_18" class="tile"></div><div id="qty_18" class="quantity"></div>
    <div id="tile_19" class="tile"></div><div id="qty_19" class="quantity"></div>
    <div id="tile_20" class="tile"></div><div id="qty_20" class="quantity"></div>
    <div id="tile_21" class="tile"></div><div id="qty_21" class="quantity"></div>
    <div id="tile_22" class="tile"></div><div id="qty_22" class="quantity"></div>
    <div id="tile_23" class="tile"></div><div id="qty_23" class="quantity"></div>
    <div id="tile_24" class="tile"></div><div id="qty_24" class="quantity"></div>
    <div id="tile_25" class="tile"></div><div id="qty_25" class="quantity"></div>
    <div id="tile_26" class="tile"></div><div id="qty_26" class="quantity"></div>
    <div id="tile_27" class="tile"></div><div id="qty_27" class="quantity"></div>
    <div id="tile_28" class="tile"></div><div id="qty_28" class="quantity"></div>
    <div id="tile_29" class="tile"></div><div id="qty_29" class="quantity"></div>
    <div id="tile_30" class="tile"></div><div id="qty_30" class="quantity"></div>
    <div id="tile_31" class="tile"></div><div id="qty_31" class="quantity"></div>
    <div id="tile_32" class="tile"></div><div id="qty_32" class="quantity"></div>
    <div id="tile_33" class="tile"></div><div id="qty_33" class="quantity"></div>
    <div id="tile_34" class="tile"></div><div id="qty_34" class="quantity"></div>
    <div id="tile_35" class)LRBAG";
    out+=R"LRBAG(="tile"></div><div id="qty_35" class="quantity"></div>
    <div id="tile_36" class="tile"></div><div id="qty_36" class="quantity"></div>
    <div id="tile_37" class="tile"></div><div id="qty_37" class="quantity"></div>
    <div id="tile_38" class="tile"></div><div id="qty_38" class="quantity"></div>
    <div id="tile_39" class="tile"></div><div id="qty_39" class="quantity"></div>
    <div id="tile_40" class="tile"></div><div id="qty_40" class="quantity"></div>
    <div id="tile_41" class="tile"></div><div id="qty_41" class="quantity"></div>
</div>
</body>
</rml>
)LRBAG";
    return out;
}
}
