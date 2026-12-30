#pragma once
#include <string>
namespace LunaRmlNpc
{
inline std::string FallbackDocument()
{
    return R"LRnpc(<rml>
<head>
<title>LunaROSE - NPC Dialogue</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 15px; color: #d7e2ee;
}
#panel {
    position: absolute; width: 498px; height: 298px;
    background-color: #202a40; border-width: 1px; border-color: #b7d2ef;
    overflow: hidden; padding: 0;
}
#role {
    position: absolute; left: 36px; top: 9px; width: 426px; height: 23px;
    text-align: center; line-height: 23px; font-size: 14px; color: #ffceae;
    overflow: hidden;
}
#name {
    position: absolute; left: 36px; top: 32px; width: 426px; height: 28px;
    text-align: center; line-height: 28px; font-size: 19px; font-weight: bold; color: #e7ffae;
    overflow: hidden;
}
#name.no-role { top: 20px; color: #00ff00; }
#divider {
    position: absolute; left: 11px; top: 64px; width: 476px; height: 1px;
    background-color: #a68a55;
}
#viewport {
    position: absolute; left: 11px; top: 75px; width: 456px; height: 210px;
    overflow-x: hidden; overflow-y: hidden;
}
#content { display: block; width: 100%; }
.npc-speech {
    display: block; background-color: #131d30; color: #e5edf7;
    border-width: 1px; border-color: #455773; padding: 12px;
    font-size: 14px; line-height: 21px; margin-bottom: 10px;
    word-break: break-word;
}
.npc-choice {
    display: block; background-color: #34445f; color: #e2ebf5;
    border-width: 1px; border-color: #60728f;
    margin-bottom: 5px; padding: 8px 11px;
    font-size: 13px; line-height: 19px; word-break: break-word;
}
.npc-choice:last-child { margin-bottom: 0; }
.npc-choice.is-hover { background-color: #506685; border-color: #e6ba64; color: #f0d483; }
.npc-choice.is-pressed { background-color: #86662e; border-color: #e6ba64; color: #ffffff; }
.npc-choice.is-disabled { background-color: #253247; border-color: #455773; color: #8795a7; }
.npc-number { font-weight: bold; color: #f0d483; }
.npc-scroll-button {
    position: absolute; background-color: #34445f; border-width: 1px;
    border-color: #6d849e; color: #d7e2ee; text-align: center; font-size: 9px;
}
#close { color: #f0d483; font-size: 12px; }
.npc-scroll-button.is-hover { background-color: #506685; border-color: #e6ba64; color: #f0d483; }
.npc-scroll-button.is-pressed { background-color: #86662e; border-color: #e6ba64; }
#track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
#thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
#thumb.is-hover, #thumb.is-pressed { background-color: #506685; border-color: #e6ba64; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="role"></div>
    <div id="name"></div>
    <div id="close" class="npc-scroll-button">X</div>
    <div id="divider"></div>
    <div id="viewport"><div id="content"></div></div>
    <div id="up" class="npc-scroll-button">&#9650;</div>
    <div id="track"></div>
    <div id="thumb"></div>
    <div id="down" class="npc-scroll-button">&#9660;</div>
</div>
</body>
</rml>
)LRnpc";
}
}
