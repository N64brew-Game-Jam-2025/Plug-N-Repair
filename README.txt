		-= Plug 'N' Repair (SOURCE CODE) =-
		
	a N64 game made for the N64Brew Game Jam #6:
	https://itch.io/jam/n64brew-game-jam-6

			by Dr. Ludos (2026)

	Get all my other games: 
			http://drludos.itch.io/
	Support my work and get access to betas and prototypes:
			http://www.patreon.com/drludos			


-= ABOUT =-

The N64 has a rich and very friendly homebrew community, centralized on N64Brew Discord community and 
the great N64Squid website. Without all the tools, documentations and help provided by this wonderful community,
I would never have been able to make my own N64 game.
 
So, as a thank you gesture, I like to contribute back to the community and open source my games as often as possible. 
Although the game was created in about 2 months, I spend an extra couple hours to tidy up and heavily comment the code, 
hoping it can help some fellow homebrew developer someday. 
 
Feel free to ask me if you have any question about the code.


-= HOW TO BUILD =-

This game was build using LibDragon "stable" (or "trunk") branch (I used a snapshot from december 2025)
http://libdragon.dev/

With the GCC Mips64 toolchain and Libdragon "stable" library installed and working, 
here are the command lines to build the game:

1) Call the MakeFile associated with the current project
make.exe -f Makefile

2) And clean after it (clear the build dir)
make.exe -f Makefile clean

If everything works, you'll get a "Plug-N-Repair.z64" file, that's the final ROM. It's configured as a NTSC rom, 
but it actually works on either NTSC, PAL or NTSC-on-PAL (PAL60) consoles. The ROM will auto-detect hardware 
and adapt its video display settings accordingly (thanks Libdragon!)

The whole game code is located in a single "Plug-N-Repair.c" file, that is heavily commented to help you read the code.
The assets (sprites, fonts, audio) are located in "assets" folder.
The game is programmed 100% in C, using the wonderful Libdragon library.

I hope you'll enjoy the game, and don't hesitate to ask me if you have any question about the source code!


-= LIBDRAGON PATCH =-

This game applies a small patch to the Libdragon library in order to increase the joypad plugged / plugged detection rate
by the console. The game will also work without this patch, but it's a slightly better experience with it.

By default, Libdragon check whether a Joypad is connected or not on each port one time per second.
This is good, but you may notice a slight "delay" before the game register a change after plugging or unplugging the controller.

I'd like to thank Meeq, one of the lead Libdragon developer, for telling me that this detection rate can
be increased, and explaining how to modify the Libragon library to do so:

- In the source file "joypad.c" (located in the "joybus" folder), you'll find the line:
#define JOYPAD_IDENTIFY_INTERVAL_TICKS TICKS_PER_SECOND

This line define the joypad detection rate at 1 time per second.

- Replace this line with the following one:
#define JOYPAD_IDENTIFY_INTERVAL_TICKS TICKS_PER_SECOND/40

Now, the detection rate have been increased to 40 times per second, matching the game update fixed timestep.
(the game logic updates at 40 times per seconds on any region on the console, while the render will
adapt to 60 times (NTSC) or 50 times (PAL) per second). 

- Remember that this game uses the "trunk" (or "stable") branch. In the preview branch, this
parameter is located in "joybus.c" file instead of "joypad.c" file.

Again, I'd like to thank Meeq a lot for improving my game by fine-tuning Libdragon for it :).

And again, this patch IS NOT mandatory to build and enjoy the game, it will work without it.
But it's a better experience with it: now you can't blame the game "lagging to detect the controller" if you lose!


-= ABOUT =-

This game was made in about two months for the "N64 Brew Jam #6":
https://itch.io/jam/n64brew-game-jam-6

The goal of this jam was to make a N64 game from scratch under the theme "REPAIR".

As you'll see, I took a rather "experimental" approach and tried to make a game that
can be played ONLY by plugging and unplugging a N64 controller on the four N64 ports.

I toyed with several different ideas, but the ones I liked the most were revolving around using the 4 controller ports
in a unique way. Unlike many other retro consoles, the Nintendo 64 is actually able to detect if controllers are connected
or not for each port. So I decided to make a game where you are performing the simplest "repair job" there is: plugging
an electric device. I mean, sometimes, a computer is "not working" simply because someone forgot to plug it in, right?

So here you are, tasked to plug self-repairing laptop computers so they don't run out of battery. I personally think 
that plugging a N64 controller feels quite similar to plugging a power plug. I hope you'll feel the same!


-= LICENSING =-

The source code is released under the MIT license, 

The assets (graphics and audio, with the exception the assets below that were not created by me) are under a Creative Commons CC-BY license. 

Assets used that were created by or derived from the work other people:

Music: Eric Matyas - "Ballons Forever"
https://soundimage.org/positive-upbeat/

Font: Zkhai Creative - "Lazy Repairedhos"
https://www.dafont.com/lazy-repairedhos.font

Laptop graphic based on a illustration by Catalyststuff on Freepik
https://www.freepik.com/free-vector/cute-cat-with-laptop-cartoon-vector-icon-illustration-animal-technology-icon-concept-isolated-premium-vector-flat-cartoon-style_18537593.htm

Sound Effects sources (then edited / modified / remixed for this game - consider the modified version are made released under the same license as their source) :

Kagateni - "advertising futuristic.wav" (CC0)
https://freesound.org/people/Kagateni/sounds/571482/

Oganesson - "Powerup/Powerdown" (CC0)
https://freesound.org/people/oganesson/sounds/555018/ 

Grunz - "success.wav" (CC-BY)
https://freesound.org/people/grunz/sounds/109662/


-= FINAL WORDS =-

If you actually happen to read this source code and have any question about it, 
feel free to get in touch: (my mail address is on this page: http://drludos.itch.io/)

I hope you'll enjoy the game!