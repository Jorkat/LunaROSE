#pragma once
#include <string>
namespace LunaRmlCreateClan
{
inline std::string FallbackDocument()
{
    std::string out;
    out+=R"LRCLAN(<rml>
<head>
    <title>Create Clan</title>
    <link type="text/rcss" href="../RCSS/theme.rcss" />
    <style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel { position: absolute; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; }
#caption { position: absolute; left: 11px; top: 7px; height: 26px; line-height: 26px; font-size: 19px; color: #efd38a; font-weight: bold; }
.line { position: absolute; background-color: #a68a55; height: 1px; }
.label { position: absolute; color: #a7b8cc; font-size: 12px; line-height: 18px; }
.section { position: absolute; color: #efd38a; font-size: 14px; font-weight: bold; line-height: 20px; }
.field { position: absolute; background-color: #131d30; border-width: 1px; border-color: #526785; }
.field.focused { border-color: #e6ba64; }
.placeholder { position: absolute; color: #7c90aa; font-size: 12px; line-height: 18px; }
#preview_card { position: absolute; background-color: #192437; border-width: 1px; border-color: #495c76; }
#preview_label { text-align: center; }
#preview_slot { position: absolute; background-color: #101927; border-width: 1px; border-color: #c6a15a; }
.grid { position: absolute; background-color: #151f31; border-width: 1px; border-color: #495c76; }
.tile { position: absolute; background-col)LRCLAN";
    out+=R"LRCLAN(or: #29374d; border-width: 1px; border-color: #60738b; }
.tile.filled { background-color: #354661; border-color: #798ba1; }
.tile.selected { background-color: #635434; border-color: #efd38a; }
.tile.hover { background-color: #526683; border-color: #e6ba64; }
.tile.selected.hover { background-color: #76613a; border-color: #fff0b0; }
.page { position: absolute; text-align: center; font-size: 12px; line-height: 25px; color: #b8c8da; }
.button {
    position: absolute; padding: 0; background-color: #34445f;
    border-width: 1px; border-color: #6d849e; color: #dce5f0;
    text-align: center; font-size: 12px;
}
.button.hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.button.pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; }
.button.primary { background-color: #b18b46; color: #172033; border-color: #e6ba64; font-weight: bold; }
.button.primary.hover { background-color: #e6ba64; color: #172033; }
.button.primary.pressed { background-color: #9c7538; color: #ffffff; }
.button.disabled { background-color: #263248; color: #8190a3; border-color: #465672; }
.requirement { position: absolute; color: #a7b8cc; font-size: 12px; line-height: 18px; }
.requirement.met { color: #a2dc9e; }
.requirement.unmet { color: #e49a92; }
    </style>
</head>
<body>
<div id="panel">
    <div id="caption">Create Clan</div><div id="close" class="button">X</d)LRCLAN";
    out+=R"LRCLAN(iv><div id="divider" class="line"></div>
    <div id="name_label" class="label">Clan name</div><div id="name_field" class="field"></div><div id="name_hint" class="placeholder">Enter clan name</div>
    <div id="slogan_label" class="label">Clan slogan</div><div id="slogan_field" class="field"></div><div id="slogan_hint" class="placeholder">Enter clan slogan</div>
    <div id="preview_card"></div><div id="preview_label" class="label">Emblem preview</div><div id="preview_slot"></div>
    <div id="random" class="button">Randomize</div>
    <div id="symbol_label" class="section">Symbol</div><div id="back_label" class="section">Background</div>
    <div id="symbol_grid" class="grid"></div><div id="back_grid" class="grid"></div>
    <div id="symbol_0" class="tile"></div>
    <div id="symbol_1" class="tile"></div>
    <div id="symbol_2" class="tile"></div>
    <div id="symbol_3" class="tile"></div>
    <div id="symbol_4" class="tile"></div>
    <div id="symbol_5" class="tile"></div>
    <div id="symbol_6" class="tile"></div>
    <div id="symbol_7" class="tile"></div>
    <div id="symbol_8" class="tile"></div>
    <div id="symbol_9" class="tile"></div>
    <div id="symbol_10" class="tile"></div>
    <div id="symbol_11" class="tile"></div>
    <div id="symbol_12" class="tile"></div>
    <div id="symbol_13" class="tile"></div>
    <div id="symbol_14" class="tile"></div>
    <div id="symbo)LRCLAN";
    out+=R"LRCLAN(l_15" class="tile"></div>
    <div id="symbol_16" class="tile"></div>
    <div id="symbol_17" class="tile"></div>
    <div id="symbol_18" class="tile"></div>
    <div id="symbol_19" class="tile"></div>
    <div id="symbol_20" class="tile"></div>
    <div id="symbol_prev" class="button">Prev</div><div id="symbol_page" class="page"></div><div id="symbol_next" class="button">Next</div>
    <div id="back_0" class="tile"></div>
    <div id="back_1" class="tile"></div>
    <div id="back_2" class="tile"></div>
    <div id="back_3" class="tile"></div>
    <div id="back_4" class="tile"></div>
    <div id="back_5" class="tile"></div>
    <div id="back_6" class="tile"></div>
    <div id="back_7" class="tile"></div>
    <div id="back_8" class="tile"></div>
    <div id="back_9" class="tile"></div>
    <div id="back_10" class="tile"></div>
    <div id="back_11" class="tile"></div>
    <div id="back_12" class="tile"></div>
    <div id="back_13" class="tile"></div>
    <div id="back_14" class="tile"></div>
    <div id="back_15" class="tile"></div>
    <div id="back_16" class="tile"></div>
    <div id="back_17" class="tile"></div>
    <div id="back_18" class="tile"></div>
    <div id="back_19" class="tile"></div>
    <div id="back_20" class="tile"></div>
    <div id="back_prev" class="button">Prev</div><div id="back_page" class="page"></div><div id="back_next" class="button">Next</div>
    <div)LRCLAN";
    out+=R"LRCLAN( id="footer_line" class="line"></div>
    <div id="require_label" class="label">Requirements</div>
    <div id="level" class="requirement">Level 30</div><div id="money" class="requirement">1,000,000 Zulie</div>
    <div id="cancel" class="button">Cancel</div><div id="confirm" class="button primary">Create Clan</div>
</div>
</body>
</rml>
)LRCLAN";
    return out;
}
}
