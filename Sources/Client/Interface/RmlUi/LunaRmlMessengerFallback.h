#pragma once
namespace LunaRmlMessenger
{
inline const char* FallbackDocument() { return R"MESSENGER_RML(<rml>
<head>
<title>LunaROSE - Messenger</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel { position: absolute; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0; }
#caption { position: absolute; color: #f0d483; font-size: 19px; font-weight: bold; line-height: 30px; overflow: hidden; white-space: nowrap; }
#line { position: absolute; background-color: #a68a55; height: 1px; }
.msg-btn { position: absolute; border-width: 1px; border-color: #6d849e; background-color: #394b67; color: #d7e2ee; text-align: center; font-size: 13px; overflow: hidden; }
.msg-btn.primary,.msg-btn.is-active { background-color: #e6ba64; color: #202a40; border-color: #f0d483; font-weight: bold; }
.msg-btn.is-hover { border-color: #f0d483; background-color: #506685; color: #f0d483; }
.msg-btn.is-pressed { background-color: #86662e; color: #ffffff; }
.msg-btn.is-disabled { background-color: #202a40; border-color: #394b67; color: #69798f; }
#close { color: #f0d483; }
.msg-field { position: absolute; background-color: #131d30; border-width: 1px; border-color: #6d849e; }
.msg-field.focus { border-color: #e6ba64; }
.msg-field.disabled { border-color: #394b67; background-color: #1a2538; }
.label { position: absolute; font-size: 13px; line-height: 19px; color: #b9c9dd; overflow: hidden; white-space: nowrap; }
#label { color: #d7e2ee; }
#label.online { color: #74c8a4; }
#label.offline { color: #a1aebf; }
#log { position: absolute; border-width: 1px; border-color: #455773; background-color: #131d30; overflow-x: hidden; overflow-y: hidden; }
#messages { margin: 7px 9px; color: #d7e2ee; font-size: 13px; line-height: 18px; }
.message { margin-bottom: 4px; white-space: pre-wrap; word-break: break-word; }
#empty { position: absolute; text-align: center; color: #a6caf0; font-size: 13px; line-height: 20px; }
.scroll-button { font-size: 9px; }
#scroll_track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #394b67; }
#scroll_thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
#scroll_thumb.is-hover { background-color: #506685; border-color: #f0d483; }
#capacity { position: absolute; color: #f0d483; font-size: 14px; text-align: center; line-height: 25px; border-width: 1px; border-color: #455773; background-color: #131d30; }
.member { position: absolute; font-size: 13px; line-height: 20px; background-color: #131d30; border-width: 1px; border-color: #455773; color: #d7e2ee; overflow: hidden; white-space: nowrap; padding-left: 6px; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="caption"></div>
    <div id="close" class="msg-btn">X</div>
    <div id="line"></div>
    <div id="label" class="label"></div>
    <div id="entry" class="msg-btn">Members</div>
    <div id="options" class="msg-btn">Options</div>
    <div id="subject_label" class="label">Room name</div>
    <div id="subject" class="msg-field"></div>
    <div id="capacity_label" class="label">Max. players</div>
    <div id="less" class="msg-btn">-</div>
    <div id="capacity"></div>
    <div id="more" class="msg-btn">+</div>
    <div id="make" class="msg-btn primary">Create</div>
    <div id="room_notice" class="label"></div>
    <div id="member_0" class="member"></div>
    <div id="member_1" class="member"></div>
    <div id="member_2" class="member"></div>
    <div id="member_3" class="member"></div>
    <div id="member_4" class="member"></div>
    <div id="member_5" class="member"></div>
    <div id="member_6" class="member"></div>
    <div id="member_7" class="member"></div>
    <div id="log"><div id="messages"></div></div>
    <div id="empty"></div>
    <div id="scroll_up" class="msg-btn scroll-button">&#9650;</div>
    <div id="scroll_track"></div>
    <div id="scroll_thumb"></div>
    <div id="scroll_down" class="msg-btn scroll-button">&#9660;</div>
    <div id="edit" class="msg-field"></div>
    <div id="submit" class="msg-btn primary"></div>
    <div id="cancel" class="msg-btn">Cancel</div>
</div>
</body>
</rml>
)MESSENGER_RML"; }
}
