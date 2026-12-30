#pragma once
#include <string>
namespace LunaRmlEvent {
inline std::string FallbackDocument() {
    std::string s;
    s += R"LR35(<rml>
<head>
<title>LunaROSE - Event</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 14px; color: #d7e2ee;
}
#panel {
    position: absolute; width: 518px; height: 278px; padding: 0;
    background-color: #202a40; border-width: 1px; border-color: #b7d2ef;
    overflow: hidden;
}
#heading {
    position: absolute; left: 11px; top: 10px; width: 462px;
    font-size: 19px; line-height: 23px; font-weight: bold; color: #efd38a;
    word-break: break-word; white-space: normal;
}
#divider {
    position: absolute; left: 11px; top: 39px; width: 496px; height: 1px;
    background-color: #a68a55;
}
#viewport {
    position: absolute; left: 11px; top: 45px; width: 476px; height: 180px;
    overflow-x: hidden; overflow-y: hidden;
}
#content { display: block; width: 100%; }
.event-full-title {
    display: block; font-size: 17px; line-height: 22px; font-weight: bold;
    color: #efd38a; word-break: break-word; margin-bottom: 12px;
}
.event-script {
    display: block; background-color: #131d30; color: #e5edf7;
    border-width: 1px; border-color: #455773; padding: 11px;
    font-size: 14px; line-height: 21px; margin-bottom: 10px;
    word-break: break-word;
}
.event-row {
    display: block; background-color: #2e3c55; color: #e2ebf5;
    border-width: 1px; border-color: #536783; border-left-width: 3px;
    border-left-color: #7d8fa8; margin-bottom: 5px; padding: 8px 11px;
    font-size: 14px; line-height: 20px; word-break: break-word;
}
.event-row:last-child { margin-bottom: 0; }
.event-row.is-hover {
    background-color: #415573; border-color: #d7b368; color: #f0d483;
}
.event-row.is-pressed { background-color: #795b2d; border-color: #e6ba64; color: #ffffff; }
.event-row.is-disabled { background-color: #253247; border-color: #455773; color: #8795a7; }
.event-number { color: #efd38a; font-weight: bold; }
.event-button {
    position: absolute; background-color: #34445f; border-width: 1px;
    border-color: #6d849e; color: #d7e2ee; text-align: center; font-size: 9px;
}
#close { color: #efd38a; font-size: 12px; }
.event-button.is-hover { background-color: #506685; border-color: #e6ba64; color: #efd38a; }
.event-button.is-pressed { background-color: #86662e; border-color: #e6ba64; }
#track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
#thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
#thumb.is-hover, #thumb.is-pressed { background-color: #506685; border-color: #e6ba64; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="heading"></div>
    <div id="close" class="event-button">X</div>
    <div id="divider"></div>
    <div id="viewport"><div id="content"></div></div>
    <div id="up" class="event-button">&#9650;</div>
    <div id="track"></div>
    <div id="thumb"></div>
    <div id="down" class="event-button">&#9660;</div>
</div>
</body>
</rml>
)LR35";
    return s;
}
}
