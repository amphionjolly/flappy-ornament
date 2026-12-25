# flappy-ornament
## whats this
this is basically an something which features game dev and hardware/pcb designing. it an pcb ornament, driven by esp32, have a oled screen in which the game flappy santa (like flappy bird) could be played using the push buttons. for the ornament itself, the leds are rgband could either work as standalone or behave acording to the gameplay. the whole board gets power through usb c. the game code and logic is written on cpp.

## how to use
get yourself the pcb printed and assembled (printing and pcba). give power to the board. flash "main.cpp" to the esp32 wroom 1. select the standalone or game mode using the MODE switch(refer schematic). for playing the game, use the FLAP button to like fly up like flappy bird. use BOOT butto to reset.

## extra requirement
a cmos oled ic of 0.96 inch is required as the screen, which should be connected to the 4 pin connector J2. the best model is for this is "SSD1306" . it isnt mentioned or added in the schematic or pcb directly as this is a *external* requirement. 

#images

schematic
https://cdn.hackclub.com/01a2aa7f-7d7c-7588-8917-27ad4b6f9656/image.png

pcb dev
https://cdn.hackclub.com/01a2aa7f-7d7c-7588-8917-27ad4b6f9656/image.png

pcb view
https://cdn.hackclub.com/01a2aa7f-7d7c-7588-8917-27ad4b6f9656/image.png

## bom
[https://github.com/amphionjolly/flappy-ornament/bom.csv]

estimated total built cost is ~40 USD including pcba, components, external requirment, fab.

## ai usage and my own work
(yes, i had to include this)

ai help was used for the code, for "main.cpp" . the first few lines which is till and including defining constants was written by me. for the remaining, the main function and logic, *ai assistance was used*. its also to be said that i completely gone through the entire code, and understood what each part does and its use/aim, even though not exact code word. the primary reason for this is that im not well experienced in c or cpp. still effort was took to learn basics of cpp. while thats the truth for code, absolutely NO AI was used for making the schematic, pcb, routing, footprint, assignment, and all other stuff in kicad. all of it is done solely by me. no assistance was took at all. majority of the work i done is from kicad.
still this is NOT a vibecoded or heavily ai-assisted project at  all. genuine effort was took in the development of this project. once again, ai was only used in the coding part of this project for main.cpp .

thats it
_:)_


