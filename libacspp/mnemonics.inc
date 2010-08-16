// ACS Function Mnemonics

#define CLOSED		0
#define OPEN		1
#define RESPAWN		2
#define DEATH		3
#define ENTER		4
#define PICKUP		5
#define BLUERETURN	6
#define REDRETURN	7
#define WHITERETURN	8
#define LIGHTNING	12
#define UNLOADING	13
#define DISCONNECT	14
#define RETURN		15

#ifndef LANG_ASM
asm { 
#endif

/* Mnemonic Parameter types:
 * 'I' - 32-Bit integer.
 * 'S' - 16-Bit integer.
 * 'B' - 8-Bit integer.
 * '-' - Variable args.
 */

mnemonic 0 nop, ""
mnemonic 1 terminate, ""
mnemonic 2 suspend, ""
mnemonic 3 pushnumber, "I"
mnemonic 4 lspec1, "I"
mnemonic 5 lspec2, "I"
mnemonic 6 lspec3, "I"
mnemonic 7 lspec4, "I"
mnemonic 8 lspec5, "I"
constmnemonic 9 lspec1direct, lspec1, "II"
constmnemonic 10 lspec2direct, lspec2, "III"
constmnemonic 11 lspec3direct, lspec3, "IIII"
constmnemonic 12 lspec4direct, lspec4, "IIIII"
constmnemonic 13 lspec5direct, lspec5, "IIIIII"
mnemonic 14 add, ""
mnemonic 15 subtract, ""
mnemonic 16 multiply, ""
mnemonic 17 divide, ""
mnemonic 18 modulus, ""
mnemonic 19 eq, ""
mnemonic 20 ne, ""
mnemonic 21 lt, ""
mnemonic 22 gt, ""
mnemonic 23 le, ""
mnemonic 24 ge, ""
mnemonic 25 assignscriptvar, "I"
mnemonic 26 assignmapvar, "I"
mnemonic 27 assignworldvar, "I"
mnemonic 28 pushscriptvar, "I"
mnemonic 29 pushmapvar, "I"
mnemonic 30 pushworldvar, "I"
mnemonic 31 addscriptvar, "I"
mnemonic 32 addmapvar, "I"
mnemonic 33 addworldvar, "I"
mnemonic 34 subscriptvar, "I"
mnemonic 35 submapvar, "I"
mnemonic 36 subworldvar, "I"
mnemonic 37 mulscriptvar, "I"
mnemonic 38 mulmapvar, "I"
mnemonic 39 mulworldvar, "I"
mnemonic 40 divscriptvar, "I"
mnemonic 41 divmapvar, "I"
mnemonic 42 divworldvar, "I"
mnemonic 43 modscriptvar, "I"
mnemonic 44 modmapvar, "I"
mnemonic 45 modworldvar, "I"
mnemonic 46 incscriptvar, "I"
mnemonic 47 incmapvar, "I"
mnemonic 48 incworldvar, "I"
mnemonic 49 decscriptvar, "I"
mnemonic 50 decmapvar, "I"
mnemonic 51 decworldvar, "I"
mnemonic 52 goto, "I"
mnemonic 53 ifgoto, "I"
mnemonic 54 drop, ""
mnemonic 55 delay, ""
constmnemonic 56 delaydirect, delay, "I"
mnemonic 57 random, ""
constmnemonic 58 randomdirect, random, "II"
mnemonic 59 thingcount, ""
constmnemonic 60 thingcountdirect, thingcount, "II"
mnemonic 61 tagwait, ""
constmnemonic 62 tagwaitdirect, tagwait, "I"
mnemonic 63 polywait, ""
constmnemonic 64 polywaitdirect, polywait, "I"
mnemonic 65 changefloor, ""
constmnemonic 66 changefloordirect, changefloor, "II"
mnemonic 67 changeceiling, ""
constmnemonic 68 changeceilingdirect, changeceiling, "II"
mnemonic 69 restart, ""
mnemonic 70 andlogical, ""
mnemonic 71 orlogical, ""
mnemonic 72 andbitwise, ""
mnemonic 73 orbitwise, ""
mnemonic 74 eorbitwise, ""
mnemonic 75 negatelogical, ""
mnemonic 76 lshift, ""
mnemonic 77 rshift, ""
mnemonic 78 unaryminus, ""
mnemonic 79 ifnotgoto, "I"
mnemonic 80 lineside, ""
mnemonic 81 scriptwait, ""
constmnemonic 82 scriptwaitdirect, scriptwait, "I"
mnemonic 83 clearlinespecial, ""
mnemonic 84 casegoto, "II"
mnemonic 85 beginprint, ""
mnemonic 86 endprint, ""
mnemonic 87 printstring, ""
mnemonic 88 printnumber, ""
mnemonic 89 printcharacter, ""
mnemonic 90 playercount, ""
mnemonic 91 gametype, ""
mnemonic 92 gameskill, ""
mnemonic 93 timer, ""
mnemonic 94 sectorsound, ""
mnemonic 95 ambientsound, ""
mnemonic 96 soundsequence, ""
mnemonic 97 setlinetexture, ""
mnemonic 98 setlineblocking, ""
mnemonic 99 setlinespecial, ""
mnemonic 100 thingsound, ""
mnemonic 101 endprintbold, ""
mnemonic 175 pushbytes, "B-"
mnemonic 351 callfunc, "BS"

#ifndef LANG_ASM
}
#endif
