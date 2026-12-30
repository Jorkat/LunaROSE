#pragma once

namespace LunaRmlTargetHp
{
    inline const char* FallbackMarkup()
    {
        return R"TARGET_HP(<rml>
<head>
    <title>Target HP</title>
    <style>
body {
    position: absolute;
    left: 0; top: 0; width: 100%; height: 100%;
    margin: 0; padding: 0;
    font-family: "DejaVu Sans";
    pointer-events: none;
}
div { display: block; pointer-events: none; }
#target {
    position: absolute;
    top: 140px; width: 360px; height: 42px;
}
#target_name {
    position: absolute;
    left: 0; top: 0; width: 360px; height: 18px;
    line-height: 18px; font-size: 13px; font-weight: bold;
    color: #d7e2ee; text-align: center;
    font-effect: outline(1px #111827);
    white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
#hp_frame {
    position: absolute;
    left: 0; top: 20px; width: 358px; height: 20px;
    background-color: #131d30;
    border-width: 1px; border-color: #a68a55;
}
#hp_fill {
    position: absolute;
    left: 1px; top: 21px; width: 358px; height: 20px;
    background-color: #a64b51;
}
#hp_highlight {
    position: absolute;
    left: 1px; top: 21px; width: 358px; height: 1px;
    background-color: #da8585;
}
#hp_text {
    position: absolute;
    left: 1px; top: 21px; width: 358px; height: 20px;
    line-height: 20px; font-size: 12px; font-weight: bold;
    color: #ffffff; text-align: center;
    font-effect: outline(1px #172033);
    white-space: nowrap; overflow: hidden;
}
    </style>
</head>
<body>
    <div id="target">
        <div id="target_name"></div>
        <div id="hp_frame"></div>
        <div id="hp_fill"></div>
        <div id="hp_highlight"></div>
        <div id="hp_text"></div>
    </div>
</body>
</rml>)TARGET_HP";
    }
}
