// Rig ab Werk: vier Moving Heads, ein Varytec LED Hellball 3 RGB und zwei selbst gebaute LeskaLights. Gilt, bis in der Weboberflaeche etwas gespeichert wird.
#pragma once
const char STANDARD_RIG[] = R"JSON({"format":1,"types":[
{"id":"mover-rgbw","name":"Moving Head RGBW","role":"mover","pan":540,"tilt":180,"modes":[
{"name":"11 Kanäle (CH11)","channels":[{"f":"pan"},{"f":"pan_fine"},{"f":"tilt"},{"f":"tilt_fine"},{"f":"speed"},{"f":"dimmer"},{"f":"strobe"},{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"}]},
{"name":"13 Kanäle (CH13)","channels":[{"f":"pan"},{"f":"pan_fine"},{"f":"tilt"},{"f":"tilt_fine"},{"f":"speed"},{"f":"dimmer"},{"f":"strobe"},{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"},{"f":"fixed"},{"f":"fixed"}]}]},
{"id":"diamond-dome-2","name":"LED Diamond Dome MK II","role":"effect","modes":[
{"name":"9 Kanäle","channels":[{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"},{"f":"amber"},{"f":"uv"},{"f":"strobe","min":10},{"f":"rotation","min":128},{"f":"fixed"}]}]},
{"id":"hellball-3","name":"Varytec LED Hellball 3 RGB","role":"effect","separate":true,"modes":[
{"name":"6 Kanäle","channels":[{"f":"strobe","min":255,"max":128},{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"rotation","min":128},{"f":"fixed"}]}]},
{"id":"leskalight-60","name":"LeskaLight 60 LEDs","role":"wash","modes":[
{"name":"8 Kanäle","channels":[{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"strobe","min":255,"max":125},{"f":"sparkle"},{"f":"effect","effects":{"fire":25,"rainbow":77,"meteor":128,"vu":179,"vu_rainbow":230}},{"f":"effect_speed","leds":60},{"f":"effect","effects":{"run_up":128,"run_down":213}}]}]}],
"fixtures":[
{"id":1,"name":"Moving Head 1","type":"mover-rgbw","mode":0,"address":65},
{"id":2,"name":"Moving Head 2","type":"mover-rgbw","mode":0,"address":81},
{"id":3,"name":"Moving Head 3","type":"mover-rgbw","mode":0,"address":97},
{"id":4,"name":"Moving Head 4","type":"mover-rgbw","mode":0,"address":113},
{"id":5,"name":"Hellball","type":"hellball-3","mode":0,"address":157},
{"id":6,"name":"LeskaLight 1","type":"leskalight-60","mode":0,"address":17},
{"id":7,"name":"LeskaLight 2","type":"leskalight-60","mode":0,"address":33}]})JSON";
