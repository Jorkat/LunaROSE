#pragma once

// Compiled emergency copy. Normal UI assets are still loaded from 3DDATA.
namespace LunaRmlQuest
{
    inline const char* FallbackDocument()
    {
        return R"QUEST_RML(<rml>
<head>
<title>LunaROSE - Quest</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel {
    position: absolute; width: 674px; height: 434px;
    background-color: #202a40; border-width: 1px; border-color: #b7d2ef;
    overflow: hidden; padding: 0;
}
#caption {
    position: absolute; left: 11px; top: 3px; width: 622px; height: 30px;
    line-height: 30px; font-size: 19px; font-weight: bold; color: #f0d483;
}
#divider { position: absolute; left: 11px; top: 35px; width: 652px; height: 1px; background-color: #a68a55; }
#column_divider { position: absolute; left: 231px; top: 43px; width: 1px; height: 380px; background-color: #455773; }
#list_label { position: absolute; left: 11px; top: 45px; width: 145px; line-height: 24px; color: #d7e2ee; font-weight: bold; font-size: 14px; }
#total { position: absolute; left: 160px; top: 45px; width: 65px; line-height: 24px; text-align: right; color: #f0d483; font-size: 13px; }
#list_background { position: absolute; left: 11px; top: 74px; width: 191px; height: 346px; border-width: 1px; border-color: #394b67; background-color: #131d30; }
.quest-button {
    position: absolute; border-width: 1px; border-color: #6d849e; background-color: #394b67;
    color: #d7e2ee; text-align: center; font-size: 13px;
}
.quest-button.is-hover { border-color: #e6ba64; background-color: #506685; color: #f0d483; }
.quest-button.is-pressed { background-color: #86662e; color: #ffffff; }
.quest-button.is-disabled { background-color: #202a40; border-color: #394b67; color: #69798f; }
#close { color: #f0d483; }
#give_up { color: #f0d483; border-color: #a68a55; font-weight: bold; }
#give_up.is-hover { background-color: #67434c; border-color: #edac97; color: #ffffff; }
#give_up.is-disabled { color: #69798f; border-color: #394b67; }
.scroll-button { font-size: 9px; }
.scroll-track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #394b67; }
.scroll-thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
.scroll-thumb.is-hover { background-color: #506685; border-color: #f0d483; }
.quest-row { position: absolute; background-color: #202a40; border-width: 1px; border-color: #455773; }
.quest-row.is-hover { background-color: #29364b; border-color: #a68a55; }
.quest-row.is-selected { background-color: #394b67; border-color: #e6ba64; }
.quest-icon { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; }
.quest-name { position: absolute; color: #d7e2ee; font-size: 13px; line-height: 17px; overflow: hidden; }
.quest-name.is-selected { color: #f0d483; font-weight: bold; }
#quest_title {
    position: absolute; left: 239px; top: 44px; width: 423px; height: 40px;
    line-height: 20px; font-size: 17px; color: #f0d483; font-weight: bold; overflow: hidden;
}
#detail {
    position: absolute; background-color: #131d30; border-width: 1px;
    border-color: #455773; overflow-x: hidden; overflow-y: hidden;
}
#quest_description { margin: 9px 10px 10px 10px; color: #d7e2ee; font-size: 14px; line-height: 19px; }
#empty { position: absolute; left: 239px; top: 162px; width: 423px; text-align: center; font-size: 16px; line-height: 24px; color: #f0d483; }
#empty .empty-hint { color: #a6caf0; font-size: 13px; }
#item_label { position: absolute; left: 239px; top: 302px; width: 423px; line-height: 20px; font-size: 13px; font-weight: bold; color: #a6caf0; }
.quest-slot { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; }
.quest-slot.has-item { border-color: #a68a55; }
.quest-slot.is-hover { border-color: #f0d483; background-color: #29364b; }
.quest-quantity { position: absolute; line-height: 14px; font-size: 11px; font-weight: bold; color: #f0d483; text-align: center; }
#footer_divider { position: absolute; left: 239px; top: 387px; width: 423px; height: 1px; background-color: #455773; }
#timer { position: absolute; left: 239px; top: 396px; width: 265px; height: 18px; line-height: 18px; font-size: 13px; color: #a6caf0; }
#timer.expired { color: #ff9a94; }
#timer_track { position: absolute; left: 239px; top: 417px; width: 263px; height: 5px; background-color: #131d30; border-width: 1px; border-color: #455773; overflow: hidden; }
#timer_fill { position: absolute; left: 0px; top: 0px; height: 5px; background-color: #e6ba64; }

</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="caption" class="lr-title">Quest</div>
    <div id="close" class="quest-button">X</div>
    <div id="divider"></div>
    <div id="list_label">Active quests</div>
    <div id="total"></div>
    <div id="column_divider"></div>
    <div id="list_background"></div>
    <div id="list_up" class="quest-button scroll-button">&#9650;</div>
    <div id="list_track" class="scroll-track"></div>
    <div id="list_thumb" class="scroll-thumb"></div>
    <div id="list_down" class="quest-button scroll-button">&#9660;</div>
    <div id="row_0" class="quest-row"></div>
    <div id="icon_0" class="quest-icon"></div>
    <div id="name_0" class="quest-name"></div>
    <div id="row_1" class="quest-row"></div>
    <div id="icon_1" class="quest-icon"></div>
    <div id="name_1" class="quest-name"></div>
    <div id="row_2" class="quest-row"></div>
    <div id="icon_2" class="quest-icon"></div>
    <div id="name_2" class="quest-name"></div>
    <div id="row_3" class="quest-row"></div>
    <div id="icon_3" class="quest-icon"></div>
    <div id="name_3" class="quest-name"></div>
    <div id="row_4" class="quest-row"></div>
    <div id="icon_4" class="quest-icon"></div>
    <div id="name_4" class="quest-name"></div>
    <div id="row_5" class="quest-row"></div>
    <div id="icon_5" class="quest-icon"></div>
    <div id="name_5" class="quest-name"></div>
    <div id="row_6" class="quest-row"></div>
    <div id="icon_6" class="quest-icon"></div>
    <div id="name_6" class="quest-name"></div>
    <div id="row_7" class="quest-row"></div>
    <div id="icon_7" class="quest-icon"></div>
    <div id="name_7" class="quest-name"></div>
    <div id="quest_title"></div>
    <div id="detail"><div id="quest_description"></div></div>
    <div id="detail_up" class="quest-button scroll-button">&#9650;</div>
    <div id="detail_track" class="scroll-track"></div>
    <div id="detail_thumb" class="scroll-thumb"></div>
    <div id="detail_down" class="quest-button scroll-button">&#9660;</div>
    <div id="empty"><div>No active quests.</div><div class="empty-hint">Accepted quests will appear in the list.</div></div>
    <div id="item_label">Quest items</div>
    <div id="slot_0" class="quest-slot"></div>
    <div id="quantity_0" class="quest-quantity"></div>
    <div id="slot_1" class="quest-slot"></div>
    <div id="quantity_1" class="quest-quantity"></div>
    <div id="slot_2" class="quest-slot"></div>
    <div id="quantity_2" class="quest-quantity"></div>
    <div id="slot_3" class="quest-slot"></div>
    <div id="quantity_3" class="quest-quantity"></div>
    <div id="slot_4" class="quest-slot"></div>
    <div id="quantity_4" class="quest-quantity"></div>
    <div id="slot_5" class="quest-slot"></div>
    <div id="quantity_5" class="quest-quantity"></div>
    <div id="footer_divider"></div>
    <div id="timer"></div>
    <div id="timer_track"><div id="timer_fill"></div></div>
    <div id="give_up" class="quest-button">Give up</div>
</div>
</body>
</rml>
)QUEST_RML";
    }
}
