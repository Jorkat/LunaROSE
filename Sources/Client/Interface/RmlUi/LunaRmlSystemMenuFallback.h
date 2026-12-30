#pragma once
#include <string>
namespace LunaRmlSystemMenu
{
inline std::string FallbackDocument()
{
    return R"LRsys(<rml>
<head>
<title>LunaROSE - System</title>
<link type="text/rcss" href="../RCSS/theme.rcss" />
<style>
body {
    position: relative; width: 100%; height: 100%; margin: 0; padding: 0;
    font-family: "DejaVu Sans"; font-size: 15px; color: #d7e2ee;
}
#panel {
    position: absolute; width: 288px; height: 278px; padding: 0;
    background-color: #202a40; border-width: 1px; border-color: #b7d2ef;
    overflow: hidden;
}
#caption {
    position: absolute; left: 11px; top: 3px; width: 224px; height: 30px;
    line-height: 30px; font-size: 19px; font-weight: bold; color: #f0d483;
}
#title_line {
    position: absolute; left: 11px; top: 35px; width: 266px; height: 1px;
    background-color: #a68a55;
}
#session_line {
    position: absolute; left: 11px; top: 136px; width: 266px; height: 1px;
    background-color: #455773;
}
.system-button {
    position: absolute; padding: 0; border-width: 1px; border-color: #6d849e;
    background-color: #34445f; color: #d7e2ee;
    font-size: 14px; text-align: center;
}
.system-button.primary {
    background-color: #e6ba64; color: #202a40; border-color: #f0d483;
    font-weight: bold; font-size: 15px;
}
.system-button.danger {
    background-color: #41313f; color: #f0c1b7; border-color: #805c62;
}
#close { color: #f0d483; font-size: 12px; }
.system-button.is-hover { background-color: #506685; color: #f0d483; border-color: #e6ba64; }
.system-button.primary.is-hover { background-color: #f0d483; color: #202a40; border-color: #fff0c1; }
.system-button.danger.is-hover { background-color: #764650; color: #ffffff; border-color: #edac97; }
.system-button.is-pressed { background-color: #86662e; color: #ffffff; border-color: #e6ba64; }
.system-button.primary.is-pressed { background-color: #bc934d; color: #202a40; border-color: #f0d483; }
.system-button.danger.is-pressed { background-color: #58313b; color: #ffffff; border-color: #edac97; }
</style>
</head>
<body>
<div id="panel" class="lr-window">
    <div id="caption" class="lr-title">System</div>
    <div id="close" class="system-button">X</div>
    <div id="title_line"></div>
    <div id="return" class="system-button primary">Return to Game</div>
    <div id="options" class="system-button">Game Options</div>
    <div id="session_line"></div>
    <div id="characters" class="system-button">Character Select</div>
    <div id="logout" class="system-button">Log Out</div>
    <div id="exit" class="system-button danger">Exit Game</div>
</div>
</body>
</rml>
)LRsys";
}
}
