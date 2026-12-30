#pragma once
#include <string>
namespace LunaRmlHelp {
inline std::string FallbackDocument() {
    std::string s;
    s += R"LR36(<rml>
<head>
    <title>LunaROSE - Help</title>
    <link type="text/rcss" href="../RCSS/theme.rcss" />
    <style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 13px; color: #d7e2ee;
}
#panel {
    position: absolute; width: 778px; height: 508px; padding: 0;
    border-width: 1px; border-color: #b7d2ef;
    background-color: #202a40; overflow: hidden;
}
#caption {
    position: absolute; left: 11px; top: 7px;
    font-size: 19px; line-height: 26px; font-weight: bold; color: #efd38a;
}
#source {
    position: absolute; top: 10px; height: 22px; line-height: 22px;
    font-size: 12px; color: #a7b8cc; text-align: right;
}
#divider { position: absolute; top: 37px; left: 11px; height: 1px; background-color: #a68a55; }
#search {
    position: absolute; padding: 0; background-color: #131d30;
    border-width: 1px; border-color: #526785;
}
#search.focused { border-color: #e6ba64; }
#placeholder {
    position: absolute; left: 7px; top: 3px; height: 21px; line-height: 21px;
    color: #91a3bb; font-size: 12px;
}
.help-pane {
    position: absolute; padding: 0; background-color: #151f31;
    border-width: 1px; border-color: #495c76;
}
.help-view { position: absolute; overflow-x: hidden; overflow-y: hidden; }
#topics,#article { display: block; width: 100%; }
.topic-row {
    display: block; padding: 8px 8px; margin-bottom: 4px;
    line-height: 18px; font-size: 13px; color: #dce5f0;
    background-color: #25334a; border-width: 1px; border-color: #40516b;
    word-break: break-word;
}
.topic-row.category {
    background-color: #2e3e57; font-weight: bold; color: #d1dff0;
    border-color: #526785;
}
.topic-row.selected {
    background-color: #414657; color: #f1d58a;
    border-color: #ba9b57; border-left-width: 3px;
}
.topic-row.hover { background-color: #3e506c; border-color: #d5b16a; }
.topic-row.pressed { background-color: #795b2d; color: #fff1d2; }
.topic-marker { color: #e9c779; font-weight: bold; }
.article-pad { padding: 8px 10px 12px 9px; }
.article-path {
    font-size: 12px; color: #a0b2c8; line-height: 18px;
    margin-bottom: 5px; word-break: break-word;
}
.article-title {
    font-size: 21px; font-weight: bold; color: #efd38a;
    line-height: 27px; word-break: break-word; margin-bottom: 10px;
}
.article-rule { height: 1px; background-color: #8d774c; margin-bottom: 13px; }
.article-text {
    font-size: 14px; color: #e3ebf5; line-height: 22px;
    word-break: break-word; white-)LR36";
    s += R"LR36(space: pre-wrap;
}
.empty { padding: 9px; color: #a4b4c8; line-height: 19px; word-break: break-word; }
.help-button {
    position: absolute; padding: 0; background-color: #34445f;
    border-width: 1px; border-color: #6d849e; color: #e4d094;
    text-align: center; font-size: 12px;
}
.help-button.hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.help-button.pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; }
.help-button.disabled { background-color: #253247; color: #8795a7; border-color: #455773; }
.scroll-button { font-size: 9px; color: #d7e2ee; }
.scroll-track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
.scroll-thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
.scroll-thumb.hover,.scroll-thumb.pressed { background-color: #506685; border-color: #e6ba64; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="caption">Help</div>
    <div id="source"></div>
    <div id="minimize" class="help-button">-</div>
    <div id="close" class="help-button">X</div>
    <div id="divider"></div>
    <div id="search"><div id="placeholder">Search help...</div></div>
    <div id="clear" class="help-button">X</div>
    <div id="topic_panel" class="help-pane"></div>
    <div id="article_panel" class="help-pane"></div>
    <div id="left_view" class="help-view"><div id="topics"></div></div>
    <div id="right_view" class="help-view"><div id="article"></div></div>
    <div id="left_up" class="help-button scroll-button">&#9650;</div>
    <div id="left_track" class="scroll-track"></div>
    <div id="left_thumb" class="scroll-thumb"></div>
    <div id="left_down" class="help-button scroll-button">&#9660;</div>
    <div id="right_up" class="help-button scroll-button">&#9650;</div>
    <div id="right_track" class="scroll-track"></div>
    <div id="right_thumb" class="scroll-thumb"></div>
    <div id="right_down" class="help-button scroll-button">&#9660;</div>
</div>
</body>
</rml>
)LR36";
    return s;
}
}
