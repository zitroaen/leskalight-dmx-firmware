// Rig ab Werk: vier Moving Heads und ein LED Diamond Dome MK II. Gilt, bis in der Weboberflaeche etwas gespeichert wird.
#pragma once
const char STANDARD_RIG[] = R"JSON({"format":1,"types":[
{"id":"mover-rgbw","name":"Moving Head RGBW","role":"mover","pan":540,"tilt":180,"modes":[
{"name":"11 Kanäle (CH11)","channels":[{"f":"pan"},{"f":"pan_fine"},{"f":"tilt"},{"f":"tilt_fine"},{"f":"speed"},{"f":"dimmer"},{"f":"strobe"},{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"}]},
{"name":"13 Kanäle (CH13)","channels":[{"f":"pan"},{"f":"pan_fine"},{"f":"tilt"},{"f":"tilt_fine"},{"f":"speed"},{"f":"dimmer"},{"f":"strobe"},{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"},{"f":"fixed"},{"f":"fixed"}]}]},
{"id":"diamond-dome-2","name":"LED Diamond Dome MK II","role":"effect","modes":[
{"name":"9 Kanäle","channels":[{"f":"red"},{"f":"green"},{"f":"blue"},{"f":"white"},{"f":"amber"},{"f":"uv"},{"f":"strobe","min":10},{"f":"rotation","min":128},{"f":"fixed"}]}]}],
"fixtures":[
{"id":1,"name":"Moving Head 1","type":"mover-rgbw","mode":0,"address":113},
{"id":2,"name":"Moving Head 2","type":"mover-rgbw","mode":0,"address":124},
{"id":3,"name":"Moving Head 3","type":"mover-rgbw","mode":0,"address":135},
{"id":4,"name":"Moving Head 4","type":"mover-rgbw","mode":0,"address":146},
{"id":5,"name":"Diamond Dome","type":"diamond-dome-2","mode":0,"address":157}]})JSON";
