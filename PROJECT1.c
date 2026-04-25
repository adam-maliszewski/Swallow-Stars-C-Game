/*
	===================================================================
	===================SWALLOW STARS (action game)=====================
	===================================================================

	CONTROLS:
	  wsad - Move in four directions(UP,DOWN,LEFT,RIGHT)
	  q     - Quit the game

	GAME MECHANICS:
	  - Bird (*) - Player is movin the bird by using wsad
	  - Bird stops when facing wall (borders of the play window)
	  - Two windows: play area (top) and status bar (bottom)

	COMPILATION:
      (Eventually if needed: 
      export LDFLAGS="-L$(brew --prefix ncurses)/lib"
      export CPPFLAGS="-I$(brew --prefix ncurses)/include"
	  gcc PROJECT1.c -o game -lncurses -lm
	  )

	  gcc PROJECT1.c -o game -lncurses
      ./game
	===================================================================
*/

#include <stdio.h>      // Standard input/output (printf, fprintf)
#include <stdlib.h>     // Standard library (malloc, free, exit)
#include <string.h>     // String operations (memset, strcpy)
#include <unistd.h>     // Unix standard (usleep for timing)
#include <ncurses.h>    // Text-based UI library
#include <time.h> 		// Randomness for stars
#include <math.h> 		// needed for hunters trajectory

//------------------------------------------------
//------------  CONFIGURATION CONSTANTS ----------
//------------------------------------------------

//Keyboard controls:
#define QUIT 'q'		// Key to quit the game
#define NOKEY ERR		// ncurses constant for "no key pressed
#define UP 'w'
#define DOWN 's'
#define LEFT 'a'
#define RIGHT 'd'

// Timing and speed
#define FRAME_TIME 100		// Milliseconds per frame (100ms = 0.1 sec)
#define START_BIRD_SPEED 1		// Bird moves 1 cell per frame
#define MAX_BIRD_SPEED	5			// MAX bird moves 5 cell per frame
#define MIN_BIRD_SPEED	1			// MIN bird moves 1 cell per fram

// Basic assumptions
#define BASIC_PLAYER 1 // basic player
#define EARLY_LIFE 3 		// Amount of early lives
#define BASIC_LEVEL 1	// Starting level
#define TIME_FOR_GAME 60 	// 60 seconds / 1 minute  - for one game 
#define FALSE 0		//false		
#define TRUE 1	//true
#define INVINCIBLE 1 //invincible
#define SCD 1000 //1second
#define RESET_TIMER 0 		// Reset timer
#define BONUS_POINTS_IF_WIN 500 // bonus points if player gets setted amount of stars

//----------------star defines-------------
#define PTS_FOR_STAR 10	// Points per star = 10 
#define POINTS_BETWEEN_STARS 10 // +10 points per 1 level speed
#define STAR_ALIVE 1		// Star alive
#define STAR_DEAD 0			// Star dead
#define BLINK_FAST 8		// -||-
#define MAX_STARS 50 		// Max number of stars in window
#define BASIC_STARS_TO_WIN 20 	// amount stars you need to colect to win

//-----------chance for spawn---------
#define CHANCE_FOR_STAR 5	// 1/5 percent of spawn chance
#define CHANCE_FOR_HUNTER 20 	// 1/20 percent of spawn chance

//------------hunter defines----------
#define HUNTER_SPEED 1 // hunters basic speed
#define HUNTER_DAMAGE 1 // basic hunter damage 
#define MAX_HUNTER_SIZE 9 // f.ex hunter 2x2 , means size 4 
#define H_TYPE 6 // 6 differens shapes for hunters
#define BIGGER_SPAWN_RATE_BY 3 // hunters spawn rate is lower after specified amount of time
#define MAX_BOUNCES_INCREASE 3 // hunters bounces incrase after specified amount time
#define DASHES_AVIABLE 2 // aviable hunter dashes
#define MAX_HUNTERS 10 		// Max number of hunters
#define HUNTER_MAX_BOUNCES 3		// alter 3 bounces - hunter dies
#define ALIVE 1		// hunter alive
#define DEAD 0		// hunter dead
#define DSH_SPD 2.0f //hunter dash speed

//-------------albatros defines---------
#define TAXI_USES 3 // basic amount of taxi/albatros uses
#define MAX_ALBATROS_SIZE 3 // albatros size
#define ALB_HIDDEN 0	//hidden
#define ALB_FLY 1	// fly acros the window
#define ALB_CARRY 2	// carrying the player
#define ALB_RETURNING 3 // returning to the "base/home"
#define ALB_HOLD_TIME 3	// safe spot time
#define ALB_FLY_TIME 10 // how long albatros flies
#define ALB_SPEED 2.0f //alb speed

//-----------ranking defines-----------
#define TOP_N_SCORERS 5	// 5 players can be seen in the file
#define MAX_NAME_LENGTH 20 // max length of name

// Color pair identifiers (used with ncurses color system)
#define MAIN_COLOR	    1		// Main window color
#define BIRD_COLOR	    2		// Bird bar color
#define PLAY_COLOR	    3		// Play area color
#define STATUS_COLOR	4		// Status color
#define STARS_COLOR     5       // Stars color
#define HUNTER_COLOR	6 		// Hunters color
#define BIRD_HALF_HEALTH_COLOR 7 	// differenc colors, depend on health left
#define BIRD_LOW_HEALTH_COLOR  8 	//-||-
// different hunters colors depend on different types 
#define H_C_1 9 
#define H_C_2 10
#define H_C_3 11
#define H_C_4 12
#define FRIENDLY_ALBATROS_COLOR 13 // albatrso colors

// Window dimensions and position
#define BASIC_SEED 0 							// basic seed 
#define BORDER		1					// Border width (in characters)
#define PLAY_WIN_HEIGHT		40			// Play window height (rows)
#define PLAY_WIN_WIDTH		160	// Play window width (columns)
#define PLAY_WIN_START_Y		2		// Play window Y offset from top of screen
#define PLAY_WIN_START_X 5				// Play window X offset from left of screen
#define STATS_WIN_HEIGHT		5	// Stats window height (rows)
#define STATS_WIN_WIDTH		PLAY_WIN_WIDTH	// Stats window width (columns)
#define STATS_WIN_START_Y	(PLAY_WIN_START_Y + PLAY_WIN_HEIGHT + 1) // Stats window Y offset from top of screen
#define STATS_WIN_START_X  	PLAY_WIN_START_X		// Stats window X offset from left of screen
#define UP_EDGE 1			// upper edge of the window
#define LEFT_EDGE 1			// left edge of the window
#define EDGES 4 	//number of edges 

// Files
#define top_scorers "top_scorers.txt"

//------------------------------------------------
//------------  DATA STRUCTURES ------------------
//------------------------------------------------

// WIN structure 	
typedef struct {
	WINDOW* gameWindow;		// ncurses window pointer
	int y,x;		// position on screen
	int rows, cols;		// size of window
	int color;		// color scheme
    int yMax , xMax; // max coordinates of window
} WIN;

// BIRD structure
typedef struct {
	WIN* win;		// window containing the bird
	int y,x;		// current position
	int speed;		// movement speed
	char symbol;	// character to display
	int color;		// color scheme
	int score; 		// player score
	int lifeForce; // life counter
	int halfHealthColor; // differenc colors, depend on health left
	int lowHealthColor; // also sa higher 
	int animationTimer;		
} BIRD;

// STARS structure
typedef struct{
	WIN* win;  // window containing the stars
	int y,x;	// position of the star
	int speed;	// speed
	int timer;	//	timer for speed
	int alive;	// 0 means dead , 1 means active(able to collect)
	char symbol;	//char to display
	int color;	// color scheme
	int timeBlink; // blinking stars
	int animationTimer; 
} STAR;

typedef struct{
	int dx, dy;
} HUNTER_BODY;
// Hunter structure
typedef struct{
	WIN* win;	// window contain the hunter
	int y,x;	// position of the hunter
	int dy,dx; 	// directions for moving
	float exactPosX, exactPosY; // exact coordinates
	float dirX,dirY; // direction
	int alive;	// 0 means dead , 1 means alive
	char symbol;	// char to display
	int color; 	//hunters color
	int bounce; // how many times he bounced
	int size; // hunters size
	int w;	//hunters width
	int h; // hunters height
	int wait_time; // how long to wait
	int wait;
	int dash_steps;
	int dashes_aviable;
	HUNTER_BODY body[MAX_HUNTER_SIZE];
} HUNTER;

// config file structure
typedef struct{
	// same comments as about define for each int 
	int player;
	int time_for_game;
    int max_stars;
    int max_hunters;
    int early_life;
    int starting_level;
    int star_spawn_chance;   
    int hunter_spawn_chance;  
    int hunter_max_bounces;
    int points_per_star;
	int points_between_stars;
    int hunter_damage;
	int start_bird_speed;
    int min_bird_speed;
    int max_bird_speed;
	float hunter_speed;
	int seed;
	int bigger_spawn_rate_by;
	int more_bounces_by;
	unsigned int taxi_uses;
	int spawn_incr;
	int bounces_incr;
	float speed_incr;
	int current_up_edge;
	int current_down_edge;
	int current_left_edge;
	int current_right_edge;
	int invincible;
	int hunter_dashes;
	int stars_to_win;
} GAME_CONFIG;

typedef struct{
	char player_name[MAX_NAME_LENGTH];
	int top_players_displayed;
} HIGH_SCORE;

typedef struct{
    WIN* win;
    int y, x;           
    int state;               
    int color;
    int animation_timer;
	float exactPosX, exactPosY;
	float dirX,dirY;
	int howLongtoHold;
	int howLongtoFly;
} ALBATROS;

typedef int MAP[PLAY_WIN_HEIGHT][PLAY_WIN_WIDTH];

//-------------INICIALIZE NCURSES FUNCTIONS----------------
WINDOW* Start()
{
	WINDOW* win;
	// Initialize ncurses - sets up terminal for text UI
	if ((win = initscr()) == NULL){
		fprintf(stderr, "Error initialising ncurses.\n");
		exit(EXIT_FAILURE);
	}
	// Initialize color system
	start_color();
	// Define color pairs: init_pair(ID, FOREGROUND, BACKGROUND)
	init_pair(MAIN_COLOR, COLOR_CYAN, COLOR_BLACK);
	init_pair(PLAY_COLOR, COLOR_CYAN, COLOR_BLACK);
	init_pair(STATUS_COLOR, COLOR_GREEN, COLOR_BLUE);
	init_pair(BIRD_COLOR, COLOR_GREEN, COLOR_BLACK);
	init_pair(STARS_COLOR, COLOR_WHITE, COLOR_BLACK);
	init_pair(BIRD_HALF_HEALTH_COLOR, COLOR_YELLOW, COLOR_BLACK);
	init_pair(BIRD_LOW_HEALTH_COLOR, COLOR_RED, COLOR_BLACK);
	init_pair(HUNTER_COLOR, COLOR_RED, COLOR_BLACK);
	init_pair(H_C_1, COLOR_YELLOW, COLOR_BLACK);
	init_pair(H_C_2, COLOR_MAGENTA, COLOR_BLACK);
	init_pair(H_C_3, COLOR_BLUE, COLOR_BLACK);
	init_pair(H_C_4, COLOR_RED, COLOR_BLACK);
	init_pair(FRIENDLY_ALBATROS_COLOR, COLOR_MAGENTA, COLOR_BLUE);
	noecho();	// cant see what is written
	curs_set(0); // invisible cursor
	return win;
}


//-------------CONFIG FUNCTIONS----------------
void LOAD_BASIC_STATS_BACKUP(GAME_CONFIG* cfg){
	// configurating basic stats , for backup when config wont work as intended 
	cfg->player = BASIC_PLAYER;
    cfg->time_for_game = TIME_FOR_GAME;
    cfg->max_stars = MAX_STARS;
    cfg->max_hunters = MAX_HUNTERS;
    cfg->early_life = EARLY_LIFE;
    cfg->starting_level = BASIC_LEVEL;
    cfg->star_spawn_chance = CHANCE_FOR_STAR;
    cfg->hunter_spawn_chance = CHANCE_FOR_HUNTER;
    cfg->hunter_max_bounces = HUNTER_MAX_BOUNCES;
    cfg->points_per_star = PTS_FOR_STAR;
    cfg->points_between_stars = POINTS_BETWEEN_STARS;
    cfg->start_bird_speed = START_BIRD_SPEED;
    cfg->max_bird_speed = MAX_BIRD_SPEED;
    cfg->hunter_damage = HUNTER_DAMAGE;
    cfg->min_bird_speed = MIN_BIRD_SPEED;
    cfg->hunter_speed = HUNTER_SPEED;
    cfg->seed = BASIC_SEED;
    cfg->bigger_spawn_rate_by = BIGGER_SPAWN_RATE_BY;
    cfg->more_bounces_by = MAX_BOUNCES_INCREASE;
    cfg->taxi_uses =TAXI_USES;
    cfg->spawn_incr = 2;  
    cfg->bounces_incr = 2;
    cfg->speed_incr = 0.5f;
    cfg->current_up_edge = UP_EDGE;
    cfg->current_down_edge = PLAY_WIN_HEIGHT-2;
    cfg->current_left_edge = LEFT_EDGE;
    cfg->current_right_edge = PLAY_WIN_WIDTH-2;
    cfg->invincible = 0;
    cfg->hunter_dashes = DASHES_AVIABLE;
	cfg->stars_to_win = BASIC_STARS_TO_WIN;
}
void LOAD_SETTINGS(char* key, int val, GAME_CONFIG* cfg){
	//if key is equal to:"xxxx" , get the value
	//strcmp returns 0 if writing is identical
    if(strcmp(key, "PLAYER") ==0) cfg->player =val;
    else if(strcmp(key, "TIME_FOR_GAME") == 0) cfg->time_for_game =val;
    else if(strcmp(key, "SEED") ==0)  cfg->seed = val;
    else if(strcmp(key, "EARLY_LIFE") ==0) cfg->early_life =val;
    else if(strcmp(key, "STARTING_LEVEL") ==0) cfg->starting_level =val;
    else if(strcmp(key, "SPAWN_INCREASED_BY_LEVEL") ==0)  cfg->spawn_incr =val;
    else if(strcmp(key, "BOUNCES_INCREASED_BY_LEVEL") ==0) cfg->bounces_incr =val;
}
void LOAD_BIRD_STAR_SETTINGS(char* key, int val, GAME_CONFIG* cfg){
	if(strcmp(key, "MIN_BIRD_SPEED") ==0) cfg->min_bird_speed =val;
    else if(strcmp(key, "MAX_BIRD_SPEED") ==0)cfg->max_bird_speed =val;
    else if(strcmp(key, "START_BIRD_SPEED") ==0) cfg->start_bird_speed =val;
                    
    else if(strcmp(key,"MAX_STARS") ==0) cfg->max_stars =val;
    else if(strcmp(key,"STAR_SPAWN_RATE") ==0) cfg->star_spawn_chance =val;
    else if(strcmp(key,"POINTS_PER_COUGHT_STAR") ==0) cfg->points_per_star =val;
    else if(strcmp(key,"POINTS_SPEED_BONUS") ==0) cfg->points_between_stars =val;
	else if(strcmp(key,"AMOUNT_OF_STARS_TO_WIN") ==0) cfg->stars_to_win =val;
                    
    else if(strcmp(key,"AMOUNT_OF_TAXI_USES") ==0) cfg->taxi_uses=val;
}
void LOAD_HUNTER_SETTINGS(char* key, int val, GAME_CONFIG* cfg){
	if(strcmp(key,"MAX_HUNTERS") ==0) cfg->max_hunters =val;
    else if(strcmp(key, "HUNTER_SPAWN_RATE") ==0) cfg->hunter_spawn_chance = val;
    else if(strcmp(key,"HUNTER_MAX_BOUNCES") ==0)cfg->hunter_max_bounces =val;
    else if(strcmp(key,"BIGGER_CHANCE_BY") ==0)cfg->bigger_spawn_rate_by =val;
    else if(strcmp(key,"MORE_BOUNCES_BY") ==0)cfg->more_bounces_by =val;
    else if(strcmp(key, "HUNTER_DASHES_AVIABLE") ==0) cfg->hunter_dashes =val;
	else if(strcmp(key,"HUNTER_DAMAGE") ==0) cfg->hunter_damage =val;
}
void LOAD_CONFIG(const char* config, GAME_CONFIG* cfg){
	LOAD_BASIC_STATS_BACKUP(cfg); //load the backup

	FILE*file = fopen(config, "r"); 	//opens file in read mode
	if(file != NULL){ 	//check if file is NULL
        char check[256];
        while(fscanf(file, "%255s", check) == 1){ //gets line from config till space or next line---cant have spaces in config
            if(strncmp(check, "//", 2) == 0){ // if line starts with '//' - read it as comment
                int c;
                while ((c =fgetc(file)) != '\n' && c!=EOF); // ignore rest of the line
                continue; 
            }
            char* val_ptr = strchr(check, '='); //looking for '=' , return pointer to it
            if(val_ptr != NULL){
                *val_ptr = '\0'; //divide where '=' write \0 so got 2 separate stuff
                val_ptr++;     //pointer go to the value
                char* key = check;
                char* value_str = val_ptr;
				// both in float so using asci to int (atof)
                if(strcmp(key, "HUNTER_SPEED") == 0){
                    cfg->hunter_speed = atof(value_str);
                }
                else if(strcmp(key, "SPEED_INCREASED_BY_LEVEL") == 0){
                    cfg->speed_incr = atof(value_str);
                }
				// rest int so using asci to int (atoi)
                else {
					int val = atoi(value_str);
    				LOAD_SETTINGS(key, val, cfg);
    				LOAD_BIRD_STAR_SETTINGS(key, val, cfg);
					LOAD_HUNTER_SETTINGS(key, val, cfg);
                }
            }
        }
		//close file
        fclose(file);
    }
}


//-------------WINDOW FUNCTIONS----------------
void LEVEL_INCREASE(GAME_CONFIG* cfg){
	if(cfg->starting_level > BASIC_LEVEL){
		int level_to_add = cfg->starting_level - BASIC_LEVEL; //difference between levels
		cfg->hunter_spawn_chance -= (cfg->spawn_incr * level_to_add);
		if(cfg->hunter_spawn_chance <1){
			cfg->hunter_spawn_chance=1;
		}
		cfg->hunter_max_bounces += (cfg->bounces_incr * level_to_add);
		cfg->hunter_speed += (cfg->speed_incr * level_to_add);
	}
}

void CLEAN_WIN(WIN* win, int border){
    wattron(win->gameWindow, COLOR_PAIR(win->color));
    werase(win->gameWindow);
    if(border){ //if equal to 1 , draw just border, else not
        box(win->gameWindow, 0,0);
    }
    wrefresh(win->gameWindow);
}

void INIT_WINDOWS(WIN* playWin , WIN* statsWin){
	WINDOW* MY_Play_WIN = newwin(PLAY_WIN_HEIGHT, PLAY_WIN_WIDTH, PLAY_WIN_START_Y, PLAY_WIN_START_X); 
	wbkgd(MY_Play_WIN, COLOR_PAIR(MAIN_COLOR)); // set default window color , eventually needed if terminal is not black
	//setting needed values
	playWin->gameWindow = MY_Play_WIN;
    playWin->rows = PLAY_WIN_HEIGHT;
    playWin->cols = PLAY_WIN_WIDTH;
    playWin->y = PLAY_WIN_START_Y;
    playWin->x = PLAY_WIN_START_X;
    playWin->color = PLAY_COLOR;
    getmaxyx(playWin->gameWindow, playWin->yMax, playWin->xMax);

	WINDOW* MY_Stats_WIN= newwin(STATS_WIN_HEIGHT, STATS_WIN_WIDTH, STATS_WIN_START_Y, STATS_WIN_START_X);
	wbkgd(MY_Stats_WIN, COLOR_PAIR(MAIN_COLOR));
    statsWin->gameWindow = MY_Stats_WIN;
    statsWin->rows = STATS_WIN_HEIGHT;
    statsWin->cols = STATS_WIN_WIDTH;
    statsWin->y = STATS_WIN_START_Y;
    statsWin->x = STATS_WIN_START_X;
    statsWin->color = STATUS_COLOR;
    getmaxyx(statsWin->gameWindow, statsWin->yMax, statsWin->xMax);

	CLEAN_WIN(playWin , 1);
	CLEAN_WIN(statsWin , 1);
}

void UPDATE_STATS_WIN(WIN* statsWin, BIRD* bird, GAME_CONFIG* cfg, unsigned int timeLeft){
	int final_score = bird->score + (bird->lifeForce*20) + (cfg->starting_level*50) + (timeLeft * 10);
    wattron(statsWin->gameWindow, COLOR_PAIR(statsWin->color));
    werase(statsWin->gameWindow);
    box(statsWin->gameWindow, 0, 0);
	//drawing all informations 
	mvwprintw(statsWin->gameWindow, 1,3,"PLAYER: %d", cfg->player);
    mvwprintw(statsWin->gameWindow, 1,20,"LEVEL: %d",cfg->starting_level);
    mvwprintw(statsWin->gameWindow, 1,35,"TIME: %d s",timeLeft);
    mvwprintw(statsWin->gameWindow, 2,3,"POINTS: %d",bird->score);
    mvwprintw(statsWin->gameWindow, 2,20,"LIFES: %d",bird->lifeForce);
	mvwprintw(statsWin->gameWindow, 2,35,"FINAL SCORE: %d",final_score);
	mvwprintw(statsWin->gameWindow, 1,55,"ALBATROS USES: %d",cfg->taxi_uses);
	mvwprintw(statsWin->gameWindow, 2,55,"STARS TO WIN: %d",cfg->stars_to_win);
    wattroff(statsWin->gameWindow, COLOR_PAIR(statsWin->color));
}

void COMMUNICATE_AFTER_LOSS(WIN* playWin, BIRD* bird, const GAME_CONFIG* cfg, unsigned int timeLeft){
	const int midY = playWin->yMax / 2;
    const int midX = playWin->xMax / 2;
	int final_score = bird->score + (bird->lifeForce*20) + (cfg->starting_level*50) + (timeLeft * 10);
    mvwprintw(playWin->gameWindow,midY -2 ,midX -10, "G A M E   O V E R");
    mvwprintw(playWin->gameWindow,midY -1,midX -10, "RESULT: %d", bird->score);
	mvwprintw(playWin->gameWindow,midY ,midX -10, "FINAL RESULT: %d", final_score);
    mvwprintw(playWin->gameWindow,midY +1,midX -10, "PRESS 'r' TO SEE RANKING");
	mvwprintw(playWin->gameWindow,midY +2,midX -10, "PRESS 'q' TO END GAME");
}

void COMMUNICATE_AFTER_WIN(WIN* playWin, BIRD* bird, const GAME_CONFIG* cfg, unsigned int timeLeft){
	const int midY = playWin->yMax / 2;
    const int midX = playWin->xMax / 2;
	int final_score = bird->score + (bird->lifeForce*20) + (cfg->starting_level*50) + (timeLeft * 10) + BONUS_POINTS_IF_WIN;
    mvwprintw(playWin->gameWindow,midY -2 ,midX -10, "G A M E   O V E R");
	mvwprintw(playWin->gameWindow,midY -1 ,midX -10, "CONGRATULATIONS ,YOU GET ALL OF NEEDED STARS");
	mvwprintw(playWin->gameWindow,midY  ,midX -10, "BOUNS POINTS ADDED TO FINAL SCORE");
    mvwprintw(playWin->gameWindow,midY +1,midX -10, "RESULT: %d", bird->score);
	mvwprintw(playWin->gameWindow,midY +2,midX -10, "FINAL RESULT: %d", final_score);
    mvwprintw(playWin->gameWindow,midY +3,midX -10, "PRESS 'r' TO SEE RANKING");
	mvwprintw(playWin->gameWindow,midY +4,midX -10, "PRESS 'q' TO END GAME");
}


//-------------------MENU SETTINGS-------------
void SHOW_WHERE_CAN_CHANGE_LEVEL(WIN* win, GAME_CONFIG* cfg){
	int key=NOKEY;
	while(key !='q' && key!=10){ //10 means ENTER
		CLEAN_WIN(win,1);
		int midY = win->yMax /2;
        int midX = win->xMax /2;
		wattron(win->gameWindow, A_BOLD);
		mvwprintw(win->gameWindow, midY - 4, midX - 5, "CHANGE LEVEL/DIFFICULTY");
		wattroff(win->gameWindow, A_BOLD);
		mvwprintw(win->gameWindow, midY - 1, midX - 15, "STARTING LEVEL: < %d >", cfg->starting_level);
		mvwprintw(win->gameWindow, midY , midX - 15, "LEVELS FROM 1 to 5");
        mvwprintw(win->gameWindow, midY +1, midX - 15, "Use 'a'/'d' or LEFT/RIGHT to change");
		mvwprintw(win->gameWindow, midY+2, midX - 15, "The bigger level you choose, the more points you get!");
        mvwprintw(win->gameWindow, midY +3, midX - 15, "Press ENTER or 'q' to return");
		wrefresh(win->gameWindow);
		key = wgetch(win->gameWindow); 
		if(key == LEFT || key ==KEY_LEFT){
			cfg->starting_level--;
			if(cfg->starting_level<1){
				cfg->starting_level=1;
			}
		}
		if(key== RIGHT || key ==KEY_RIGHT){
			cfg->starting_level++;
			if(cfg->starting_level>5){
				cfg->starting_level=5;
			}
		}
	}
}

void PRINT_SETTINGS(WIN* win , GAME_CONFIG* cfg){
	int midY = win->yMax / 2;
    int midX = win->xMax / 2;
	mvwprintw(win->gameWindow, midY - 11, midX - 20, "SETTINGS:");
	mvwprintw(win->gameWindow, midY - 9, midX - 20, "PLAYER: < %d >", cfg->player);
	mvwprintw(win->gameWindow, midY -8, midX - 20, "TIME FOR GAME: < %d >", cfg->time_for_game);
    mvwprintw(win->gameWindow, midY -7, midX - 20, "SEED: < %d >",  cfg->seed);
	mvwprintw(win->gameWindow, midY-6, midX - 20, "EARLY_LIFE: < %d >", cfg->early_life);
    mvwprintw(win->gameWindow, midY -5, midX - 20, "SPAWN_INCREASED_BY_LEVEL: < %d >", cfg->bigger_spawn_rate_by);
	mvwprintw(win->gameWindow, midY -4, midX - 20, "BOUNCES_INCREASED_BY_LEVEL: < %d >", cfg->spawn_incr);
	mvwprintw(win->gameWindow, midY -3, midX - 20, "SPEED_INCREASED_BY_LEVEL: < %d >", cfg->speed_incr);
}

void PRINT_STAR_BIRD_SETTINGS(WIN* win , GAME_CONFIG* cfg){
	int midY = win->yMax / 2;
    int midX = win->xMax / 2;
	mvwprintw(win->gameWindow, midY -2, midX - 20, "MIN_BIRD_SPEED: < %d >", cfg->min_bird_speed);
	mvwprintw(win->gameWindow, midY -1, midX - 20, "MAX_BIRD_SPEED: < %d >", cfg->max_bird_speed);
    mvwprintw(win->gameWindow, midY, midX - 20, "START_BIRD_SPEED: < %d >",  cfg->start_bird_speed);

	mvwprintw(win->gameWindow, midY+1, midX - 20, "MAX_STARS: < %d >", cfg->max_stars);
    mvwprintw(win->gameWindow, midY+2, midX - 20, "STAR_SPAWN_RATE: < %d >", cfg->star_spawn_chance);
	mvwprintw(win->gameWindow, midY+3, midX - 20, "POINTS_PER_COUGHT_STAR: < %d >", cfg->points_per_star);
	mvwprintw(win->gameWindow, midY+4, midX - 20, "POINTS_SPEED_BONUS: < %d >", cfg->points_between_stars);
	mvwprintw(win->gameWindow, midY+5, midX - 20, "AMOUNT_OF_STARS_TO_WIN: < %d >", cfg->stars_to_win);
}

void PRINT_HUNER_SETTINGS(WIN* win , GAME_CONFIG* cfg){
	int midY = win->yMax / 2;
    int midX = win->xMax / 2;
	mvwprintw(win->gameWindow, midY +6, midX - 20, "MAX_HUNTERS < %d >", cfg->max_hunters);
	mvwprintw(win->gameWindow, midY +7, midX - 20, "HUNTER_SPAWN_RATE: < %d >", cfg->hunter_spawn_chance);
    mvwprintw(win->gameWindow, midY +8, midX - 20, "HUNTER_MAX_BOUNCES: < %d >",  cfg->hunter_max_bounces);
	mvwprintw(win->gameWindow, midY+9, midX - 20, "BIGGER_CHANCE: < %d >", cfg->bigger_spawn_rate_by);
    mvwprintw(win->gameWindow, midY+10, midX - 20, "MORE_BOUNCES_BY: < %d >", cfg->more_bounces_by);
	mvwprintw(win->gameWindow, midY+11, midX - 20, "HUNTER_DASHES_AVIABLE: < %d >", cfg->hunter_dashes);
	mvwprintw(win->gameWindow, midY+12, midX - 20, "HUNTER_DAMAGE: < %d >", cfg->hunter_damage);
	mvwprintw(win->gameWindow, midY+13, midX - 20, "HUNTER_SPEED: < %d >", cfg->hunter_speed);

	mvwprintw(win->gameWindow, midY+14, midX - 20, "AMOUNT_OF_TAXI_USES: < %d >", cfg->taxi_uses);
}

void ALL_SETTINGS(WIN* win, GAME_CONFIG* cfg){
	int key=NOKEY;
	while(key != 'q' && key !=10 && key!=27){ // 10 means enter , 27 means escape
		CLEAN_WIN(win,1);
		PRINT_SETTINGS(win,cfg);
		PRINT_STAR_BIRD_SETTINGS(win ,cfg);
		PRINT_HUNER_SETTINGS(win,cfg);
		int midY = win->yMax / 2;
        int midX = win->xMax / 2;
		wattron(win->gameWindow, A_BOLD); //bold/fat text
		mvwprintw(win->gameWindow, midY+15, midX -20, "PRESS ENTER, 'q' OR ESC");
		wattroff(win->gameWindow, A_BOLD);	
		wrefresh(win->gameWindow);
		key = wgetch(win->gameWindow);
	}
}

void DRAW_OPTIONS(WIN* win, int highlighted_option){
	int midY = win->yMax / 2;
    int midX = win->xMax / 2;
	if(highlighted_option ==0){
		wattron(win->gameWindow,A_REVERSE); //for highlight simply reverse color
   		mvwprintw(win->gameWindow, midY -2, midX -5, "START GAME");
    	wattroff(win->gameWindow,A_REVERSE);
	}else{
		mvwprintw(win->gameWindow, midY -2, midX -5, "START GAME");
	}
	if(highlighted_option ==1){
		wattron(win->gameWindow,A_REVERSE); 
    	mvwprintw(win->gameWindow, midY, midX -5, "CHANGE LEVEL/DIFFICULTY");
    	wattroff(win->gameWindow,A_REVERSE);
	}else{
		mvwprintw(win->gameWindow, midY, midX -5, "CHANGE LEVEL/DIFFICULTY");
	}
	if(highlighted_option ==2){
		wattron(win->gameWindow,A_REVERSE); 
       	mvwprintw(win->gameWindow, midY+2, midX -5, "SETTINGS");
    	wattroff(win->gameWindow,A_REVERSE);
	}else{
		mvwprintw(win->gameWindow, midY+2, midX -5, "SETTINGS");
	}
	if(highlighted_option ==3){
		wattron(win->gameWindow,A_REVERSE); 
       	mvwprintw(win->gameWindow, midY+4, midX -5, "QUIT");
    	wattroff(win->gameWindow,A_REVERSE);
	}else{
		mvwprintw(win->gameWindow, midY+4, midX -5, "QUIT");
	}
}

void OPTIONS(WIN* win, int highlighted_option){
	CLEAN_WIN(win,1);
	int midY = win->yMax / 2;
    int midX = win->xMax / 2;

	wattron(win->gameWindow, A_BOLD | COLOR_PAIR(MAIN_COLOR)); // bold/fat AND main color in same time
    mvwprintw(win->gameWindow, midY - 6, midX - 7, "SWALLOW STARS");
    wattroff(win->gameWindow, A_BOLD | COLOR_PAIR(MAIN_COLOR));
	
	DRAW_OPTIONS(win, highlighted_option);
	
	mvwprintw(win->gameWindow, win->yMax - 2, 2, "Use W/S and ENTER");
	wrefresh(win->gameWindow);
}

int SHOW_MENU(WIN* win, GAME_CONFIG* cfg){ //return 0 means start game , return 1 means end game 
	int highlighted_option =0;
	int choice =-1;
	int key;

	while(TRUE){
		OPTIONS(win, highlighted_option);
		key =wgetch(win->gameWindow);
		switch(key){
			case UP:
			case KEY_UP:
				highlighted_option--;
				if(highlighted_option<0){
					highlighted_option=3;
				}
				break;
			case DOWN:
			case KEY_DOWN:
				highlighted_option++;
				if(highlighted_option>3){
					highlighted_option=0;
				}
				break;
			case 10:	//ENTER
				choice = highlighted_option;
				break;
		}
		if(choice==0){
			return 0;
		}
		if(choice==1){
			SHOW_WHERE_CAN_CHANGE_LEVEL(win, cfg);
			choice =-1;
		}
		if(choice==2){
			ALL_SETTINGS(win,cfg);
			choice =-1;
		}
		if(choice==3){
			return 1;
		}
	}
}


//-------------------RANKING-------------------
int IS_SCORE_HIGHER(const void* a, const void* b){ //needed for qsort used lower
	//casting so it's possible to use '->' in return 
    HIGH_SCORE* scoreA = (HIGH_SCORE*)a;
    HIGH_SCORE* scoreB = (HIGH_SCORE*)b;
	// return number smaller than 0 if a is higher than b , and opposite
    return(scoreB->top_players_displayed - scoreA->top_players_displayed);
}

void GET_PLAYER_NAME(WIN* win, int final_score, char* name){
	CLEAN_WIN(win,1);
	const int midY = win->yMax / 2;
    const int midX = win->xMax / 2;
	mvwprintw(win->gameWindow,midY -2,midX -10, "FINAL SCORE: %d" , final_score);
	mvwprintw(win->gameWindow,midY ,midX -10, "TYPE YOUR NICKNAME: ");

	echo(); //see what type
	curs_set(1); //cursor visible
	nodelay(win->gameWindow, FALSE); // waiting for players input 
    mvwgetnstr(win->gameWindow, midY, midX +9, name, MAX_NAME_LENGTH -1);
    noecho();
    curs_set(0);
}

int UPDATE_FILE(HIGH_SCORE* scoresArray, char* name, int final_score){
	int count=0;
	FILE*file =fopen(top_scorers, "r"); //open file in read mode 
	if(file){
		//works as long as less results than wanted, plus correctly readed name and score form file- thats why equal to 2
		while(count < TOP_N_SCORERS && fscanf(file, "%s %d", scoresArray[count].player_name, &scoresArray[count].top_players_displayed) ==2){
            count++;
        }
        fclose(file);	
	}
	// add actual player to list (string copy)
	//scorers array have to be 1 bigger than TOP_N to include this player
	strcpy(scoresArray[count].player_name, name);
    scoresArray[count].top_players_displayed = final_score;
    count++;
	// sorting by score, passing addres of is_score_higher
	qsort(scoresArray, count, sizeof(HIGH_SCORE), IS_SCORE_HIGHER);
	int limit=0;
	file = fopen(top_scorers, "w"); //open in write mode 
    if(file){
		if(count<TOP_N_SCORERS){
			limit=count; //f.ex if 3 players and limit 5 , will write all 3
		}else{
			limit=TOP_N_SCORERS; // if 6 players (5+1new) -will write just 5
		}
        for(int i=0;i<limit;i++){
			//print to file (name,score,new line)
            fprintf(file, "%s %d\n", scoresArray[i].player_name, scoresArray[i].top_players_displayed);
        }
        fclose(file);
    }
	return limit;
}

void DISPLAY(WIN* win, HIGH_SCORE* scoresArray, int limit, char* name, int final_score){
	CLEAN_WIN(win,1);
	int midX=win->xMax/2;
    wattron(win->gameWindow, A_BOLD);//bold/fat
    mvwprintw(win->gameWindow, 2, midX - 10, "=== TOP %d SCORERS ===", TOP_N_SCORERS);
    wattroff(win->gameWindow, A_BOLD);
	for(int i=0;i<limit;i++){
		//check if name is your and if score is your 
		if(strcmp(scoresArray[i].player_name, name) == 0 && scoresArray[i].top_players_displayed == final_score) {
            wattron(win->gameWindow, A_REVERSE); //reversed color - highlight
        }
		// 4+i - every next player line below - (place number, name '-' means to the left and only 15 grids and score)
        mvwprintw(win->gameWindow, 4 + i, midX - 10, "%d. %-15s %d", i + 1, scoresArray[i].player_name, scoresArray[i].top_players_displayed);
		//highlight off
        if(strcmp(scoresArray[i].player_name, name) == 0 && scoresArray[i].top_players_displayed == final_score){
            wattroff(win->gameWindow, A_REVERSE);
        }
    }
    mvwprintw(win->gameWindow, win->yMax - 3, midX - 10, "PRESS 'q' TO EXIT" );
    wattroff(win->gameWindow, COLOR_PAIR(win->color));
    wrefresh(win->gameWindow);

	nodelay(win->gameWindow, FALSE); //wait for inptu
    while(wgetch(win->gameWindow) != 'q'){} // wait for q 
}
void RANKING_STORED(HIGH_SCORE* scoresArray, WIN* win, BIRD* bird, GAME_CONFIG* cfg, unsigned int timeLeft){
	// final score depend of left lives, points score, and level
	int final_score = bird->score + (bird->lifeForce*20) + (cfg->starting_level*50) + (timeLeft * 10);
	if (cfg->stars_to_win <= 0) {
        final_score += BONUS_POINTS_IF_WIN;
    }
	char name[MAX_NAME_LENGTH];
	GET_PLAYER_NAME(win, final_score, name);
	int limit= UPDATE_FILE(scoresArray, name, final_score);
	DISPLAY(win, scoresArray, limit, name, final_score);
}


//-------------DRAWING , INICIALIZING, AND ERASEING BIRD-------
void INIT_BIRD(BIRD* bird , WIN* playWin, const GAME_CONFIG* cfg){
	// initialize all needed stuff
	bird->win = playWin;
	bird->symbol = '>';
	bird->color = BIRD_COLOR;
	bird->halfHealthColor = BIRD_HALF_HEALTH_COLOR;
	bird->lowHealthColor = BIRD_LOW_HEALTH_COLOR;
	bird->speed = cfg->start_bird_speed;
	bird->score = 0;
	bird->lifeForce = cfg->early_life;
	// starting po in the middle
	bird->x = playWin->xMax / 2;
    bird->y = playWin->yMax / 2;
	bird->animationTimer=0;
}

void DRAW_BIRD(BIRD* bird){
	char symbol_to_draw = bird->symbol;
	// asci changes with time 
    if(bird->animationTimer%2 !=0){
        switch(bird->symbol){
            case '^': 
				symbol_to_draw = '-';
				break; 
            case 'v':
				symbol_to_draw = '-'; 
				break;
            case '<': 
				symbol_to_draw = '{'; 
				break;
            case '>':
				symbol_to_draw = '}'; 
				break; 
            default:  
				symbol_to_draw = bird->symbol; 
				break;
        }
    }

	//changing colors by the lifes (green,yellow,red)
	if((bird->lifeForce > EARLY_LIFE * 2/3)){
		wattron(bird->win->gameWindow, COLOR_PAIR(bird->color));
		mvwaddch(bird->win->gameWindow,bird->y,bird->x,symbol_to_draw);
		wattroff(bird->win->gameWindow, COLOR_PAIR(bird->color));
	}else if(bird->lifeForce > EARLY_LIFE * 1/3){
		wattron(bird->win->gameWindow, COLOR_PAIR(bird->halfHealthColor));
		mvwaddch(bird->win->gameWindow,bird->y,bird->x,symbol_to_draw);
		wattroff(bird->win->gameWindow, COLOR_PAIR(bird->halfHealthColor));
	}else{
		wattron(bird->win->gameWindow, COLOR_PAIR(bird->lowHealthColor));
		mvwaddch(bird->win->gameWindow,bird->y,bird->x,symbol_to_draw);
		wattroff(bird->win->gameWindow, COLOR_PAIR(bird->lowHealthColor));
	}
	
}

void ERASE_BIRD(BIRD* bird, const GAME_CONFIG* cfg, const ALBATROS* albatros){
    int draw_fogg = FALSE;
	// if carried by albatros and in fogg se true
    if(albatros->state == ALB_CARRY){
        if(bird->x < cfg->current_left_edge || bird->x > cfg->current_right_edge ||
           bird->y < cfg->current_up_edge || bird->y > cfg->current_down_edge){
            draw_fogg = TRUE;
        }
    }

	//if trur draw fogg , else erase normally 
    if(draw_fogg){
        wattron(bird->win->gameWindow, A_DIM);
        mvwaddch(bird->win->gameWindow, bird->y, bird->x, '@');
        wattroff(bird->win->gameWindow, A_DIM);
    }else{
        mvwaddch(bird->win->gameWindow, bird->y, bird->x, ' ');
    }
}

//-------------MOVING BIRD FUNCTIONS------------
void Move_UP(BIRD* bird, GAME_CONFIG* cfg){
	bird->y--;
	if(bird->y < (cfg->current_up_edge)){
		bird->y = cfg->current_up_edge;
	}
}

void Move_LEFT(BIRD* bird, GAME_CONFIG* cfg){
	bird->x--;
	if(bird->x < (cfg->current_left_edge)){
		bird->x = cfg->current_left_edge;
	}
}

void Move_DOWN(BIRD* bird, GAME_CONFIG* cfg){
	bird->y++;
	if(bird->y > (cfg->current_down_edge)){
		bird->y = cfg->current_down_edge;
	}
}

void Move_RIGHT(BIRD* bird, GAME_CONFIG* cfg){
	bird->x++;
	if(bird->x > (cfg->current_right_edge)){
		bird->x = cfg->current_right_edge;
	}
}


//---------------STARS FUNCTIONS----------------

void INIT_STARS(WIN* playWin , STAR* starsArray, const GAME_CONFIG* cfg){
	// init basics for every single star
	for(int i=0;i<cfg->max_stars;i++){
		starsArray[i].alive = STAR_DEAD;
		starsArray[i].win = playWin;
		starsArray[i].symbol = '*';
		starsArray[i].color = STARS_COLOR;
		starsArray[i].timeBlink =0;
		starsArray[i].animationTimer =0;
	}
}

void SPAWN_STARS(WIN* playWin , STAR* starsArray, const GAME_CONFIG* cfg){
	// random possibility to spawn, can be changed 
	if(rand()%cfg->star_spawn_chance ==0){
		for(int i=0;i<cfg->max_stars;i++){
			// check if slot is free so star is dead or not used yet
			if(starsArray[i].alive == STAR_DEAD){
				//have to do with current edges for fogg
				int countPossibleSpawnPlaces = cfg->current_right_edge - cfg->current_left_edge -1;
				starsArray[i].alive = STAR_ALIVE;
				starsArray[i].y = cfg->current_up_edge;
				// left +1 - to be inside box, and now random place inside
				starsArray[i].x = cfg->current_left_edge + 1 + (rand() % countPossibleSpawnPlaces);
				starsArray[i].speed = (rand() % 5) + 1; //speed mode for 1 to 5
				starsArray[i].timer =RESET_TIMER; // for falling, check if should fall
				starsArray[i].timeBlink =0; // check how long star alive, when to start blink
				starsArray[i].animationTimer =0; // control blinking animation 
				break; // one star and stop 
			}
		}
	}
}

void FALL_STARS(WIN* playWin , STAR* starsArray, const GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_stars;i++){
		if(starsArray[i].alive == STAR_ALIVE){
			starsArray[i].timer++;
			starsArray[i].timeBlink+=FRAME_TIME;
			// if timer is bigger that means star have to be moved - it's needed for different stars speeds
			if(starsArray[i].timer >= starsArray[i].speed){
				starsArray[i].y++;
				starsArray[i].timer =RESET_TIMER;
				if(starsArray[i].y >= (cfg->current_down_edge)){
					starsArray[i].alive =STAR_DEAD;
				}
			}
		}
	}
}

void COLLECT_STARS(BIRD* bird ,  STAR* starsArray, GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_stars;i++){
		if((starsArray[i].alive == STAR_ALIVE) && (bird->y == starsArray[i].y) && (bird->x == starsArray[i].x)){
			cfg->stars_to_win--;
			//different points vales for different stars speed
			if(starsArray[i].speed == 5){ // slowest star
				bird->score += cfg->points_per_star;	
			}else if(starsArray[i].speed == 4){
				bird->score += (cfg->points_per_star + cfg->points_between_stars);	
			}else if(starsArray[i].speed == 3){
				bird->score += (cfg->points_per_star + 2*(cfg->points_between_stars));	
			}else if(starsArray[i].speed == 2){
				bird->score += (cfg->points_per_star + 3*(cfg->points_between_stars));	
			}else if(starsArray[i].speed == 1){ // fastest star
				bird->score += (cfg->points_per_star + 4*(cfg->points_between_stars));	
			}
			starsArray[i].alive =STAR_DEAD; 
		}
	}
}

void DRAW_STARS(STAR* starsArray, const GAME_CONFIG* cfg){
    for(int i=0;i<cfg->max_stars;i++){
        if(starsArray[i].alive == STAR_ALIVE){
			if(starsArray[i].timeBlink <(BLINK_FAST*SCD)){ // less than 6 seconds - without blinking
				wattron(starsArray[i].win->gameWindow, COLOR_PAIR(starsArray[i].color));
            	mvwaddch(starsArray[i].win->gameWindow, starsArray[i].y, starsArray[i].x, starsArray[i].symbol);
            	wattroff(starsArray[i].win->gameWindow, COLOR_PAIR(starsArray[i].color));
			}	
			if(starsArray[i].timeBlink >= (BLINK_FAST*SCD)){ // above 8 sec blink fast
				starsArray[i].animationTimer++;
				if(starsArray[i].animationTimer %2 ==0){ // draw/not all time 
					wattron(starsArray[i].win->gameWindow, COLOR_PAIR(starsArray[i].color));
            		mvwaddch(starsArray[i].win->gameWindow, starsArray[i].y, starsArray[i].x, starsArray[i].symbol);
            		wattroff(starsArray[i].win->gameWindow, COLOR_PAIR(starsArray[i].color));
				}	
			}
        }
    }
}

void ERASE_STARS(STAR* starsArray, const GAME_CONFIG* cfg){
    for(int i=0;i<cfg->max_stars;i++){
        if(starsArray[i].alive == STAR_ALIVE){
            mvwaddch(starsArray[i].win->gameWindow, starsArray[i].y, starsArray[i].x,' ');
        }
    }
}


//---------------HUNTERS FUNCTIONS--------------
void INIT_HUNTERS(WIN* playWin, HUNTER* huntersArray, const GAME_CONFIG* cfg){
	//simple stats for hunters
	for(int i=0;i<cfg->max_hunters;i++){
		huntersArray[i].alive = DEAD;
		huntersArray[i].win = playWin;
		huntersArray[i].symbol = '#';
		huntersArray[i].color = HUNTER_COLOR;
		huntersArray[i].bounce = cfg->hunter_max_bounces;
		huntersArray[i].wait_time =0;
		huntersArray[i].dash_steps = 0;
		huntersArray[i].dashes_aviable = cfg->hunter_dashes;
	}
}

void SET_DIFFERENT_HUNTER_SHAPES(HUNTER* hunter){
    int type = rand() % H_TYPE;
	//basic grid, head 
    hunter->body[0].dy = 0;
    hunter->body[0].dx = 0;
    hunter->size = 1;
	// w- widht / h-height
    switch(type){
        case 0: // classic 1x1
            hunter->w = 1;
            hunter->h = 1;
            hunter->color = H_C_1;
            break;
        case 1: // 2x1 vertically
            hunter->body[1].dy = 1;
            hunter->body[1].dx = 0;
            hunter->w = 1;
            hunter->h = 2;
            hunter->size = 2;
            hunter->color = H_C_1;
            break;
        case 2: // 2x1 horizontally
            hunter->body[1].dy = 0; // one higher
            hunter->body[1].dx = 1; // one to right
            hunter->w= 2;
            hunter->h = 1;
            hunter->size = 2;
            hunter->color = H_C_2;
            break;
        case 3: // 2x2 cube
			//write body 3 times, in places as commented
			// every other shape works same
            hunter->body[1].dy = 0; //same row as head
            hunter->body[1].dx = 1; //one grid to right
            hunter->body[2].dy = 1; //onne grid lower 
            hunter->body[2].dx = 0; //same cloumn as head
            hunter->body[3].dy = 1; //one grid lower
            hunter->body[3].dx = 1; // one grid right
            hunter->w= 2;
            hunter->h= 2;
            hunter->size = 4;
            hunter->color = H_C_2;
            break;
        case 4: // 3x1 horizontally 
            hunter->body[1].dy = 0;
            hunter->body[1].dx = 1;
            hunter->body[2].dy = 0;
            hunter->body[2].dx = 2;
            hunter->w = 3;
            hunter->h = 1;
            hunter->size= 3;
            hunter->color = H_C_3;
            break;
        case 5: // 5x1 horizontally
            hunter->body[1].dy = 0; 
			hunter->body[1].dx = 1;
            hunter->body[2].dy = 0; 
			hunter->body[2].dx = 2;
            hunter->body[3].dy = 0; 
			hunter->body[3].dx = 3;
            hunter->body[4].dy = 0; 
			hunter->body[4].dx = 4;
            hunter->w = 5;
            hunter->h = 1;
            hunter->size = 5;
            hunter->color = H_C_4;
            break;
    }
}

void START_POS(HUNTER* hunter, const GAME_CONFIG* cfg, int edge, int range_x, int range_y) {
	// edges are random! 
    if(edge ==0){ // upper edge
        hunter->x = cfg->current_left_edge + (rand() %range_x); // go to left edge and than 
        hunter->y = cfg->current_up_edge; // because head always on right and tail on the left so up edge is fine
    } else if(edge ==1){ // downside edge
        hunter->x = cfg->current_left_edge + (rand() % range_x);
		//hunter y is head, so i have to move head up, for the height of the hunter so the tail will be in head place
		// -1 because if hunter lenght is 1 and he is on 10th grid you occupate field 10+1-1 = 10 , so just 10th grid
		//without -1 hunter will be on edge with last grid
        hunter->y = cfg->current_down_edge -(hunter->h-1); 
    } else if(edge ==2){ // left edge
        hunter->x = cfg->current_left_edge;
        hunter->y = cfg->current_up_edge + (rand() %range_y);
    } else { // right edge
		//same here, without this hunters head will be in box, but tail won't 
		// hunter x is left hunter edge and we want right edge to touch the wall
        hunter->x = cfg->current_right_edge -(hunter->w -1); 
        hunter->y = cfg->current_up_edge + (rand() %range_y);
    }
}

void SPAWN_HUNTERS(WIN* playWin, HUNTER* huntersArray, BIRD* bird, const GAME_CONFIG* cfg){
	//random spawn 
	if(rand()%cfg->hunter_spawn_chance == 0){
		for(int i=0;i<cfg->max_hunters;i++){
			//looking for free place/body - means either dead or not spawned yet
			// same as with stars, im not creating new but looking for inactive and make him active
			if(huntersArray[i].alive == DEAD){
				huntersArray[i].alive = ALIVE;
				huntersArray[i].bounce = cfg->hunter_max_bounces;
				huntersArray[i].symbol = '#';
				//set shapes 
				SET_DIFFERENT_HUNTER_SHAPES(&huntersArray[i]);
				//random edge to spawn
				unsigned int SPAWN_E =(rand()%EDGES);
				int aw = cfg->current_right_edge - cfg->current_left_edge; //aviable width, have to be counted because of fogg
                int ah = cfg->current_down_edge - cfg->current_up_edge; // aviable height
				//based on hunter height and width, possible positions to spawn, so if hunter have 5 grids, and aviable is 10  
				//possible places will be limited, for grids from 1st to 5th 
				// -1 so hunters tail wont be exacly on edge
				// +1 is for modulo so if i want to get random number form 1 to 5 - i have to have mod6
				int rnd_x = aw - (huntersArray[i].w - 1) + 1; //random x and y
                int rnd_y = ah - (huntersArray[i].h - 1) + 1;
				if(rnd_x<1){
					rnd_x = 1;
				}
				if(rnd_y < 1){
					rnd_y =1;
				}
				START_POS(&huntersArray[i], cfg, SPAWN_E, rnd_x, rnd_y);

				// get exact position by floats 
				huntersArray[i].exactPosX = (float)huntersArray[i].x;
				huntersArray[i].exactPosY = (float)huntersArray[i].y;
				
				//count the vector 
				//x -how many times in x i have to move
				//y -how many times in y i have to move
				float diff_x = (float)bird->x - huntersArray[i].exactPosX;
				float diff_y = (float)bird->y - huntersArray[i].exactPosY;
				//count distance to the bird by pitagoras
				float dst = sqrtf(diff_x*diff_x + diff_y*diff_y);
				// if in same place will be 0, which you cant divide by 
				if(dst < 0.1f){
					dst = 1.0f;
				}

				//have to normalize th evector otherwise hunter will move faster when distance will be bigger 
				//because of this i just get direction wthout distance 
				huntersArray[i].dirX = diff_x / dst;
				huntersArray[i].dirY = diff_y / dst;

				//base of the move is just for head so make other parts just go with her, 
				//dont need to calculate everyhing more than once
				huntersArray[i].dx = 0; 
				huntersArray[i].dy = 0;
				break; //spawn just one 
			}
		}
	}
}

void HUNTER_COLLISION(HUNTER* hunter, const GAME_CONFIG* cfg, float* nextX, float* nextY){
    unsigned int hitX = FALSE;
    unsigned int hitY = FALSE;
	//checking if in next move any part of th ehuner will touch th edge, if yes bounce 
    for(int j=0;j<hunter->size;j++){
		//check next move + hole body if anything touch edge
        int checkX=(int)(*nextX + hunter->body[j].dx);
        int checkY=(int)(*nextY + hunter->body[j].dy);
        if(checkX <cfg->current_left_edge && hunter->dirX < 0){
            hitX =TRUE;
        } else if(checkX > cfg->current_right_edge && hunter->dirX > 0){
            hitX =TRUE;
        }
        if(checkY < cfg->current_up_edge && hunter->dirY < 0) {
            hitY =TRUE;
        } else if(checkY > cfg->current_down_edge && hunter->dirY > 0){
            hitY = TRUE;
        }
    }
    if(hitX){
        hunter->dirX *= -1.0f; //bounce
        hunter->bounce--;
		//set next pos exacly on edge so hunter wont bugg inside or sth
        if(hunter->dirX >0){
            *nextX = (float)cfg->current_left_edge;
        }else{
            *nextX = (float)(cfg->current_right_edge - hunter->w + 1);
        }
    }
    if(hitY){
        hunter->dirY *= -1.0f;
        hunter->bounce--;
		//set next pos exacly on edge so hunter wont bugg inside or sth
        if(hunter->dirY >0){
            *nextY = (float)cfg->current_up_edge;
        }else{
            *nextY = (float)(cfg->current_down_edge - hunter->h + 1);
        }
    }
}

void UPDATE_HUNTERS_MAP(MAP map, HUNTER* hunters, const GAME_CONFIG* cfg) {
    // put in every map grid value -1
    for(int y=0;y<PLAY_WIN_HEIGHT;y++){
        for(int x=0;x<PLAY_WIN_WIDTH; x++){
            map[y][x]=-1;
        }
    }
    //put alive hunters in map
    for(int i=0;i<cfg->max_hunters;i++){
        if(hunters[i].alive ==ALIVE){
            for(int j=0;j<hunters[i].size;j++){
                int hY = hunters[i].y+hunters[i].body[j].dy;
                int hX = hunters[i].x+hunters[i].body[j].dx;
				//check border to not go outside 
                if(hY >=0 && hY<PLAY_WIN_HEIGHT && hX >=0 && hX<PLAY_WIN_WIDTH){
                    map[hY][hX] =i; //hunter index in that grid
                }
            }
        }
    }
}

void CHECK_COLLISION_WITH_MAP(MAP map, BIRD* bird, HUNTER* hunters, const GAME_CONFIG* cfg){
    //check if bird inside
    if(bird->y >= 0 && bird->y < PLAY_WIN_HEIGHT && bird->x >= 0 && bird->x < PLAY_WIN_WIDTH){
        // check what is in grid wheer is bird
        int hunterID = map[bird->y][bird->x];
        //if value different than -1, means hunter in this gris
        if(hunterID != -1 && cfg->invincible == 0){
            bird->lifeForce -= cfg->hunter_damage;
            hunters[hunterID].alive = DEAD; //after collision dead
        }
    }
}


void MOVING_HUNTERS(MAP map, HUNTER* huntersArray , WIN* playWin, BIRD* bird, const GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_hunters;i++){
		if(huntersArray[i].wait ==1){ //wait before dash
				continue;
			}
		if(huntersArray[i].alive == ALIVE){
			float spd = (float)cfg->hunter_speed; //current speed
            if(huntersArray[i].dash_steps > 0){
                spd *= DSH_SPD; //dash speed
                huntersArray[i].dash_steps--; 
            }
			// i dont want to move hunter f.ex 5 grid at once, so im moving with some small steps
			float spd_left = spd;
			float step_size = 0.5f;
			//need those small steps so huner and bird wont go throught theirselves without damage 
			//while i was doing *hunter speed , there was situations like that, now with small steps and check every time it's impossible
			while(spd_left>0){
				float current_step=0;
				if(spd_left>step_size){
					current_step = step_size;
				}else{
					current_step= spd_left;
				}
				//count next pos after this small step , and check if will be in edge 
				float nextX = huntersArray[i].exactPosX + (huntersArray[i].dirX * current_step);
                float nextY = huntersArray[i].exactPosY + (huntersArray[i].dirY * current_step);
				HUNTER_COLLISION(&huntersArray[i], cfg, &nextX, &nextY);
				// save new pos 
				huntersArray[i].exactPosX = nextX; 
            	huntersArray[i].exactPosY = nextY;

				//actualize x and y in int based on exact float pos to know where to draw hunters
				huntersArray[i].x = (int)huntersArray[i].exactPosX;
            	huntersArray[i].y = (int)huntersArray[i].exactPosY;
				if(huntersArray[i].bounce <= 0){
					huntersArray[i].alive = DEAD;
					break;
				}
				UPDATE_HUNTERS_MAP(map, huntersArray, cfg);
                CHECK_COLLISION_WITH_MAP(map, bird, huntersArray, cfg);
				spd_left -= current_step;
			}
		}
	}
}

void HUNTERS_DASH(HUNTER* huntersArray, BIRD* bird, GAME_CONFIG* cfg){
	float dash_spd =cfg->hunter_speed *2;// 2 times bigger than speed
	for(int i=0;i<cfg->max_hunters;i++){
		if(huntersArray[i].wait ==1){
			huntersArray[i].wait_time += FRAME_TIME;
			// count exact evctor as long as waiting 
			//everything same as in spawn hunters
			huntersArray[i].exactPosX = (float)huntersArray[i].x;
			huntersArray[i].exactPosY = (float)huntersArray[i].y;
			float diff_x = (float)bird->x - huntersArray[i].exactPosX;
			float diff_y = (float)bird->y - huntersArray[i].exactPosY;
			float distance = sqrtf(diff_x*diff_x + diff_y*diff_y);
			if(distance < 0.1f){
				distance = 1.0f;	
			} 
			//just direction to the bird
			huntersArray[i].dirX = diff_x / distance;
			huntersArray[i].dirY = diff_y / distance;
			//if waits more than 5 seconds go 
			if(huntersArray[i].wait_time > (5*SCD)){
				huntersArray[i].wait =0;
				huntersArray[i].wait_time =0;
				huntersArray[i].dash_steps = 8; // 8 tiles dash
			}
		}else{
			if(huntersArray[i].dashes_aviable>0){
				//count vector to the player
				float diff_x = (float)bird->x - huntersArray[i].exactPosX;
        		float diff_y = (float)bird->y - huntersArray[i].exactPosY;	
				// (dot product, from definition) - if bird is in fornt of than * is biger than one, if bird is in 90 degres is equal to 0,
				// if behinf is less than 0 
				// just checking the angle between vector and bird pos, if angle is bigger than 90- dot procuct is less than 0 , means he is behind 
				float checkIfMiss = (diff_x * huntersArray[i].dirX) + (diff_y * huntersArray[i].dirY);
				//sometimes it was bugged and stopped just before bird so only check when distance bigger than 2
				float dist =(diff_x * diff_x) + (diff_y * diff_y);
				if(checkIfMiss <0 && dist >2.0f){ // missed
					huntersArray[i].wait =1;
					huntersArray[i].dashes_aviable--;
				}
			}
		}	
	}
}


void DRAW_HUNTERS(HUNTER* huntersArray, const GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_hunters;i++){
		if(huntersArray[i].alive == ALIVE){
		wattron(huntersArray[i].win->gameWindow, COLOR_PAIR(huntersArray[i].color));
			for(int j=0;j<huntersArray[i].size;j++){
				int drawY = huntersArray[i].y + huntersArray[i].body[j].dy;
				int drawX = huntersArray[i].x + huntersArray[i].body[j].dx;
				mvwaddch(huntersArray[i].win->gameWindow, drawY, drawX, huntersArray[i].symbol);
			}

			int drawBouncesX = huntersArray[i].x + huntersArray[i].w; 
            int drawBouncesY = huntersArray[i].y; 
			//draw bounces in[] on the right of the hunter
            if(drawBouncesX < huntersArray[i].win->cols - 4){
                mvwprintw(huntersArray[i].win->gameWindow,drawBouncesY,drawBouncesX, "[%d]", huntersArray[i].bounce);
            }
            wattroff(huntersArray[i].win->gameWindow, COLOR_PAIR(huntersArray[i].color));
		}
	}
}
void ERASE_HUNTERS(HUNTER* huntersArray, const GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_hunters;i++){
		if(huntersArray[i].alive == ALIVE){
			for(int j=0;j<huntersArray[i].size;j++){
				int eraseY = huntersArray[i].y + huntersArray[i].body[j].dy;
				int eraseX = huntersArray[i].x + huntersArray[i].body[j].dx;
				mvwaddch(huntersArray[i].win->gameWindow, eraseY, eraseX,' ');
			}

			int drawBouncesX = huntersArray[i].x + huntersArray[i].w; 
            int drawBouncesY = huntersArray[i].y; 
			// same but erase 4 times to be sure everythig is erased, because bounces can be f.ex [14] and its 4 char
            if(drawBouncesX < huntersArray[i].win->cols - 4){
				for(int j=0;j<4;j++){
					int currentX = drawBouncesX + j;
                    int in_fog = 0;
					//if in fogg i have to draw the fogg symbol 
                    if(currentX < cfg->current_left_edge || currentX > cfg->current_right_edge ||
                       drawBouncesY < cfg->current_up_edge || drawBouncesY > cfg->current_down_edge){
                        in_fog = 1;
                    }
                    if(in_fog){
                        wattron(huntersArray[i].win->gameWindow, A_DIM);
                        mvwaddch(huntersArray[i].win->gameWindow, drawBouncesY, currentX, '@');
                        wattroff(huntersArray[i].win->gameWindow, A_DIM);
                    } else {
                        mvwaddch(huntersArray[i].win->gameWindow, drawBouncesY, currentX, ' ');
                    }
				}
            }
		}
	}
}

void HUNTERS_COUNTS_AND_BOUNCES_INCREASE(GAME_CONFIG* cfg, unsigned int timeLeft){
	if(timeLeft == (cfg->time_for_game)/2){ // 50 percent tieme
		cfg->hunter_spawn_chance = cfg->hunter_spawn_chance - cfg->bigger_spawn_rate_by;
		cfg->hunter_max_bounces = cfg->hunter_max_bounces + cfg->more_bounces_by;	
		if(cfg->hunter_spawn_chance < 1){
			cfg->hunter_spawn_chance =1; //spawn in erery single try
		}
	}
	if(timeLeft == (cfg->time_for_game)/3){ // 33 percent 
		cfg->hunter_spawn_chance = cfg->hunter_spawn_chance - cfg->bigger_spawn_rate_by;
		cfg->hunter_max_bounces = cfg->hunter_max_bounces + cfg->more_bounces_by;
		if(cfg->hunter_spawn_chance < 1){
			cfg->hunter_spawn_chance =1; 
		}
	}
	if(timeLeft == (cfg->time_for_game)/5){ // 25 percent 
		cfg->hunter_spawn_chance = cfg->hunter_spawn_chance - cfg->bigger_spawn_rate_by;
		cfg->hunter_max_bounces = cfg->hunter_max_bounces + cfg->more_bounces_by;
		if(cfg->hunter_spawn_chance < 1){
			cfg->hunter_spawn_chance =1; 
		}
	}
}


//--------ALBATROS FUNCTION(SAFE SPOT)-----
void INIT_ALBATROS(WIN* win, ALBATROS* albatros, const GAME_CONFIG* cfg){
	//init albatros functions
    albatros->win = win;
    albatros->color = FRIENDLY_ALBATROS_COLOR;
    albatros->state = ALB_HIDDEN; 
    albatros->y = cfg->current_up_edge;   
    albatros->x = cfg->current_left_edge;
	albatros->exactPosY = (float)cfg->current_up_edge;
    albatros->exactPosX = (float)cfg->current_left_edge;
    albatros->animation_timer = 0;
	albatros->howLongtoHold=0;
	albatros->howLongtoFly=0;
}

//check so albatros wont drop player on hunter 
int IS_HUNTER_UNDER(int dropX, int dropY, HUNTER* huntersArray, const GAME_CONFIG* cfg){
	for(int i=0;i<cfg->max_hunters;i++){
		if(huntersArray[i].alive == ALIVE){
			for(int j=0;j<huntersArray[i].size;j++){
				int huntersPartX = huntersArray[i].x + huntersArray[i].body[j].dx;
                int huntersPartY = huntersArray[i].y + huntersArray[i].body[j].dy;
				if(huntersPartX == dropX && huntersPartY == dropY){
                    return TRUE; 
                }
			}
		}
	}
	return FALSE;
}

void IS_BIRD_ATTACHED(BIRD* bird, ALBATROS* albatros, GAME_CONFIG* cfg, HUNTER* huntersArray){
	if(albatros->state == ALB_CARRY){
		albatros->howLongtoHold += FRAME_TIME;
		bird->x = albatros->x;
        bird->y = albatros->y + 1; //bird under albatros
		//if hold for longer than setted time and hunter not under - drop 
		if((albatros->howLongtoHold >= (ALB_HOLD_TIME*SCD)) && (!IS_HUNTER_UNDER(albatros->x, albatros->y+1, huntersArray,cfg))){
			cfg->invincible=0;
			bird->y +=1;
			if(bird->y >cfg->current_down_edge){
				bird->y = cfg->current_down_edge -1;
			} 
			if(albatros->howLongtoFly >= (ALB_FLY_TIME*SCD)){
				albatros->state = ALB_RETURNING;
				//return - set vector for home/spawn place, same as with hunters- so albatros wont teleport but go step by step 
				float homeX = (float)cfg->current_left_edge;
				float homeY = (float)cfg->current_up_edge;
				float diffX = homeX - albatros->exactPosX;
            	float diffY = homeY - albatros->exactPosY;
            	float dist = sqrtf(diffX*diffX + diffY*diffY);
            
            	if(dist > 0.1f){
                	albatros->dirX = diffX / dist;
                	albatros->dirY = diffY / dist;
				}	
			}else{
				albatros->state = ALB_FLY;
			}
		}
		return;
	}

	if(albatros->state != ALB_HIDDEN){
        int diff_x = bird->x - albatros->x;
		// if bird attached - invincible 
        if((bird->y == albatros->y) && (diff_x >= -1 && diff_x <= 1)){
            cfg->invincible = 1;
            albatros->state = ALB_CARRY;
            albatros->howLongtoHold = 0;
        }
    }
}

void SPAWN_ALBATROS(ALBATROS* albatros, GAME_CONFIG* cfg){
	albatros->y = cfg->current_up_edge;   
    albatros->x = cfg->current_left_edge;

	albatros->exactPosY = (float)cfg->current_up_edge;
    albatros->exactPosX = (float)cfg->current_left_edge;
	int width = cfg->current_right_edge - cfg->current_left_edge; // entire map width
    int height = cfg->current_down_edge - cfg->current_up_edge; // entire map height
	// random target 
	// albaros main part is middle 
	//lmove to eft edge +2 so left tail wont be in edge 
	//and width -4 because 2 from left and 2 from right so tail wont be in right edge 
	int target_x = cfg->current_left_edge + 2 + (rand() % (width - 4)); //possible places considerning 3 grids of width
    int target_y = cfg->current_up_edge + 2 + (rand() % (height - 4));
	//vector for albatros same logic as hunters
	float diff_x = (float)(target_x - albatros->x);
	float diff_y = (float)(target_y - albatros->y);
	float distance = sqrtf(diff_x*diff_x + diff_y*diff_y);
	if(distance < 0.1f){
		distance = 1.0f;	
	} 
	albatros->dirX = diff_x / distance;
	albatros->dirY = diff_y / distance;
	albatros->howLongtoHold=0;
	albatros->howLongtoFly=0;
	albatros->state =ALB_FLY;
}

void ALB_BOUNCE(ALBATROS* albatros, const GAME_CONFIG* cfg){
	int hitX = FALSE;
	int hitY = FALSE;
	if((albatros->x >= cfg->current_right_edge - 1) && (albatros->dirX >0)){
	   	hitX = TRUE;
    	albatros->exactPosX = (float)(cfg->current_right_edge - 1); 
		}else if((albatros->x <= cfg->current_left_edge + 1) && (albatros->dirX <0)){
    		hitX = TRUE;
        	albatros->exactPosX = (float)(cfg->current_left_edge + 1);
    }
    if((albatros->y >= cfg->current_down_edge -1) && (albatros->dirY >0)){
        hitY = TRUE;
        albatros->exactPosY = (float)cfg->current_down_edge;
    	}else if((albatros->y <= cfg->current_up_edge +1) && (albatros->dirY <0)){
        	hitY = TRUE;
        	albatros->exactPosY = (float)cfg->current_up_edge;
    }
	if(hitX){
		albatros->dirX *= -1.0f;
	}
	if(hitY){
		albatros->dirY *= -1.0f;
	}
}

void ALB_RETURN(ALBATROS* albatros, GAME_CONFIG* cfg){
	if(albatros->howLongtoFly >= (ALB_FLY_TIME*SCD) && albatros->state != ALB_RETURNING && albatros->state != ALB_CARRY){
		albatros->state = ALB_RETURNING;
		// homeX/place where spawned , vector same as in hunters, same logic
		float homeX = (float)cfg->current_left_edge;
		float homeY = (float)cfg->current_up_edge;
		float diffX = homeX - albatros->exactPosX;
        float diffY = homeY - albatros->exactPosY;
        float dist = sqrtf(diffX*diffX + diffY*diffY);
        if(dist > 0.1f){
            albatros->dirX = diffX / dist;
            albatros->dirY = diffY / dist;
		}	
	}else if(albatros->state == ALB_RETURNING){
		float homeX = (float)cfg->current_left_edge;
    	float homeY = (float)cfg->current_up_edge;
    	float diffX = homeX - albatros->exactPosX;
    	float diffY = homeY - albatros->exactPosY;
        
        float dist = sqrtf(diffX*diffX + diffY*diffY);
    	if(dist > 0.1f){
            albatros->dirX = diffX / dist;
            albatros->dirY = diffY / dist;
		}
		//if close enought hide 
		int closeX = (diffX > -2.0f && diffX < 2.0f);
        int closeY = (diffY > -2.0f && diffY < 2.0f);

        if(closeX && closeY){
            albatros->state = ALB_HIDDEN;
            albatros->x = cfg->current_left_edge;
            albatros->y = cfg->current_up_edge;
			cfg->taxi_uses--;
        }
	}
}
void FRIENDLY_ALBATROS_TAXI_MOVE(BIRD* bird, ALBATROS* albatros, GAME_CONFIG* cfg, HUNTER* huntersArray){
	if(albatros->state == ALB_HIDDEN){
		return;
	}
	float speed = ALB_SPEED;
	albatros->howLongtoFly +=FRAME_TIME;
	albatros->exactPosX += albatros->dirX * speed;
    albatros->exactPosY += albatros->dirY * speed;
    albatros->x = (int)albatros->exactPosX;
    albatros->y = (int)albatros->exactPosY;
	if(albatros->state != ALB_HIDDEN){
		ALB_BOUNCE(albatros, cfg);
		IS_BIRD_ATTACHED(bird,albatros,cfg,huntersArray);
		ALB_RETURN(albatros, cfg);
	}
}

void ERASE_ALBATROS(ALBATROS* albatros, GAME_CONFIG* cfg){
    if(albatros->state == ALB_HIDDEN){
		return;
    }
	// 3 alb parts
	int parts_x[] = {0, -1, 1};
	int center_y = albatros->y;
    int center_x = albatros->x;

    for(int i=0;i<3;i++){
        int py = center_y;
        int px = center_x + parts_x[i];
        int in_fog = FALSE;
        if(px < cfg->current_left_edge || px > cfg->current_right_edge ||
           py < cfg->current_up_edge || py > cfg->current_down_edge){
            in_fog = TRUE;
        }
        if(py == cfg->current_up_edge && px == cfg->current_left_edge){
            in_fog = FALSE;
        }
		//if some part in fogg draw fogg
        if(in_fog){
            wattron(albatros->win->gameWindow, A_DIM);
            mvwaddch(albatros->win->gameWindow, py, px, '@');
            wattroff(albatros->win->gameWindow, A_DIM);
        }else{
            mvwaddch(albatros->win->gameWindow, py, px, ' ');
        }
    }
}

void DRAW_ALBATROS(ALBATROS* albatros){
    if(albatros->state == ALB_HIDDEN){
		return; 
	}
    wattron(albatros->win->gameWindow, COLOR_PAIR(albatros->color));
    albatros->animation_timer++;
    //draw alb with simple animtion 
    char leftWing = '}';
	char center = 'Y';
    char rightWing = '{';
    if((albatros->animation_timer / 2) % 2 == 0){
        leftWing = '~';
        rightWing = '~';
    }
    mvwaddch(albatros->win->gameWindow, albatros->y, albatros->x, center);       
    mvwaddch(albatros->win->gameWindow, albatros->y, albatros->x - 1, leftWing); 
    mvwaddch(albatros->win->gameWindow, albatros->y, albatros->x + 1, rightWing); 
    wattroff(albatros->win->gameWindow, COLOR_PAIR(albatros->color));
}


//------------FOGG-----------
void CHECK_IF_IN(int* x,int* y,float* ex, float* ey, float* dx, float* dy,const GAME_CONFIG* cfg){
	// check if stars or alb is in fogg, if yes, we have to move it closer and bounce, because it will be on edge after move 
    if(*x < cfg->current_left_edge){
        *x = cfg->current_left_edge;
        if(ex) *ex = (float)*x;
        if(dx && *dx < 0) *dx *=-1;
    }else if (*x > cfg->current_right_edge){
        *x = cfg->current_right_edge;
        if(ex) *ex = (float)*x;
        if(dx && *dx > 0) *dx *=-1;
    }
    if(*y < cfg->current_up_edge){
        *y = cfg->current_up_edge;
        if(ey) *ey = (float)*y;
        if(dy && *dy < 0) *dy *=-1;
    }else if (*y > cfg->current_down_edge){
        *y = cfg->current_down_edge;
        if(ey) *ey = (float)*y;
        if(dy && *dy > 0) *dy *=-1;
    }
}

void CHECK_IF_HUNTER_IN(HUNTER* hunter, const GAME_CONFIG* cfg){
    // get actual edges
	// becasue hunyers have shapes i got another function
    int left =cfg->current_left_edge;
    int right =cfg->current_right_edge;
    int up =cfg->current_up_edge;
    int down =cfg->current_down_edge;
    if(hunter->x <left){
        hunter->x =left;
        hunter->exactPosX = (float)hunter->x;
        if(hunter->dirX < 0){
			hunter->dirX *= -1.0f;
		}
    }
    //also need to check if tail is not in fogg
    // (hunter->x + hunter->w - 1) last segment of hunter
    else if((hunter->x + hunter->w-1) >right){
        //move so tail will touch right edge
        hunter->x = right - hunter->w + 1;
        hunter->exactPosX = (float)hunter->x;
        if(hunter->dirX >0){
			hunter->dirX *= -1.0f;
		}
    }
    if(hunter->y <up){
        hunter->y =up;
        hunter->exactPosY = (float)hunter->y;
        if(hunter->dirY <0){
			hunter->dirY *= -1.0f;
		} 
    }
    //check if lower segment in fogg
    else if((hunter->y + hunter->h-1) >down){
        //move upper same as higher
        hunter->y = down - hunter->h +1;
        hunter->exactPosY = (float)hunter->y;
        if(hunter->dirY > 0) hunter->dirY *= -1.0f;
    }
}


void DRAW_FOGG(WIN* playWin, GAME_CONFIG* cfg){
	wattron(playWin->gameWindow, A_DIM);
	mvwhline(playWin->gameWindow, cfg->current_up_edge, cfg->current_left_edge, '@', playWin->cols - 2);
    mvwhline(playWin->gameWindow, cfg->current_down_edge, cfg->current_left_edge, '@', playWin->cols - 2);
    mvwvline(playWin->gameWindow, cfg->current_up_edge, cfg->current_left_edge, '@', playWin->rows - 2);
    mvwvline(playWin->gameWindow, cfg->current_up_edge, cfg->current_right_edge, '@', playWin->rows - 2);
    wattroff(playWin->gameWindow, A_DIM);
	cfg->current_up_edge++;
    cfg->current_left_edge++;
	cfg->current_down_edge--; 
    cfg->current_right_edge--;
	wrefresh(playWin->gameWindow);	
}

void DARK_FOGG_COMING(WIN* playWin, GAME_CONFIG* cfg, BIRD* bird, STAR* starsArray, HUNTER* huntersArray, ALBATROS* albatros,int timeLeft){
	int FS=0; //fogg step
	// after setted time, fogg will apear, make window smaller 
	if((cfg->time_for_game * 4/5) == timeLeft){
		FS=1;			
	}
	if((cfg->time_for_game * 3/5) == timeLeft){
		FS=2;			
	}
	if((cfg->time_for_game * 2/5) == timeLeft){
		FS=3;			
	}
	if((cfg->time_for_game * 1/5) == timeLeft){
		FS=4;			
	}
	if(FS != 0){
		FS=0;
		DRAW_FOGG(playWin, cfg);

		// check if albatros will be in fogg
		if(albatros->state != ALB_HIDDEN){
			CHECK_IF_IN(&albatros->x, &albatros->y, &albatros->exactPosX, &albatros->exactPosY, &albatros->dirX, &albatros->dirY, cfg);
		}
		//check if bird will be in fogg
		CHECK_IF_IN(&bird->x, &bird->y, NULL, NULL, NULL, NULL, cfg);
		// chek if star will be in fogg
		for(int i=0;i<cfg->max_stars;i++){
			CHECK_IF_IN(&starsArray[i].x, &starsArray[i].y, NULL, NULL, NULL, NULL, cfg);
		}
		//check if hunter will be in fogg
		for(int i=0;i<cfg->max_hunters;i++){
			CHECK_IF_HUNTER_IN(&huntersArray[i],cfg);
		}
	}
}


//------------GAME FUNCTIONS-------------
void UPDATE_GAME_STATE(WIN* win, BIRD* bird, STAR* stars, HUNTER* hunters, ALBATROS* alb, GAME_CONFIG* cfg, int dir){
	MAP map;
	//move every entity and check if there are collisons
    if(alb->state != ALB_CARRY){ // if albatros carry, player unable to move
		// if speed 5, bird will move step by step 5 times
        for(int i=0; i<bird->speed; i++){
            switch(dir){ // current direction
                case 'w': 
					Move_UP(bird, cfg); 
					bird->symbol ='^'; 
					break;
                case 's': 
					Move_DOWN(bird, cfg);
					bird->symbol ='v'; 
					break;
                case 'a': 
					Move_LEFT(bird, cfg); 
					bird->symbol ='<'; 
					break;
                case 'd': 
					Move_RIGHT(bird, cfg); 
					bird->symbol ='>'; 
					break;
            }
			//have to check every single step, if there are any interactions
			UPDATE_HUNTERS_MAP(map, hunters, cfg);
            CHECK_COLLISION_WITH_MAP(map, bird, hunters, cfg);
            COLLECT_STARS(bird, stars, cfg);
            IS_BIRD_ATTACHED(bird, alb, cfg, hunters);
        }
    }
	//check if albatros move prevent some interactions bcs bird can be holdede
    FRIENDLY_ALBATROS_TAXI_MOVE(bird, alb, cfg, hunters);
    COLLECT_STARS(bird, stars, cfg);
	UPDATE_HUNTERS_MAP(map, hunters, cfg);
    CHECK_COLLISION_WITH_MAP(map, bird, hunters, cfg);
    SPAWN_STARS(win, stars, cfg);
    FALL_STARS(win, stars, cfg);
	//stars falled so need to check again
    COLLECT_STARS(bird, stars, cfg);
	//now spawn hunters and check interactions
    SPAWN_HUNTERS(win, hunters, bird, cfg);
    MOVING_HUNTERS(map, hunters, win, bird, cfg);
    HUNTERS_DASH(hunters, bird, cfg);
    UPDATE_HUNTERS_MAP(map, hunters, cfg);
    CHECK_COLLISION_WITH_MAP(map, bird, hunters, cfg);
}

void HANDLE_INPUT(int key, BIRD* bird, GAME_CONFIG* cfg, ALBATROS* alb, int* current_dir) {
    switch(key){
        case 'w': *current_dir = key; break;
        case 's': *current_dir = key; break;
        case 'a': *current_dir = key; break;
        case 'd': *current_dir = key; break;
        case 'o':
            if(bird->speed > cfg->min_bird_speed){
				bird->speed--;
			}
            break;
        case 'p':
            if(bird->speed < cfg->max_bird_speed){
				bird->speed++;
			}
            break;
        case 'y':
            if(cfg->taxi_uses > 0 && alb->state == ALB_HIDDEN){
                alb->state = ALB_FLY;
                SPAWN_ALBATROS(alb, cfg);
            }
            break;
    }
}

void SETUP(GAME_CONFIG* cfg, WIN* playWin, WIN* statsWin){
	LOAD_CONFIG("config.txt",cfg);
	Start();
	srand(cfg->seed); 
	INIT_WINDOWS(playWin, statsWin);
	keypad(playWin->gameWindow, TRUE); //able to use arrows
    nodelay(playWin->gameWindow, FALSE); // wait for players input
}

void ERASE_ALL(BIRD* bird, STAR* stars, HUNTER* hunters, ALBATROS* albatros, GAME_CONFIG* cfg){
    ERASE_STARS(stars, cfg);
    ERASE_BIRD(bird, cfg, albatros);
    ERASE_HUNTERS(hunters, cfg);
    ERASE_ALBATROS(albatros, cfg);
}

void DRAW_ALL(BIRD* bird, STAR* stars, HUNTER* hunters, ALBATROS* albatros, GAME_CONFIG* cfg){
    bird->animationTimer++; 
    DRAW_BIRD(bird);
    DRAW_STARS(stars, cfg);
    DRAW_HUNTERS(hunters, cfg);
    DRAW_ALBATROS(albatros);
}

int MALLOC(STAR** stars, HUNTER** hunters, HIGH_SCORE** scores, ALBATROS** alb, const GAME_CONFIG* cfg){
	//allocate memory for tables 
	*stars = (STAR*)malloc(cfg->max_stars * sizeof(STAR));
	*hunters = (HUNTER*)malloc(cfg->max_hunters * sizeof(HUNTER));
	*scores = (HIGH_SCORE*)malloc((TOP_N_SCORERS +1)*sizeof(HIGH_SCORE));
	*alb = (ALBATROS*)malloc(1*sizeof(ALBATROS));
	if(*stars == NULL || *hunters == NULL || *scores ==NULL || *alb == NULL){
		return 0;
    }
	return 1;
}

void INIT_ALL(BIRD* bird, STAR* stars, HUNTER* hunters, ALBATROS* alb, WIN* win, const GAME_CONFIG* cfg){
	//initialize all
	INIT_BIRD(bird,win,cfg);
	INIT_STARS(win,stars,cfg);
	INIT_HUNTERS(win,hunters,cfg);
	INIT_ALBATROS(win,alb,cfg);
}

void GAME_LOOP(WIN* pWin, WIN* sWin, BIRD* bird, STAR* stars, HUNTER* hunters, ALBATROS* alb, GAME_CONFIG* cfg, unsigned int* timeLeft){
	nodelay(pWin->gameWindow, TRUE); // not waiting for input, so game will continue all the time
	unsigned int countFrames =0;
	int pressed_key = NOKEY;
	int direction = 'd'; //needed for moving all the time, first move to right
	while(pressed_key!= QUIT){ //as long as player dont press 'q'
		pressed_key = wgetch(pWin->gameWindow);
		ERASE_ALL(bird, stars, hunters, alb, cfg);
		HANDLE_INPUT(pressed_key, bird, cfg , alb, &direction); //erase old positions
		if(pressed_key == QUIT && cfg->stars_to_win >0){
			break;
		}
		UPDATE_GAME_STATE(pWin, bird, stars, hunters, alb, cfg, direction);
		if(bird->lifeForce <=0 || *timeLeft ==0){
			pressed_key=QUIT;
		}
		if(cfg->stars_to_win<=0){
			break;
		}
		DRAW_ALL(bird, stars, hunters, alb, cfg); //draw new positions
		
		box(pWin->gameWindow, 0, 0);
		countFrames += FRAME_TIME; //sum time
		if(countFrames >=SCD){ // 1 second spend
			//every second 
			//erase old, draw new, check fogg and increase
			ERASE_ALL(bird,stars,hunters,alb,cfg);
			(*timeLeft)--;
			HUNTERS_COUNTS_AND_BOUNCES_INCREASE(cfg, *timeLeft);
			DARK_FOGG_COMING(pWin, cfg, bird, stars, hunters, alb, *timeLeft);
			DRAW_ALL(bird,stars,hunters,alb,cfg);
			countFrames =0;
		}
		UPDATE_STATS_WIN(sWin, bird, cfg, *timeLeft);
		//refresh all
		wrefresh(pWin->gameWindow);
		wrefresh(sWin->gameWindow);
		//rgulate fps , frames per second
		usleep(FRAME_TIME * SCD);

	}
}


//------------ENDGAME FUNCTION-------------
void HANDLE_ENDGAME(WIN* playWin, HIGH_SCORE* scores, BIRD* bird, GAME_CONFIG* cfg, unsigned int timeLeft){
    if(cfg->stars_to_win >0){
		timeLeft=0;
        COMMUNICATE_AFTER_LOSS(playWin, bird, cfg, timeLeft);
    } else {
        COMMUNICATE_AFTER_WIN(playWin, bird, cfg, timeLeft);
    }
    wrefresh(playWin->gameWindow);
    
    nodelay(playWin->gameWindow, FALSE); //wait for input 
    while(TRUE){
        int pressed = wgetch(playWin->gameWindow);
        if(pressed == 'r'){
            RANKING_STORED(scores, playWin, bird, cfg, timeLeft);
            break;
        }else if(pressed == QUIT){
            break;
        }
    }
}


//---------------MAIN FUNCTION------------------
int main(){
	//create structurs
	GAME_CONFIG cfg;
	WIN Play_Win;
	WIN Stats_Win;
	SETUP(&cfg, &Play_Win, &Stats_Win);
	//1 means player chose quit game 
	if(SHOW_MENU(&Play_Win, &cfg) ==1){
		delwin(Play_Win.gameWindow);
        delwin(Stats_Win.gameWindow);
        endwin();
        return 0;
	}
	// prepare game
	CLEAN_WIN(&Play_Win, 1);
    CLEAN_WIN(&Stats_Win, 1);
	LEVEL_INCREASE(&cfg);
	BIRD Play_Bird;
	//set for null, than allocate memory
	STAR* Play_Stars = NULL;
    HUNTER* Play_Hunter = NULL;
    HIGH_SCORE* Play_Scores = NULL;
    ALBATROS* Play_Albatros = NULL;
	if(!MALLOC(&Play_Stars, &Play_Hunter, &Play_Scores, &Play_Albatros, &cfg)){
		endwin();
        fprintf(stderr, "Brak pamieci RAM!\n");
        return 1;
	}
	INIT_ALL(&Play_Bird, Play_Stars, Play_Hunter, Play_Albatros, &Play_Win, &cfg);
	unsigned int timeLeft = cfg.time_for_game;
	//give everything to game loop and go back when game ended
	GAME_LOOP(&Play_Win, &Stats_Win, &Play_Bird, Play_Stars, Play_Hunter, Play_Albatros, &cfg, &timeLeft);
	//cleaning all, and free memory after ended game 
	CLEAN_WIN(&Play_Win, 1);
	CLEAN_WIN(&Stats_Win, 1);
	HANDLE_ENDGAME(&Play_Win, Play_Scores, &Play_Bird, &cfg, timeLeft);
	delwin(Play_Win.gameWindow);
	delwin(Stats_Win.gameWindow);
	free(Play_Stars);
	free(Play_Hunter);
	free(Play_Albatros);
	free(Play_Scores);
	endwin();
	return 0;
}
