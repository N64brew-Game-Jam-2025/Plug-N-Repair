/*
				-= Plug 'N' Repair =-
		
	a N64 game made for the N64Brew Game Jam #6:
	https://itch.io/jam/n64brew-game-jam-6

				by Dr. Ludos (2026)

	Get all my other games: 
			http://drludos.itch.io/
	Support my work and get access to betas and prototypes:
			http://www.patreon.com/drludos			
	
	Music: Eric Matyas - "Ballons Forever"
	https://soundimage.org/positive-upbeat/
	
	Font: Zkhai Creative - "Lazy Repairedhos"
	https://www.dafont.com/lazy-repairedhos.font
	
	Laptop graphic based on a illustration by Catalyststuff on Freepik
	https://www.freepik.com/free-vector/cute-cat-with-laptop-cartoon-vector-icon-illustration-animal-technology-icon-concept-isolated-premium-vector-flat-cartoon-style_18537593.htm
	
	Sound Effects sources (then edited / modified / remixed for this game) :
	
	Kagateni - "advertising futuristic.wav" (CC0)
	https://freesound.org/people/Kagateni/sounds/571482/
	
	Oganesson - "Powerup/Powerdown" (CC0)
	https://freesound.org/people/oganesson/sounds/555018/ 
	
	Grunz - "success.wav" (CC-BY)
	https://freesound.org/people/grunz/sounds/109662/
*/	

//Include libraries
#include <stdio.h>
#include <libdragon.h>

//==========================================
//================  ASSETS ==================
//==========================================

//-= GRAPHICS ASSETS =-

//Sprites
static sprite_t *sprite_bg; //Main background image
static sprite_t *sprite_border; //Screen border (with safe area), drawn on top of everything else
static sprite_t *sprite_laptop; //Laptop
static sprite_t *sprite_plugged1; //Cable plugged to port 1
static sprite_t *sprite_plugged2; //Cable plugged to port 2
static sprite_t *sprite_plugged3; //Cable plugged to port 3
static sprite_t *sprite_plugged4; //Cable plugged to port 4
static sprite_t *sprite_powerbar_bg; //Power charging GUI bar background and frame
static sprite_t *sprite_powerbar_fill; //Power charing GUI bar inside fill

static sprite_t *sprite_gameover; //Game Over text
static sprite_t *sprite_title; //Title Screen Logo

//Fonts
static rdpq_font_t *font;
static rdpq_font_t *fontGUI;

//-= AUDIO ASSETS =-

//Sound effects
static wav64_t sfx_gameover;
static wav64_t sfx_complete;
static wav64_t sfx_highscore;
static wav64_t sfx_charging;
static wav64_t sfx_music;

//==========================================
//==============  VARIABLES  ================
//==========================================

//Iterators variables
uint16_t i, j; //unsigned 16 bits
int16_t k, l; //signed 16 bits

//Timestep calculation variables
//They are used to fix the timestep of the game update loop while the game render loop is "uncapped" (so it can be 60hz (ntsc), 50hz (pal), or lower if the game lags, while the gameplay will keep on updating at the same fixed rate)
//The timestep is computed in "CPU ticks" (actual N64 CPU ticks, as libdragon can use them as a reliable timing source) and stored as such in the variables
uint32_t timestep_bank; //Variable storing the total time (cpu ticks) elapsed since the last "game update"
uint32_t timestep_before; //Variable storing the previous timestamp (cpu ticks) when the last iteration of the main program loop happened
uint32_t timestep_rate; //Amount of time (cpu ticks) to reach to trigger a "gameplay update" (this value is computed from a "milliseconds value" that is then converted into a CPU ticks threshold)
				//So for example if "timestep_rate" is computed from a value of 25 milliseconds, it means that the game will update at a fixed timestep of 1000 / 25 = 40 times per seconds
				//The reason we don't use a define but a variable for this value is that the CPU frequency can vary between console models, so we need to define this value at runtime when we know the current machine CPU frequency (libdragon exposes this value, very useful!)

uint32_t timestep_fps_start; //Variable used to store the beginning of a new second to count gameplay ticks per seconds
uint32_t timestep_fps_done; //Variable used to store the current number of timesteps (game update loops) computed since the last reset to track timesteps "fps"
uint8_t timestep_fps; //Store the current "fps" of the game update ticks (timesteps)

//Game State : ( 0 : How to play / 1 : Gameplay / 2 : Gameover / 3 : Title)
uint8_t STATE;

//Current connected joypad port (0: no joypad attached / 1: port 1 / 2: port 2 / 3: port 3 / 4: port 4 / 10 : more than 1 joypad connected at once) 
uint8_t PLUGGED;
//Previouly connected state (one frame before the current frame, even if it's the same value)
uint8_t PLUGGED_LASTFRAME;
//Previouly different connected state (only record the last different value)
uint8_t PLUGGED_LASTCHANGE;

//Player variables
uint16_t score; //Player score
uint16_t highscore; //Player highscore
uint8_t isHighscore; //1 if player make a new highscore, else 0 if no new record has been achieved

//Foes (a.k.a. laptops to repair)
typedef struct {
	uint8_t active; //0: currently inactive in game / 1: active and playing / 2: active but not playing (fade in animation) / 3: active but not playing (fade out animation) / >=4: stitting ''idle" for the "repair complete" animation, right before fading out. The number can go up to 255, and will decrease down to 4, 1 step per frame, to act as a crude "countdown timer"
	int16_t x; //current x position
	int16_t y; //current y position
	int16_t targetX; //Target X position (is moving when different from current x)
	int16_t targetY; //Target Y position (is moving when different from current y)
	uint8_t type; //Type of issue that is fixed (displayed on screen)
	uint8_t score; //Number of points added to the score when the laptop is sucessfully repaired
	float progress; //issue repair progression (0.0 - 100.0)
	float fixing; //issue repair speed (0.0 - 100.0)
	float battery; //battery percentage (0.0 - 1.0)
	float drain; //amount of battery drain per game tick when unplugged (0.0 - 1.0) - the higher it is, the faster the laptop loses battery.
	float gain; //amount of battery charge gain per game tick when plugged in (0.0 - 1.0) - the higher it is, the faster the laptop regains battery.
} Foe;
//Array of foes (0-4, but index 0 will be a dummy value as only index 1-4 will be used to match the pad plug port ID)
Foe foes[5];
//Current foe pointer
Foe* foe;

//Foe Spawner Countdown
uint8_t foeSpawner;

//Misc
uint16_t ticks_anim; //Counter used for animation purposes (like the game over animation, etc.)
uint8_t ticks_blink; //Counter used for blinking purposes (like the "(un)plug controller to (re)start" message)
int16_t loserX; //x position of the losing foe triggering a game over (i.e. the computer that when out of battery)
int16_t loserY; //y position of the losing foe triggering a game over (i.e. the computer that when out of battery)
int16_t startY; //Starting y position of the title screen laptop
int16_t endY; //Ending y position of the title screen laptop

//Variable for the fadeout/fadein countdown
uint8_t fadeout, fadein;
//Define the duration of a fadeout / fadein cycle once for all the game
const uint8_t FADEON=68; //0-63 means 64 steps of actual fade-in / fade-out + 5 frames of "pause" while fully faded out (black screen) for a better transition = 68 frames in total (63+5)

//Functions
void initGame( void );
void updatePlugged( void );
void updateGameplay( void );
uint8_t spawnFoe( void );
void renderGameplay( void );
void renderGameItems( void );
void updateGameover( void );
void renderGameover( void );
void updateTitle( void );
void renderTitle( void );
void updateHowto( void );
void renderHowto( void );



//========================================
//=============== MAIN LOOP ===============
//========================================
int main(void) {
	
	//ONE-TIME PROGRAM INIT
	
	//Init the timestep counters for the game update frequency
	timestep_before=0;
	timestep_bank=0;
	timestep_rate=TICKS_FROM_MS(1000 / 40); //Compte the rate in CPU TICKS from milliseconds using this formula 1000 / number of timesteps. e.g.: (1000 ms = 1 second) / 40 timestep per second = 25 ms)
	
	//Variable used to track the actual number of timesteps performed each second (TPS : Timesteps Per Second, but use the FPS name in code as it more commonly used)
	timestep_fps_start=0;
	timestep_fps_done=0;
	timestep_fps=0;

	//Reset the highscore
	highscore=0;
	
	//Init the screen resolution for the whole game
	display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE);
	
	//Init the hardware accelerated rendering system
	rdpq_init();
	
	//Init the joypad controllers system
	joypad_init();
	
	//Init the DFS filesystem
	int ret = dfs_init(DFS_DEFAULT_LOCATION);
	assert(ret == DFS_ESUCCESS);

	//Init the audio system
	audio_init(44100, 4);
	mixer_init(4);  //Maximum possible for hardware is 32 channels, here we use 3 channels max, so we select 4 channels to have a "power of 2" number of channels
	
	//Loads graphical assets
	sprite_bg = sprite_load("rom:/bg.sprite");
	sprite_border = sprite_load("rom:/border.sprite");
	sprite_laptop = sprite_load("rom:/laptop.sprite");
	sprite_plugged1 = sprite_load("rom:/plugged1.sprite");
	sprite_plugged2 = sprite_load("rom:/plugged2.sprite");
	sprite_plugged3 = sprite_load("rom:/plugged3.sprite");
	sprite_plugged4 = sprite_load("rom:/plugged4.sprite");
	sprite_powerbar_bg = sprite_load("rom:/powerbar_bg.sprite");
	sprite_powerbar_fill = sprite_load("rom:/powerbar_fill.sprite");
	sprite_gameover = sprite_load("rom:/gameover.sprite");
	sprite_title = sprite_load("rom:/title.sprite");
	
	//Load and register fonts
	font = rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO);
	rdpq_text_register_font( 1, font );
	fontGUI = rdpq_font_load("rom:/fontGUI.font64");
	rdpq_text_register_font( 2, fontGUI );
	
	//Define fonts styles (same styles for both fonts)
	//0: White text (with black outline)
	rdpq_font_style(font, 0, &(rdpq_fontstyle_t){ .color = RGBA32(255, 255, 255, 255), .outline_color = RGBA32(0, 0, 0, 255), });
	rdpq_font_style(fontGUI, 0, &(rdpq_fontstyle_t){ .color = RGBA32(255, 255, 255, 255), .outline_color = RGBA32(0, 0, 107, 255), });
	//1: Black text (with white outline)
	rdpq_font_style(font, 1, &(rdpq_fontstyle_t){ .color = RGBA32(0, 0, 0, 255), .outline_color = RGBA32(255, 255, 255, 255), });
	//1: Grey text (with black outline)
	rdpq_font_style(fontGUI, 1, &(rdpq_fontstyle_t){ .color = RGBA32(200, 200, 220, 255), .outline_color = RGBA32(0, 0, 107, 255), });
	//2: Green text (with black outline)
	rdpq_font_style(font, 2, &(rdpq_fontstyle_t){ .color = RGBA32(0, 255, 0, 255), .outline_color = RGBA32(0, 0, 0, 255), });
	rdpq_font_style(fontGUI, 2, &(rdpq_fontstyle_t){ .color = RGBA32(0, 255, 0, 255), .outline_color = RGBA32(0, 0, 107, 255), });
	//3: Red text (with black outline)
	rdpq_font_style(font, 3, &(rdpq_fontstyle_t){ .color = RGBA32(255, 0, 0, 255), .outline_color = RGBA32(0, 0, 0, 255), });
	rdpq_font_style(fontGUI, 3, &(rdpq_fontstyle_t){ .color = RGBA32(255, 0, 0, 255), .outline_color = RGBA32(0, 0, 107, 255), });
	//4: Yellow text (with black outline)
	rdpq_font_style(font, 4, &(rdpq_fontstyle_t){ .color = RGBA32(255, 255, 0, 255), .outline_color = RGBA32(0, 0, 0, 255), });
	rdpq_font_style(fontGUI, 4, &(rdpq_fontstyle_t){ .color = RGBA32(255, 255, 0, 255), .outline_color = RGBA32(0, 0, 107, 255), });
	
	
	//Loads audio assets
	wav64_open(&sfx_gameover, "rom:/sfx_gameover.wav64");
	wav64_open(&sfx_complete, "rom:/sfx_complete.wav64");
	wav64_open(&sfx_highscore, "rom:/sfx_highscore.wav64");
	wav64_open(&sfx_charging, "rom:/sfx_charging.wav64");
	wav64_open(&sfx_music, "rom:/music.wav64");
	wav64_set_loop(&sfx_music, true); //Make the music loop forever

	//Reset the fadein / fadeout
	fadeout=0;
	fadein=0;

	//Reset the blink timer
	ticks_blink=0;
	
	//Set the STATE to HOW TO PLAY
	STATE=0;
	
	//Set its ticks anim so we don't start the game immediately (countdown timer before being able to use control to go to next screen)
	ticks_anim=40;
	
	//Trigger a fade in to start the program
	fadein=FADEON;
	
	
	
	//MAIN LOOP START
	while(1){
		
		//=============== UPDATE LOOP  ================		
		//UPDATE AT A FIXED TIMESTEPS (for this game, I chose 40 steps per second, as it's enough for such a slow paced game, and it displays equally smooth on 60hz (NTSC) and 50hz (PAL) modes)
	
		//Add the elapsed time since last iteration to the current timestep bank
		timestep_bank += TICKS_SINCE(timestep_before);
		
		//Store the current time for the next step calculation
		timestep_before=TICKS_READ();
		
		//If enough time has passed, we perform a "game update step"
		while( timestep_bank >= timestep_rate ){ //Do several update in a row if needed, in case we have enough remainder to perform several updates at once (this should only happen when the game lags a lot!)
			
			//Decrease the timestep bank of the current timestep rate (don't reset to 0 as there could be a remainder)
			timestep_bank -= timestep_rate;
			
			//Register this step to track down timesteps per seconds
			++timestep_fps_done;
			
			//IF WE HAVE TO MAKE A FADEOUT / FADEIN, it takes priority over game states updates
			//Fading out to black
			if( fadeout != 0 ){
				
				//Final action (if needed)
				if( fadeout == 1 ){
					//Special case : if we're on gameover (STATE 2) or title (STATE 3)
					if ( STATE == 2 || STATE == 3 ){
						//trigger the "(re)start game function" after the fadeout has ended to automatically restart the game through a fade in triggered by InitGame after it finished (re)setting the game
						initGame();
					}
				}
				
				//Decrease countdown
				fadeout--;
			}
			//Fading in from black
			else if( fadein != 0 ){
				
				//Decrease countdown
				fadein--;
			}
			//ELSE, REGULAR GAMEPLAY
			else {
				
				//Update the current game state using its dedicated function
				if( STATE == 1 ){ updateGameplay(); }
				else if( STATE == 2 ){ updateGameover(); }
				else if( STATE == 3 ){ updateTitle(); }
				else if( STATE == 0 ){ updateHowto(); }
			}			
			
			//Track Timersteps per second
			if( TICKS_DISTANCE( timestep_fps_start, TICKS_READ()) >= TICKS_PER_SECOND ){
				
				//Register current timesteps FPS count
				timestep_fps=timestep_fps_done;
				
				//Reset timestep FPS counter
				timestep_fps_done=0;
				
				//Start a new count
				timestep_fps_start=timestep_before;
			}
		}
		
		
		
		//=============== RENDER LOOP  ================
		// RENDER STEPS (capped to TV refresh rate, so 60 per seconds (NTSC) or 50 per seconds (PAL) at maximum, but may be lower if the game slows down for whatever reason. If rendering lags, it won't slow down game update as the two loops are not tied to each other)

		//Try to get a framebuffer if one is available for rendering
		surface_t* disp;
		disp = display_try_get();
		//If no framebuffer is avaible, then the RDP is already too busy, so we'll wait for the next time
		
		//If a framebuffer is ready, we start to render a new frame to it!
		if( disp != NULL ){
			
			//Get the framebuffer, clear it (fill it black) and attach it to the RPDq rendering system
			rdpq_attach_clear(disp, NULL);
			
			//Render the current game state using its dedicated function (they'll use the current framebuffer as we'll only call the rdpq functions in there)
			if( STATE == 1 ){ renderGameplay(); }
			else if( STATE == 2 ){ renderGameover(); }
			else if( STATE == 3 ){ renderTitle(); }
			else if( STATE == 0 ){ renderHowto(); }
			
			//Overall fade in / fade out mecanism by drawing an alpha black rectangle over the whole screen when needed
			
			//If we are fading out (normal screen to black)
			if( fadeout != 0 ){
				//First, define the RDP draw mode to flat color
				rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
				
				//Then define a primary color as black with an increasing opacity (out of 255)
				//If fadeout is between FADEON and 6, it's fading opacity time
				if( fadeout > 5 ){ 
					rdpq_set_prim_color( RGBA32(0, 0, 0, 255-((fadeout-5)*4) ));
				}
				//Else it's total blackout time
				else {
					rdpq_set_prim_color( RGBA32(0, 0, 0, 255 ));
				}
				
				//Then draw a full screen rectangle using this semi-transparent black color
				rdpq_fill_rectangle ( 0, 0, 320, 240);
			}
			//Else if we are fading in (black to normal screen)
			else if( fadein != 0 ){
				//First, define the RDP draw mode to flat color
				rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
				
				//Then define a primary color as black with a decreasing opacity (out of 255) 
				
				//If fadein is between FADEON and 6, it's fading opacity time
				if( fadein > 5 ){ 
					rdpq_set_prim_color( RGBA32(0, 0, 0, (fadein-5)*4 ));
				}
				//Else it's total faded in time (a few frames of pause with screen fully visible)
				else {
					rdpq_set_prim_color( RGBA32(0, 0, 0, 0 ));
				}
				
				//Then draw a full screen rectangle using this semi-transparent black color
				rdpq_fill_rectangle ( 0, 0, 320, 240);
			}
			
			//Rendering finished, the current framebuffer is ready for display and we can work on the next one
			rdpq_detach_show();
		}
		
		
		//=============== COMMON CORE LOOP  ================
		//Uncapped, so executed as fast as the CPU can handble (no fixed timestep unlike the update loop (set by us) and the render loop (set by the TV refresh rate))
		
		//Update audio as often as possible, so it isn't tied to the display refresh rate (it will sound the same on NTSC and PAL consoles!)
		
		//Check if there are any free audio buffers
		if( audio_can_write() ){
			
			//Select an audio buffer that we can write to
			short *buf = audio_write_begin();
			
			//Write to the audio buffer from the mixer
			mixer_poll(buf, audio_get_buffer_length());
			
			//Tell the audio system that the buffer has been filled and is ready for playback
			audio_write_end();
		}
		
	}
	//MAIN LOOP END
}



//========================================
//======= GAME INIT / RESET FUNCTION ========
//========================================

//This function (re)start the game by setting up its initial state
void initGame( void ){
	
	//Set the current state to Gameplay
	STATE=1;
	
	//Reset current connected ports to 0 (they'll be read on the first frame)
	PLUGGED=0;
	
	//Reset player variables
	score=0;
	isHighscore=0;
	
	//Reset foe spawner countdown with a initial value
	foeSpawner=80;
	
	//Foes init (use only indexes 1-4, the index 0 is a dummy foe wasted as we want indexes 1-4 only to align with console pad ports ID)
	for( i = 1 ; i < 5 ; ++i ){
		//Get current foe
		foe=&foes[i];
		//Reset the foe variables
		foe->active=0;
		foe->x=0;
		foe->y=255;
		foe->targetX=foe->x;
		foe->targetY=foe->y;
		foe->type=0;
		foe->score=1;
		foe->progress=0;
		foe->fixing=1;
		foe->battery=1.0;
		foe->drain=0.011;
		foe->gain=0.03;
	}
	
	//Set a first foe to start the game easily
	i=1+(rand()%4); //Pick one of the 4 slot at random (all of them are free)
	//Select the corresponding Foe
	foe=&foes[i];
	//Set it as "fading in"
	foe->active=2;
	//Amount of points earned when the issue is successfully fixed
	foe->score=2;
	//Issue not fixed at start
	foe->progress=0; 
	//Amount (float value) of issue fixed each game step (40 step per second, issue need to reach 100 to be fully fixed)
	foe->fixing=0.15;
	//Battery fully charged at start
	foe->battery=1.0;
	//Amount (float value) of battery drained when unplugged each game step (40 step per second, battery varies between 0.0 and 1.0)
	foe->drain=0.0017;
	//Amount (float value) of battery gained when plugged in each game step (40 step per second, battery varies between 0.0 and 1.0)
	foe->gain=0.01;
	
	
	//Position the foe according to its current screen slot (current position, and target position as the foe will be moving in at first)
	//Position X (Left or Right outside of the screen)
	if( i == 1 || i == 3 ){ foe->x=-200; foe->targetX=17; }
	else { foe->x=520; foe->targetX=167;}
	//Position Y (top or bottom row)
	if( i == 1 || i == 2 ){ foe->y=15; foe->targetY=foe->y; }
	else { foe->y=128; foe->targetY=foe->y; }
	
	//Start the music
	wav64_play(&sfx_music, 0);
	
	//Trigger a fade in to start
	fadein=FADEON;
}


//========================================
//====== JOYPAD PLUGGED DETECTION ========
//========================================

//This function reads the joypads state to see which port(s) is (or are) connected
void updatePlugged( void ){
	
	//Read Joypads from hardware (don't need to read buttons, we just want to refresh what controllers are connected or not)
	joypad_poll();
	
	//-= PLUGGED PADS DETECTION =-
	
	//First, save the current state of plugged in the "last frame" variable
	PLUGGED_LASTFRAME=PLUGGED;
	
	//Check which pads is or are active and count them
	PLUGGED=0;
	
	//For each pad port
	for( i = 0 ; i < 4 ; ++i ){
		
		//If something is connected into the port
		if( joypad_is_connected( i ) ){ 
			
			//If there is no other port connected for now, it's good
			if( PLUGGED == 0 ){				
				//Register this port as the "single" connected port
				PLUGGED=i+1; //+1 as port are numbered 0-3 by libdragon, but we register them as 1-4 during gameplay, 0 being "no ports connected"
			}
			//Else, another previous port is connected to a pad too, and it's not good for us (BOOH the player is trying to CHEAT!)
			else {
				//Put a special value in the ports variable to register that more than one pad is currently connected to the console
				PLUGGED = 10;
			}
		} 
		//Else, nothing is connected in this port, and we can check the next one
	}	
	
	//If the PLUGGED state is new since the last frame, we save it in the dedicated global variable
	if( PLUGGED != PLUGGED_LASTFRAME ){
		
		//Save the last frame value for the "previous changed state"
		PLUGGED_LASTCHANGE=PLUGGED_LASTFRAME;
		
		//If we are in gameplay state
		if( STATE == 1 ){
			//If we just connected a single pad (while previously none was connected)
			if( PLUGGED >=1 && PLUGGED <= 4 ){
				
				//If there is an active foe is the currently connected slot
				if( foes[PLUGGED].active == 1 ){
				
					//Play charging SFX
					wav64_play(&sfx_charging, 2);
				}
			}
		}
	}
}
	


//========================================
//============ GAMEPLAY STATE ============
//========================================

//UPDATE GAMEPLAY
//This function update the Gameplay state
void updateGameplay( void ){
	
	//-= PLUGGED PADS DETECTION =-
	
	//Read joypad ports state
	updatePlugged();
	
	
	//-= GAMEPLAY LOOP =-
	
	//If we don't have more than one pad plugged in at the same time
	if( PLUGGED != 10 ){
		
		//SPAWN FOES
	
		//Is it time to spawn a new foe?
		if( foeSpawner == 0 ){
			
			//Call the foe spawning function
			spawnFoe();
			
			//And start a new countdown before the next spawn call, value will depend on player score
			if( score < 10 ){ foeSpawner=160; }
			else if( score < 20 ){ foeSpawner=140; }	
			else if( score < 30 ){ foeSpawner=120; }	
			else if( score < 40 ){ foeSpawner=100; }	
			else if( score < 65 ){ foeSpawner=80; }	
			else if( score < 100 ){ foeSpawner=60; }	
			else if( score < 150 ){ foeSpawner=40; }	
			else if( score < 200 ){ foeSpawner=20; }	
			else { foeSpawner=10; }
		}
		//Else, do the countdown
		else {
			//Decrease countdown value
			--foeSpawner;
		}
	
		
		
		//UPDATE FOES
		
		//For each foe
		for( i = 1 ; i < 5 ; ++i ){
			
			//Get current foe
			foe=&foes[i];
			
			//If the current foe is active and playing
			if( foe->active ==1 ){	
				
				//UPDATE LAPTOP STATUS
				
				//Make progress in fixing the issue
				if( foe->progress < 100 ){
					
					//Repair our issue according to our own fixing rate
					foe->progress += foe->fixing;
					
					//Don't overfix!
					if( foe->progress > 100 ){
						foe->progress = 100;
					}
				}
				
				//If we are currently plugged in
				if( PLUGGED == i ){
					
					//Recharge our battery if needed using our own gaining rate
					if( foe->battery < 1.0 ){
						foe->battery += foe->gain;
					}
					
					//Don't overcharge battery!
					if( foe->battery > 1.0 ){
						foe->battery = 1.0;
					}
					
					//And of course, we don't drain while plugged in! 
				}
				//Else, we are not plugged in
				else {
					//Drain our battery according to our own draining rate
					foe->battery -= foe->drain;
				}
				
				//CHECK FOR WIN OR LOSS
				
				//If we finished repairing, it's good!
				if( foe->progress >= 100 ){
					
					//Earn score points
					score += foe->score;
					
					//Mark the foe as "repair finished", and set countdown timer so the foe waits for a brief moment before fading out, so player can see that he scored points
					foe->active=44;
					
					//Play SFX
					wav64_play(&sfx_complete, 1);
				}				
				//Else, if our battery is fully drained out, it's bad
				else if( foe->battery <= 0 ){
					
					//GAME OVER!
					STATE=2;
					
					//Set the animation timer for the game over sequence (act as a cooldown timer before being able to restart)
					ticks_anim=160;
					
					//Record the X position of the screen of the foe that lost, to draw a "screen shutting down" sequence over its screen during game over
					loserX=foe->x+20;
					//Record the Y position of the screen of the foe that lost, to draw a "screen shutting down" sequence over its screen during game over
					loserY=foe->y+9;
					
					//Stop music
					//mixer_ch_stop (0);
					
					//Play SFX on the music channel, so it stops music at the same time
					wav64_play(&sfx_gameover, 0);
				}
			}
			//Else if the current foe is active but not playing (fade in or fade out transitions)
			else if( foe->active == 2 || foe->active == 3 ){	
				
				//Update foe X position if needed
				if( foe->x != foe->targetX ){
					
					//Move in X if we are far enough from the target (using a basic "easing" movement and not a linear one)
					if( abs( (foe->targetX-foe->x)*0.25 ) >= 1 ){
						foe->x += (foe->targetX-foe->x)*0.25;
					} 
					//Stop movement when close enough to target
					else {
						//Move to its target destination
						foe->x = foe->targetX;
						
						//If the Y movement is finished too, we end the transition state
						if( foe->y == foe->targetY ){
							
							//If fading in, enable the foe
							if( foe->active == 2 ){ 
								foe->active = 1;
							}
							//If fading out, disable the foe
							else if( foe->active == 3 ){ 
								foe->active = 0; 
							}
						}
					}						
				}
				
				//Update foe Y position if needed
				if( foe->y != foe->targetY ){
					
					//Move in Y if we are far enough from the target (using a basic "easing" movement and not a linear one)
					if( abs( (foe->targetY-foe->y)*0.25 ) >= 1 ){
						foe->y += (foe->targetY-foe->y)*0.25;
					} 
					//Stop movement when close enough to target
					else {
						//Move to its target destination
						foe->y = foe->targetY;
						
						//If the X movement is finished too, we end the transition state
						if( foe->x == foe->targetX ){
							
							//If fading in, enable the foe
							if( foe->active == 2 ){ 
								foe->active = 1;
							}
							//If fading out, disable the foe
							else if( foe->active == 3 ){ 
								foe->active = 0; 
							}
						}
					}						
				}
			}
			//Else if the current foe is active but sitting idle for the "repair complete" animation ("foe->active" variable is used as a countdown timer)
			else if( foe->active >= 4 ){	
				
				//Have we finished to wait so the player can see that we've finished?
				if( foe->active == 4 ){
					
					//Mark the foe as fading out
					foe->active=3;
					
					//And make it disappear via animation
					//Moving out of screen through the left border (PORTS 1 and 3)
					if( i == 1 || i == 3 ){
						foe->targetX = foe->x-200;
					}
					//Moving out of screen through the right border (PORTS 2 and 4)
					else if( i == 2 || i == 4 ){
						foe->targetX = foe->x+200;
					}
				}
				//Else, we still have time to wait
				else {
					// Decrease countdown timer
					--foe->active;
				}
			}
			
		}
		
	}
	//Else, more than one pad was plugged in at the same time, so don't do anything (pausing the game), and we'll display an error message in the render function
}


//SPAWN FOE
//This function spawn a new foe if a free slot is available
uint8_t spawnFoe( void ){
	
	//Track the spawned slot to return it
	uint8_t spawned=255;
	
	//Do 4 attempts maximum to spawn a new foe (pick a foe at random each time, hoping the slot is free)
	for( j = 0 ; j < 4 ; ++j ){
	
		//If we haven't successfully generated a new foe yet
		if( spawned == 255 ){
		
			//Pick a foe slot at random
			i=1+(rand()%4);
			
			//Get current foe
			foe=&foes[i];
			
			//If the current foe is inactive and playing
			if( foe->active == 0 ){	
				
				//Register this slot ID as the spawned one
				spawned=i;
				
				//Set the foe as active / not playing but fading in
				foe->active=2;
				
				//Position the foe according to its current screen slot (current position, and target position as the foe will be moving in at first)
				//Position X (Left or Right outside of the screen)
				if( i == 1 || i == 3 ){ foe->x=-200; foe->targetX=17; }
				else { foe->x=520; foe->targetX=167;}
				//Position Y (top or bottom row)
				if( i == 1 || i == 2 ){ foe->y=15; foe->targetY=foe->y; }
				else { foe->y=128; foe->targetY=foe->y; }
				
				//Generate a new foe type at random
				foe->type=rand() % 4;
				
				//And define its value according to its type (each type is a different issue to fix!)
				
				//DISK STORAGE
				if( foe->type == 3 ){
					//Amount of points earned when the issue is successfully fixed
					foe->score=4;
					//Issue not fixed at start
					foe->progress=0; 
					//Amount (float value) of issue fixed each game step (40 step per second, issue need to reach 100 to be fully fixed)
					foe->fixing=0.14;
					//Battery fully charged at start
					foe->battery=1.0;
					//Amount (float value) of battery drained when unplugged each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->drain=0.003;
					//Amount (float value) of battery gained when plugged in each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->gain=0.012;
				}
				//RAM MEMORY
				else if( foe->type == 2 ){
					//Amount of points earned when the issue is successfully fixed
					foe->score=5;
					//Issue not fixed at start
					foe->progress=0; 
					//Amount (float value) of issue fixed each game step (40 step per second, issue need to reach 100 to be fully fixed)
					foe->fixing=0.20;
					//Battery fully charged at start
					foe->battery=1.0;
					//Amount (float value) of battery drained when unplugged each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->drain=0.0035;
					//Amount (float value) of battery gained when plugged in each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->gain=0.015;
				}
				//WI FI DRIVER
				else if( foe->type == 1 ){
					//Amount of points earned when the issue is successfully fixed
					foe->score=3;
					//Issue not fixed at start
					foe->progress=0; 
					//Amount (float value) of issue fixed each game step (40 step per second, issue need to reach 100 to be fully fixed)
					foe->fixing=0.12;
					//Battery fully charged at start
					foe->battery=1.0;
					//Amount (float value) of battery drained when unplugged each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->drain=0.002;
					//Amount (float value) of battery gained when plugged in each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->gain=0.005;
				}
				//BOOT SECTOR
				else { //foe type == 0 or any other value
					//Amount of points earned when the issue is successfully fixed
					foe->score=2;
					//Issue not fixed at start
					foe->progress=0; 
					//Amount (float value) of issue fixed each game step (40 step per second, issue need to reach 100 to be fully fixed)
					foe->fixing=0.15;
					//Battery fully charged at start
					foe->battery=1.0;
					//Amount (float value) of battery drained when unplugged each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->drain=0.0017;
					//Amount (float value) of battery gained when plugged in each game step (40 step per second, battery varies between 0.0 and 1.0)
					foe->gain=0.01;
				}
			}
		}
	}
	
	//Return the spawned Foe slot ID (or 255 if none was spawned)
	return spawned;
}


//RENDER GAMEPLAY
//This function renders the Gameplay state
void renderGameplay( void ){
	
	//DISPLAY GAME ITEMS
	
	//Use the dedicated function to display all the gameplay items (used by both the gameplay and game over states)
	renderGameItems();
	
	//DISPLAY MESSAGES
	
	//Display Player SCORE
	rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 115, "SCORE : %i", score );
	
	//Display the number of active pads
	//If there is more than one pad connected at the same time, that's not good!
	if ( PLUGGED == 10 ){
		
		//Slightly fade the screen to black to emphasize that the game is "paused"
		
		//First, define the RDP draw mode to flat color
		rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
		
		//Then define a primary color as black with 0.50% opacity (128 out of 255) 
		rdpq_set_prim_color(RGBA32(0, 0, 0, 128));
		
		//Then draw a full screen rectangle using this semi-transparent black color
		rdpq_fill_rectangle ( 0, 0, 320, 240 );
		
		//And finally, display error message saying too many pads are connected
		rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 115, "DON'T  PLUG  MORE  THAN  1  PAD!");
	}
	
	//DEBUG
	//Display FPS counter and Timesteps Per Second (TPS) counter
	//rdpq_text_printf ( NULL, 1, 145, 231, "%i/%i", (int)round(display_get_fps()), timestep_fps );

}


//RENDER GAME ITEMS
//This function renders the Game Items of the Gameplay state (also used by Game Over screen render function)
void renderGameItems( void ){
	
	//Set the RDP mode as standard
	rdpq_set_mode_standard();
	
	//Display the background (fullscreen image)
	rdpq_sprite_blit(sprite_bg, 0, 0, NULL);
	
	//Set mode to use sprites alpha channel to draw them transparent (not in a rectangular solid frame)
	rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
	
	//If we are not in Game Over state
	if( STATE != 2 ){
		//Display plugged in cable if applicable
		if ( PLUGGED == 1 ){ rdpq_sprite_blit(sprite_plugged1, 8, 8, NULL); }
		else if ( PLUGGED == 2 ){ rdpq_sprite_blit(sprite_plugged2, 291, 8, NULL); }
		else if ( PLUGGED == 3 ){ rdpq_sprite_blit(sprite_plugged3, 8, 121, NULL); }
		else if ( PLUGGED == 4 ){ rdpq_sprite_blit(sprite_plugged4, 291, 121, NULL); }
	}
	
	//Display laptops if they are active
	
	//For each foe
	for( i = 1 ; i < 5 ; ++i ){
		
		//Get current foe
		foe=&foes[i];
			
		//If the current foe is active
		if( foe->active != 0 ){	
			
			//Draw the Foe on screen (Laptop sprite)
			rdpq_sprite_blit(sprite_laptop, foe->x, foe->y, NULL); 
			
			//Display Laptop info on screen (issue being fixed, progress or points earned)
			
			//if Foe has finished repairing, display congratulations message and points earned (for victory and fade out states)
			if( foe->active >= 3 ){			
				//Change issue type according to foe type
				if( foe->type == 1 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01WI-FI DRIVER\nFIXED\n^02+%i points", foe->score ); }
				else if( foe->type == 2 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01RAM MEMORY\nCHECKED\n^02+%i points", foe->score ); }
				else if( foe->type == 3 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01DISK STORAGE\nVERIFIED\n^02+%i points", foe->score ); }
				else { rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01BOOT SECTOR\nREPAIRED\n^02+%i points", foe->score ); }
			}
			//Else display repair progress messages (for fade in and gameplay active states)
			else {			
				//Change issue type according to foe type
				if( foe->type == 1 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01FIXING\nWI-FI DRIVER\n^04%i%%", (int)foe->progress ); }
				else if( foe->type == 2 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01CHECKING\nRAM MEMORY\n^04%i%%", (int)foe->progress ); }
				else if( foe->type == 3 ){ rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01VERIFYING\nDISK STORAGE\n^04%i%%", (int)foe->progress ); }
				else { rdpq_text_printf ( &(rdpq_textparms_t){ .width = 96, .height = 57, .align  = ALIGN_CENTER, .valign  = VALIGN_CENTER}, 1, foe->x+20, foe->y+6, "^01REPAIRING\nBOOT SECTOR\n^04%i%%", (int)foe->progress ); }
			}

			//(Re)set the RDP mode as standard, as the printf functions might have messed it up :) (blending will be semi-opaque even to opaque sprites)
			rdpq_set_mode_standard();
			rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
			
			//If the Foe is not moving, we can display the battery status bar
			if( foe->x == foe->targetX && foe->y == foe->targetY ){
			
				//Display power bar
				
				//First draw the power bar background and frame
				//If we are plugged in AND not in game over state
				if( PLUGGED == i && STATE == 1 ){
					//We display the full length sprite with the "plugged in" icon at the right
					rdpq_sprite_blit(sprite_powerbar_bg, foe->x+17, foe->y+88, NULL);
				}
				//else we are not plugged in (or plugged in but in Game Over state)
				else {
					//So we crop this icon from the right of the sprite when displaying it (width=105px instead of the full 110px width) to avoid displaying the "plugged in" icon at the right
					rdpq_sprite_blit(sprite_powerbar_bg, foe->x+17, foe->y+88, &(rdpq_blitparms_t){ .width=105 });
				}
				
				//Then, if the battery is not equal to 0 (because scaling a sprite to 0 make it 100% in rdpq commands, it acts as "scaling disabled")
				if( foe->battery > 0 ){ 
					//Draw the battery bar, scaled to it's current value (0.0 to 1.0)
					rdpq_sprite_blit(sprite_powerbar_fill, foe->x+19, foe->y+90, &(rdpq_blitparms_t){ .scale_x=foe->battery });
				}
			}
		}
	}
	
	
	
	//Display border frame on top of everything
	rdpq_sprite_blit(sprite_border, 0, 0, NULL);
}



//========================================
//========== GAME OVER STATE  ===========
//========================================

//UPDATE GAME OVER
//This function update the Gameover state
void updateGameover( void ){
	
	//Read joypad ports state
	updatePlugged();
	
	//At the start of the state (one time only)
	if( ticks_anim == 160 ){
		
		//Did we make a new highscore ?
		if( score > highscore ){
			
			//Then set the new record variable so we'll display a congratulations message
			isHighscore=1;
			
			//And store the new highscore
			highscore=score;
		}
		//Else, we didn't make a new record, so we do NOTHING
		
		//Reset the blinking varriable
		ticks_blink=0;
	}
	
	//If we have finished the animation / cooldown sequence
	if( ticks_anim == 0 ){
		
		//Make the "(un)plug controller message blink
		++ticks_blink;
		//Make it loop endlessly
		if( ticks_blink > 39 ){ ticks_blink = 0; }
	
		//If the plugged state has changed (connected / disconneted or changed port)
		if( PLUGGED != PLUGGED_LASTFRAME ){
			
			//Trigger a fade out, that will then automatically trigger "initGame" when the fading out is over to restart the game (with a fade in)
			fadeout=FADEON;
			
			//Play SFX
			wav64_play(&sfx_complete, 1);
		}
	}
	//Else, countdown the timer as we have to wait a little bit before restarting, to realize that we lost and to check our final score
	else if( ticks_anim > 0 ) {
		
		//Decrease animation countdown
		--ticks_anim;
	}
}


//RENDER GAME OVER
//This function renders the Gameover state
void renderGameover( void ){
	
	//DISPLAY GAME ITEMS
	
	//Use the dedicated functions to display gameplay items (used by both the gameplay and game over states)
	renderGameItems();
	
	//DISPLAY GAME OVER SEQUENCE
	
	//Shut down the screen of the computer that lost
	if( ticks_anim > 80 && ticks_anim <= 160 ){
		//First, define the RDP draw mode to flat color
		rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
		
		//Then define a primary color as black with an increasing opacity (tied to the ticks_anim value) to have a fade out effect on the computer screen
		rdpq_set_prim_color( RGBA32(0, 0, 0, 255-((ticks_anim-80)*3) ) );
		
		//Then draw a rectangle over the laptop screen using this semi-transparent black color
		rdpq_fill_rectangle ( loserX, loserY, loserX+96, loserY+53);
	}
	//Make it permanently black when animation is finished
	else if( ticks_anim <= 80 ){
	
		//First, define the RDP draw mode to flat color
		rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
		
		//Then define a primary color as black with a 100% opacity (255)
		rdpq_set_prim_color( RGBA32(0, 0, 0, 255) );
		
		//Then draw a rectangle over the laptop screen using this semi-transparent black color
		rdpq_fill_rectangle ( loserX, loserY, loserX+96, loserY+53);
	}
	
	
	
	
	//Display Game Over message when needed
	if( ticks_anim <= 60 ){
	
		//Slightly fade the screen to black to emphasize that the game is "paused"
		//First, define the RDP draw mode to flat color
		rdpq_set_mode_standard();
		rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
		rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
		//Then define a primary color as black with 0.25% opacity (64 out of 255) 
		rdpq_set_prim_color(RGBA32(0, 0, 0, 64));
		//Then draw a full screen rectangle using this semi-transparent black color
		rdpq_fill_rectangle ( 0, 0, 320, 240 );
		
		//(Re)set the RDP mode as standard, as the printf functions might have messed it up :) (blending will be semi-opaque even to opaque sprites)
		rdpq_set_mode_standard();
		rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
		
		//Display game over message
		rdpq_sprite_blit(sprite_gameover, 33, 30, NULL);
		//rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 32, "^03GAME  OVER");
	}
	
	//Display Player Score message when needed
	if( ticks_anim <= 160 ){
		//Display Player SCORE
		rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 115, "SCORE : %i", score );
	}
	
	
	//Display Highscore / New Record message when needed
	if( ticks_anim <= 20 ){
		
		//Did we make a new highscore? (computed in the "updateGameOver" function)
		if( isHighscore ){
			//Display the current highscore instead
			rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 131, "^02NEW  RECORD!!!");
			
			//Play SFX - ONLY ONCE when the message is first displayed on screen
			if( ticks_anim == 20 ){
				wav64_play(&sfx_highscore, 2);
			}
		}
		//Else, no new highscore
		else {
			//Display the current highscore instead
			rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 131, "^01HIGHSCORE : %i", highscore );
		}
		
		
	}
	
	//Display Restart message when countdown is finished
	if( ticks_anim == 0 ){
		
		//Only if we are not fading in or out (because the plug / unplug will change after we took action to restart game)
		if( fadein == 0 && fadeout == 0 ){
		
			//Make it blink thanks to the ticks_blink variable (looping values 0-39)
			if( ticks_blink < 20 ){
				
				//if there are no controller connected, different message ("plug")
				if( PLUGGED == 0 ){
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 208, "^04PLUG  CONTROLLER  TO  RESTART");
				}
				//Else, standard message as at least one controller is plugged ("unplug")
				else {
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 208, "^04UNPLUG  CONTROLLER  TO  RESTART");
				}
			}
		}
	}
	
}



//========================================
//========== TITLE SCREEN STATE ===========
//========================================

//UPDATE TITLE
//This function update the Title state
void updateTitle( void ){
	
	//Read joypad ports state
	updatePlugged();
	
	//Update title screen logo laptop Y position if needed
	if( startY != endY ){
		
		//Move in Y if we are far enough from the target (using a basic "easing" movement and not a linear one)
		if( abs( (endY-startY)*0.15 ) >= 1 ){
			startY += (endY-startY)*0.15;
		} 
		//Stop movement when close enough to target
		else {
			//Move to its target destination
			startY = endY;
		}						
	}
	
	//Launch music right before the end of the animation sequence
	if( ticks_anim == 1 ){
		
		//Play music (on channel 1 so it'll be cut and replaced by the "let's start" sfx played on the same channel when player plug the controller
		wav64_play(&sfx_music, 1);
	}	
	
	//If we have finished the animation / cooldown sequence
	if( ticks_anim == 0 ){
		
		//Make the "(un)plug controller message blink
		++ticks_blink;
		//Make it loop endlessly
		if( ticks_blink > 39 ){ ticks_blink = 0; }
	
		//If the plugged state has changed (connected / disconneted or changed port)
		if( PLUGGED != PLUGGED_LASTFRAME ){
			
			//Trigger a fade out, that will then automatically trigger "initGame" when the fading out is over to start the game (with a fade in)
			fadeout=FADEON;
				
			//Play SFX (over the music channel to cut it)
			wav64_play(&sfx_complete, 1);
		}
	}
	//Else, countdown the timer as we have to wait a little bit before restarting, to realize that we lost and check our score
	else if( ticks_anim > 0 ) {
		
		//Decrease animation countdown
		--ticks_anim;
	}
}


//RENDER TITLE
//This function renders the Title state
void renderTitle( void ){
	
	//DRAW BG
	
	//First, define the RDP draw mode to standard and flat color for basic drawing
	rdpq_set_mode_standard();	
	rdpq_mode_combiner(RDPQ_COMBINER_FLAT);

	//Then define a primary color as BG color
	rdpq_set_prim_color(RGBA32(205, 238, 255, 255));
	
	//Draw a full screen rectangle with BG color
	rdpq_fill_rectangle( 0, 0, 320, 240);
	
	
	//DRAW HOW TO PLAY TEXT
	
	//Display the text explaining how to play this game at first
	rdpq_text_printf ( &(rdpq_textparms_t){ .width = 232, .height = 190, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP, .wrap=WRAP_WORD }, 2, 44, 16, "^03WARNING$01\n\nThis game is experimental and\nuses an unique controlling scheme.\n\nTo play you WILL NOT PRESS any button, but only ^02PLUG and UNPLUG a single controller^00 into the four N64 ports.\n\nDon't let the four laptops run out of battery while they are self-repairing!\n^02Plug controller into PORT 1 to charge laptop 1, PORT2 for laptop 2, etc.");
	
	
	//DRAW LOGO & CREDITS
	
	//First, define the RDP draw mode to standard and multiply blend for sprites
	rdpq_set_mode_standard();
	rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
	
	//Display title logo
	rdpq_sprite_blit(sprite_title, 10, startY, NULL);
	
	//Display border on top of everything
	rdpq_sprite_blit(sprite_border, 0, 0, NULL);
	
	//Display Credits
	rdpq_text_printf( NULL, 2, 8, 230, "Music:  ERIC  MATYAS");
	rdpq_text_printf( NULL, 2, 230, 230, "BY  Dr. LUDOS");
	
	
	//DRAW START MESSAGE
	
	//Display Start message when countdown is finished
	if( ticks_anim == 0 ){
		
		//Only if we are not fading in or out (because the plug / unplug will change after we took action to restart game)
		if( fadein == 0 && fadeout == 0 ){
		
			//Make it blink thanks to the ticks_blink variable (looping values 0-39)
			if( ticks_blink < 20 ){
				
				//if there are no controller connected, different message ("plug")
				if( PLUGGED == 0 ){
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 200, "^04PLUG  ONE  CONTROLLER  TO  START");
				}
				//Else, standard message as at least one controller is plugged ("unplug")
				else {
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 200, "^04UNPLUG  ALL  CONTROLLERS  TO  START");
				}
			}
		}
	}
	
}



//========================================
//========== HOW TO PLAY STATE ===========
//========================================

//UPDATE HOW TO PLAY
//This function update the How to play state
void updateHowto( void ){
	
	//Read joypad ports state
	updatePlugged();
		
	//If we have finished the animation / cooldown sequence
	if( ticks_anim == 0 ){
		
		//Make the "(un)plug controller message blink
		++ticks_blink;
		//Make it loop endlessly
		if( ticks_blink > 39 ){ ticks_blink = 0; }
	
		//If the plugged state has changed (connected / disconneted or changed port) AND we unplugged all controllers
		if( PLUGGED != PLUGGED_LASTFRAME && PLUGGED == 0 ){
						
			//Go to the Title Screen state
			STATE=3;
			
			//Set its ticks anim so we don't start the game immediately
			ticks_anim=40;
			
			//Reset blinking animation
			ticks_blink=0;
	
			//Define the Title Screen Laptop movement for startup animation
			startY=-200;
			endY=10;
	
			//Play title screen jingle on its own channel
			wav64_play(&sfx_highscore, 2);
		}
	}
	//Else, countdown the timer as we have to wait a little bit before restarting, to realize that we lost and check our score
	else if( ticks_anim > 0 ) {
		
		//Decrease animation countdown
		--ticks_anim;
	}
}


//RENDER HOW TO PLAY
//This function renders the How To Play state
void renderHowto( void ){
	
	//DRAW BG
	
	//First, define the RDP draw mode to standard and flat color for basic drawing
	rdpq_set_mode_standard();	
	rdpq_mode_combiner(RDPQ_COMBINER_FLAT);

	//Then define a primary color as BG color
	rdpq_set_prim_color(RGBA32(205, 238, 255, 255));
	
	//Draw a full screen rectangle with BG color
	rdpq_fill_rectangle( 0, 0, 320, 240);
	
	
	//DRAW HOW TO PLAY TEXT
	
	//Display the text explaining how to play this game at first
	rdpq_text_printf ( &(rdpq_textparms_t){ .width = 232, .height = 190, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP, .wrap=WRAP_WORD }, 2, 44, 16, "^03WARNING$01\n\nThis game is experimental and\nuses an unique controlling scheme.\n\nTo play you WILL NOT PRESS any button, but only ^02PLUG and UNPLUG a single controller^00 into the four N64 ports.\n\nDon't let the four laptops run out of battery while they are self-repairing!\n^02Plug controller into PORT 1 to charge laptop 1, PORT2 for laptop 2, etc.");
	//rdpq_text_printf ( &(rdpq_textparms_t){ .width = 232, .height = 190, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP, .wrap=WRAP_WORD }, 2, 44, 16, "^03WARNING\n\n$01This game is experimental and\nuses an unique controlling scheme.\n\nTo play you WILL NOT PRESS any button, but only ^02PLUG and UNPLUG a single controller^00 into the four N64 ports.\n\n^02Plug the controller into PORT 1 to charge LAPTOP 1^00, PORT2 for laptop 2 and so on. The laptops are self-repairing. ^02Don't let them run out of battery^00 and power off!\n\n.");
		
	
	//DRAW LOGO & CREDITS
	
	//First, define the RDP draw mode to standard and multiply blend for sprites
	rdpq_set_mode_standard();
	rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
	
	//Display border on top of everything
	rdpq_sprite_blit(sprite_border, 0, 0, NULL);
	
	
	//DRAW START MESSAGE
	
	//Display Start message when countdown is finished
	if( ticks_anim == 0 ){
		
		//Only if we are not fading in or out (because the plug / unplug will change after we took action to restart game)
		if( fadein == 0 && fadeout == 0 ){
		
			//Make it blink thanks to the ticks_blink variable (looping values 0-39)
			if( ticks_blink < 20 ){
				
				//if there are no controller connected, different message ("plug")
				if( PLUGGED == 0 ){
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 200, "^04PLEASE  PLUG  ONE  CONTROLLER");
				}
				//Else, standard message as at least one controller is plugged ("unplug")
				else {
					//Display the make action to restart game message
					rdpq_text_printf ( &(rdpq_textparms_t){ .width = 320, .height = 20, .align  = ALIGN_CENTER, .valign  = VALIGN_TOP}, 2, 0, 200, "^04PLEASE  UNPLUG  ALL  CONTROLLERS");
				}
			}
		}
	}
	
}

