// Cheats, each with a place in the settings: off unless the player wants them
#pragma once
struct Cheats { bool ammo, health, jump, magic, razor, rupees, time; }; extern Cheats gCheats;
void cheatsApply(); // each 60th of a second, on the program's thread
