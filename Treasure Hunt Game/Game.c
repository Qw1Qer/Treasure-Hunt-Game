#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>     
#include <string.h>   

#define INDENT "\t\t\t\t\t\t" 
#define INDENT2 "\t\t\t\t"
#define ROWS 10
#define COLS 10
#define MAX_HP 3
#define MAX_TURNS 40
#define MAX_TREASURES 6
#define TABLE "ID      | Player Name     | Treasures  | Lives  | Moves "
#define LINE "--------------------------------------------------------"

// Creating a player structure for conveniently passing arguments to functions
typedef struct {
	int id;
	char name[50];
	int x;
	int y;
	int hp;
	int treasures;
	int turns;
} Player;

char gameMessage[50] = ""; // - variable for displaying messages to the player


int generateId() {
	static int counter = 0;
	return (int)(time(NULL) % 100000) * 100 + (++counter % 100);
}

// ---------- Generation functions block -----------

// Function for clearing fields 
void clearingField(char field[ROWS][COLS]) {
	
	for (int row = 0; row < ROWS; row++) {
		for (int col = 0; col < COLS; col++) {
			field[row][col] = '?';
		}
	}

	field[0][0] = 'P';
	field[9][9] = 'E';
}

// Function for generating objects on the field (traps, treasures, obstacles)
void coordinateGeneration(char symbol, char field[ROWS][COLS], int count) {
	
	int x, y;

	for (int i = 0; i < count; i++) {
		do {
			x = rand() % 10;
			y = rand() % 10;
		} while (field[y][x] != '?');
		field[y][x] = symbol;
	}
}

// BFS check for path 
int isPathAvailable(char hideField[ROWS][COLS]) {
	
	int visited[ROWS][COLS] = { 0 };
	int queue[ROWS * COLS][2];
	int head = 0, tail = 0;

	queue[tail][0] = 0;
	queue[tail][1] = 0;
	tail++;
	visited[0][0] = 1;

	int dy[] = { -1, 1, 0, 0 };
	int dx[] = { 0, 0, -1, 1 };

	while (head < tail) {
		int currentY = queue[head][0];
		int currentX = queue[head][1];
		head++;

		if (currentX == COLS - 1 && currentY == ROWS - 1) {
			return 1;
		}

		for (int i = 0; i < 4; i++) {
			int nextY = currentY + dy[i];
			int nextX = currentX + dx[i];

			if (nextX >= 0 && nextX < COLS && nextY >= 0 && nextY < ROWS) {
				if (!visited[nextY][nextX] && hideField[nextY][nextX] != '-') {
					visited[nextY][nextX] = 1;
					queue[tail][0] = nextY;
					queue[tail][1] = nextX;
					tail++;
				}
			}
		}
	}
	return 0;
}

// Function for generating a field
void fieldGeneration(char field[ROWS][COLS], char hideField[ROWS][COLS]) {
	
	clearingField(field);
	
	do {
		clearingField(hideField);
		coordinateGeneration('T', hideField, MAX_TREASURES);
		coordinateGeneration('X', hideField, 5);
		coordinateGeneration('-', hideField, 8);
	} while (!isPathAvailable(hideField)); // - game playability check
}

// Function for rendering the field on the screen
void fieldRendering(char field[ROWS][COLS]) {
	
	for (int row = 0; row < ROWS; row++) {
		printf(INDENT);
		for (int col = 0; col < COLS; col++) {
			printf(" %c ", field[row][col]);
		}
		printf("\n");
	}
	printf("\n");
}

// ---------- Save functions block --------------

// Save game function
void saveGame(Player* p, char name[], char field[ROWS][COLS], char hideField[ROWS][COLS]) {
	
	FILE* save;
	save = fopen("saved_games.txt", "a");

	if (save == NULL) { // - checking that the file has opened
		strcpy(gameMessage, "Cannot open file to save!\n");
		return;
	}

	p->id = generateId();

	// Save statuses HP, name , treasure , turns , x and y coordinates 
	fprintf(save, "%d %s %d %d %d %d %d\n",
		p->id, name, p->x, p->y, p->hp, p->treasures, p->turns);

	// Save field 
	for (int row = 0; row < ROWS; row++) {
		for (int col = 0; col < COLS; col++) {
			fprintf(save, "%c", field[row][col]);
		}
		fprintf(save, "\n");
	}

	// Save hidden field 
	for (int row = 0; row < ROWS; row++) {
		for (int col = 0; col < COLS; col++) {
			fprintf(save, "%c", hideField[row][col]);
		}
		fprintf(save, "\n");
	}

	fclose(save);
	strcpy(gameMessage,"The game was saved\n");
}

// Save results after the game 
void saveResult(Player* p, const char* result) {
	
	FILE* save;
	save = fopen("results.txt", "a");
	if (save == NULL) return;
	
	fprintf(save, "%d,%s,%s,%d,%d\n",
		p->id, p->name, result, (MAX_TURNS - p->turns), p->treasures);
	fclose(save);
}

//  ---------- Check functions block ------------

// Function for verifying the validity of a move
void checkTurn(char button, char hideField[ROWS][COLS], char field[ROWS][COLS], Player* player, int action) {
	
	int targetX = player->x;
	int targetY = player->y;

	if (button == 'W' || button == 'S') { // - determine the axis
		targetY += action;
	}
	else {
		targetX += action;
	}

	if (targetX < 0 || targetX >= COLS || targetY < 0 || targetY >= ROWS) {
		strcpy(gameMessage, "Wrong turn, repeat\n");
		return;
	}

	char cell = hideField[targetY][targetX];

	if (cell == '-') {
		strcpy(gameMessage, "You have encountered an obstacle\n");
		field[targetY][targetX] = '-';
		return;
	}

	if (cell == 'E' && player->treasures < MAX_TREASURES) {
		strcpy(gameMessage, "You haven't found all the treasures yet\n");
		field[targetY][targetX] = 'E';
		return;
	}

	if (cell == 'X') {
		player->hp--;
		hideField[targetY][targetX] = '.';
		strcpy(gameMessage, "\tTrap! -1 HP\n");
	}
	if (cell == 'T') {
		player->treasures++;
		hideField[targetY][targetX] = '.';
		strcpy(gameMessage, "    You find a Treasure!\n");
	}

	field[player->y][player->x] = '.';
	field[targetY][targetX] = 'P';

	player->x = targetX;
	player->y = targetY;
	player->turns--;
}

// Game-over check function
int checkFinish(Player* player) {
	
	if (player->hp <= 0) {
		strcpy(gameMessage, "You lost all HP\n");
		saveResult(player, "LOSS");
		return 0;
	}
	else if (player->turns <= 0) {
		strcpy(gameMessage, "You lost all Turns\n");
		saveResult(player, "LOSS");
		return 0;
	}
	else if ((player->x == COLS - 1 && player->y == ROWS - 1) && player->treasures == MAX_TREASURES) {
		strcpy(gameMessage, "You Win\n");
		saveResult(player, "WIN");
		return 0;
	}
	return 1;
}

// Game 
int Game(Player* player, char field[ROWS][COLS], char hideField[ROWS][COLS], int isLoaded) {
	
	char currentTurn;
	int choice;
	gameMessage[0] = '\0';
	
	// For new game 
	if (isLoaded == 0) {
		player->id = generateId();
		player->x = 0;
		player->y = 0;
		player->hp = MAX_HP;
		player->treasures = 0;
		player->turns = MAX_TURNS;
		system("cls");
		printf(INDENT"Enter your name: ");
		scanf("%49s", player->name);

		fieldGeneration(field, hideField);
	}

	do { // - gameplay loop
		system("cls");
		printf("\n\n");
		fieldRendering(field);
		if (gameMessage[0] != '\0') {
			printf(INDENT "%s", gameMessage);
		}
		// Displaying player stats
		printf(INDENT INDENT "| Your HP: %d |\n"
			INDENT INDENT "| Treasures: %d / %d |\n"
			INDENT INDENT "| Turns : %d |\n"
			, player->hp, player->treasures,MAX_TREASURES, player->turns);

		printf("\nPlease make a turn (W,A,S,D) ");
		scanf(" %c", &currentTurn);
		while (getchar() != '\n'); // -сlearing the input buffer to avoid issues with subsequent inputs
		gameMessage[0] = '\0';
		// Checking the player's choice and executing the corresponding action
		switch (currentTurn) {
		case 's': 
		case 'S':
			checkTurn('S', hideField, field, player, 1);
			break;
		case 'd': 
		case 'D':
			checkTurn('D', hideField, field, player, 1);
			break;
		case 'a': 
		case 'A':
			checkTurn('A', hideField, field, player, -1);
			break;
		case 'w': 
		case 'W':
			checkTurn('W', hideField, field, player, -1);
			break;
		case 'q': 
		case 'Q':
			saveGame(player, player->name, field, hideField);
			break;
		default:
			strcpy(gameMessage, "You chose a wrong value!\n");
			break;
		}
	} while (checkFinish(player));
	
	// Post-game statistics
	system("cls");
	printf(INDENT "\n\n");
	fieldRendering(field);
	printf("\n"INDENT"=== GAME OVER ===\n");
	if (gameMessage[0] != '\0') {
		printf(INDENT "%s\n", gameMessage);
	}
	printf(INDENT "Total moves made: %d\n", MAX_TURNS - player->turns);
	printf(INDENT "Treasures collected: %d/%d\n", player->treasures,MAX_TREASURES);
	printf(INDENT "1.Start a new game\n");
	printf(INDENT "2.Return to the main menu?\n");
	// Action selection after the game phase
	do {
		printf(INDENT "Your choice: ");
		if (scanf("%d", &choice) != 1) {
			while (getchar() != '\n'); 
			choice = 0;                
		}
		switch (choice) {
		case 1:
			return 1;
		case 2:
			return 0;
		default:
			printf(INDENT "Invalid choice. Try again.\n");

		}
	} while (choice != 1 && choice != 2);
}

// -------------- Menu functions block ---------------

// Function for skipping field elements in the file
void skipFields(FILE* file) {
	
	char skipLine[100];

	for (int i = 0; i < ROWS * 2; i++) {
		fgets(skipLine, sizeof(skipLine), file);
	}

}

// List of all saved games in the file
void listAllGames() {
	
	system("cls");

	FILE* file = fopen("saved_games.txt", "r");
	
	if (file == NULL) {
		printf(INDENT "No saved games found.\n");
		return;
	}

	int id, x, y, hp, treasures, turns;
	char name[50];

	printf("\n"INDENT2 TABLE "\n");
	printf(INDENT2 LINE"\n");

	while (fscanf(file, "%d %49s %d %d %d %d %d ", &id, name, &x, &y, &hp, &treasures, &turns) == 7) { // - read game data from the file and check validity
		printf(INDENT2 "%-5d | %-15s | %-10d | %-6d | %-5d\n", id, name, treasures, hp, turns);
		printf(INDENT2 LINE"\n");

		skipFields(file); // - skip the field and hidden field lines 
	}
	fclose(file);
	printf("\n");
}

// List of games for a specific player 
void searchByPlayer() {
	
	char searchName[50];
	
	printf(INDENT "Enter player name: ");
	scanf("%49s", searchName);

	system("cls");

	FILE* file = fopen("saved_games.txt", "r");
	
	if (file == NULL) {
		printf(INDENT "No saved games found.\n");
		return;
	}

	int id, x, y, hp, treasures, turns, found = 0;
	char name[50];

	printf("\n"INDENT2 TABLE "\n");
	printf(INDENT2 LINE"\n");

	while (fscanf(file, "%d %49s %d %d %d %d %d ", &id, name, &x, &y, &hp, &treasures, &turns) == 7) {
		if (strcmp(name, searchName) == 0) {
			printf(INDENT2"%-5d | %-15s | %-10d | %-6d | %-5d\n", id, name, treasures, hp, turns);
			printf(INDENT2 LINE"\n");
			found = 1;
		}

		skipFields(file);
	}
	if (!found) printf(INDENT "No games found for player '%s'.\n", searchName);
	fclose(file);
	printf("\n");
}

// Show saved map 
void showSavedMap() {
	
	int searchId;
	
	printf(INDENT "Enter game ID: ");
	scanf("%d", &searchId);

	system("cls");

	FILE* file = fopen("saved_games.txt", "r");
	if (file == NULL) return;

	int id, x, y, hp, treasures, turns, found = 0;
	char name[50];
	char rowStr[100];

	while (fscanf(file, "%d %49s %d %d %d %d %d ", &id, name, &x, &y, &hp, &treasures, &turns) == 7) {
		// Check if the current game ID matches the search ID
		if (id == searchId) {
			found = 1;
			printf("\n"INDENT2 "Player: %s | Position: (%d,%d) | Treasures: %d | Lives: %d | Moves: %d\n\n",
				name, x, y, treasures, hp, turns);
			// Displaying the field
			for (int r = 0; r < ROWS; r++) {
				fgets(rowStr, sizeof(rowStr), file);
				printf(INDENT);
				for (int col = 0; col < COLS; col++) printf(" %c ", rowStr[col]);
				printf("\n");
			}
			// Skip the hidden field lines
			for (int r = 0; r < ROWS; r++) fgets(rowStr, sizeof(rowStr), file);
			break;
		}
		else {
			skipFields(file);
		}
	}
	if (!found) printf(INDENT "Game with ID %d not found.\n", searchId);
	fclose(file);
	printf("\n");
}

// Function for loading game by ID
int loadGamebyId() {

	int searchId;
	printf(INDENT "Enter game ID to load: ");

	scanf("%d", &searchId);

	FILE* file = fopen("saved_games.txt", "r");
	if (file == NULL) {
		printf(INDENT "No saved games found.\n");
		return 0;
	}

	int id, x, y, hp, treasures, turns, found = 0;
	char name[50];
	char rowStr[100];

	Player player;
	char field[ROWS][COLS], hideField[ROWS][COLS];

	while (fscanf(file, "%d %49s %d %d %d %d %d ", &id, name, &x, &y, &hp, &treasures, &turns) == 7) {
		
		if (id == searchId) {
			found = 1;
			player.id = id;
			strcpy(player.name, name);
			player.x = x; player.y = y; player.hp = hp; player.treasures = treasures; player.turns = turns;

			for (int r = 0; r < ROWS; r++) {
				fgets(rowStr, sizeof(rowStr), file);
				for (int col = 0; col < COLS; col++) field[r][col] = rowStr[col];
			}

			for (int r = 0; r < ROWS; r++) {
				fgets(rowStr, sizeof(rowStr), file);
				for (int col = 0; col < COLS; col++) hideField[r][col] = rowStr[col];
			}
			break;
		}
		else {
			skipFields(file);
		}
	}
	fclose(file);
	// If the game was found, start the game loop
	if (found) {

		int playAgain = Game(&player, field, hideField, 1);

		while (playAgain == 1) {
			system("cls");
			playAgain = Game(&player, field, hideField, 0);
		}
		return 1;
	}
	else {
		printf(INDENT "Game with ID %d not found.\n", searchId);
		
		return 0;
	}
}

// Function for displaying the save menu
void saveMenu() {

	system("cls");
	int choice;

	do {
		printf("\n" INDENT "--------- LOAD MENU ---------\n");
		printf(INDENT "1. List all saved games\n");
		printf(INDENT "2. List all saved games for a particular player\n");
		printf(INDENT "3. Show the map of one of the saved games\n");
		printf(INDENT "4. Load a saved game\n");
		printf(INDENT "5. Return to the main menu\n");
		printf(INDENT "-----------------------------\n");
		printf(INDENT "Your choice: ");

		if (scanf("%d", &choice) != 1) {
			while (getchar() != '\n');
			choice = 0;
		}

		switch (choice) {
		case 1:
			listAllGames();
			break;
		case 2:
			searchByPlayer();
			break;
		case 3:
			showSavedMap();
			break;
		case 4:
			if (loadGamebyId() == 1) {
				system("cls");
				return;
			}
			break;
		case 5:
			system("cls");
			break;
		default:
			system("cls");
			printf(INDENT "Invalid choice. Try again.\n");
		}
	} while (choice != 5);
}
// Function for displaying the main menu
void Menu() {
	
	int choice;
	
	do {
		printf("\n" INDENT "--------- MENU ---------\n");
		printf(INDENT "1. Start a new game\n");
		printf(INDENT "2. Load an already saved game\n");
		printf(INDENT "3. Exit the game\n");
		printf(INDENT "------------------------\n");
		printf(INDENT "Your choice: ");
		
		// Input validation for the menu choice
		if (scanf("%d", &choice) != 1) {
			while (getchar() != '\n');
			choice = 0;
		}

		switch (choice) {
		case 1: {
			// Start a new game if the player chooses option 1 at the end of the game 
			int playAgain = 1;
			while (playAgain == 1) {
				Player player;
				char field[ROWS][COLS], hideField[ROWS][COLS];
				playAgain = Game(&player, field, hideField, 0);
			}
		} break;
		case 2:
			saveMenu();
			break;
		case 3:
			break;
		default:
			system("cls");
			printf(INDENT "Invalid choice. Try again.\n");
		}
	} while (choice != 3);
}

int main() {
	// Seed the random number generator with the current time
	srand(time(NULL));
	Menu();
	return 0;
}