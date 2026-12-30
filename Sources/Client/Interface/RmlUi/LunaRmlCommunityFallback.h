#pragma once
namespace LunaRmlCommunity
{
    inline const char* FallbackDocument()
    {
        return R"COMMUNITY_RML(<rml>
<head>
<title>LunaROSE - Community</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body { font-family: Verdana; font-size: 15px; color: #ffffff; }
div { display: block; }
body { position: relative; width: 100%; height: 100%; margin: 0; padding: 0; }
#panel { position: absolute; width: 352px; height: 438px; background-color: #202a40; border-width: 1px; border-color: #b7d2ef; overflow: hidden; padding: 0; }
#caption { position: absolute; left: 11px; top: 3px; width: 304px; height: 30px; line-height: 30px; color: #f0d483; font-size: 19px; font-weight: bold; }
#divider { position: absolute; left: 11px; top: 35px; width: 330px; height: 1px; background-color: #a68a55; }
.community-button { position: absolute; border-width: 1px; border-color: #6d849e; background-color: #394b67; color: #d7e2ee; text-align: center; font-size: 13px; overflow: hidden; }
.community-button.is-active,.community-button.primary { background-color: #e6ba64; color: #202a40; border-color: #f0d483; font-weight: bold; }
.community-button.is-hover { border-color: #f0d483; background-color: #506685; color: #f0d483; }
.community-button.is-pressed { background-color: #86662e; color: #ffffff; }
.community-button.is-disabled { background-color: #202a40; border-color: #394b67; color: #69798f; }
#close { color: #f0d483; }
#secondary.danger { color: #edac97; }
#secondary.danger.is-disabled { color: #69798f; }
#secondary.danger.is-hover { background-color: #67434c; border-color: #edac97; color: #ffffff; }
#list_background { position: absolute; background-color: #131d30; border-width: 1px; border-color: #455773; }
.scroll-button { font-size: 9px; }
.scroll-track { position: absolute; background-color: #131d30; border-width: 1px; border-color: #394b67; }
.scroll-thumb { position: absolute; background-color: #394b67; border-width: 1px; border-color: #6d849e; }
.scroll-thumb.is-hover { background-color: #506685; border-color: #f0d483; }
.community-row { position: absolute; background-color: #202a40; border-width: 1px; border-color: #455773; }
.community-row.is-hover { background-color: #29364b; border-color: #a68a55; }
.community-row.is-selected { background-color: #394b67; border-color: #e6ba64; }
.community-name { position: absolute; color: #d7e2ee; font-size: 14px; line-height: 18px; overflow: hidden; white-space: nowrap; }
.community-name.is-selected { color: #f0d483; font-weight: bold; }
.community-meta { position: absolute; color: #a6caf0; font-size: 11px; line-height: 14px; overflow: hidden; white-space: nowrap; }
.presence { position: absolute; background-color: #75839b; border-radius: 5px; }
.presence.online { background-color: #74c8a4; }
#empty { position: absolute; left: 11px; top: 216px; width: 308px; height: 26px; line-height: 26px; color: #a6caf0; text-align: center; font-size: 14px; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="caption" class="lr-title">Community</div>
    <div id="close" class="community-button">X</div>
    <div id="divider"></div>
    <div id="tab_0" class="community-button">Friend</div>
    <div id="tab_1" class="community-button">Chat</div>
    <div id="tab_2" class="community-button">Mail</div>
    <div id="list_background"></div>
    <div id="scroll_up" class="community-button scroll-button">&#9650;</div>
    <div id="scroll_track" class="scroll-track"></div>
    <div id="scroll_thumb" class="scroll-thumb"></div>
    <div id="scroll_down" class="community-button scroll-button">&#9660;</div>
    <div id="empty"></div>
    <div id="row_0" class="community-row"></div>
    <div id="dot_0" class="presence"></div>
    <div id="name_0" class="community-name"></div>
    <div id="meta_0" class="community-meta"></div>
    <div id="row_1" class="community-row"></div>
    <div id="dot_1" class="presence"></div>
    <div id="name_1" class="community-name"></div>
    <div id="meta_1" class="community-meta"></div>
    <div id="row_2" class="community-row"></div>
    <div id="dot_2" class="presence"></div>
    <div id="name_2" class="community-name"></div>
    <div id="meta_2" class="community-meta"></div>
    <div id="row_3" class="community-row"></div>
    <div id="dot_3" class="presence"></div>
    <div id="name_3" class="community-name"></div>
    <div id="meta_3" class="community-meta"></div>
    <div id="row_4" class="community-row"></div>
    <div id="dot_4" class="presence"></div>
    <div id="name_4" class="community-name"></div>
    <div id="meta_4" class="community-meta"></div>
    <div id="row_5" class="community-row"></div>
    <div id="dot_5" class="presence"></div>
    <div id="name_5" class="community-name"></div>
    <div id="meta_5" class="community-meta"></div>
    <div id="row_6" class="community-row"></div>
    <div id="dot_6" class="presence"></div>
    <div id="name_6" class="community-name"></div>
    <div id="meta_6" class="community-meta"></div>
    <div id="row_7" class="community-row"></div>
    <div id="dot_7" class="presence"></div>
    <div id="name_7" class="community-name"></div>
    <div id="meta_7" class="community-meta"></div>
    <div id="primary" class="community-button primary"></div>
    <div id="secondary" class="community-button"></div>
    <div id="tertiary" class="community-button"></div>
</div>
</body>
</rml>
)COMMUNITY_RML";
    }
}
