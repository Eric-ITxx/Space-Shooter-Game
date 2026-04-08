// PF-Project - Space Shooter Game
// A simple space shooter game built with SFML
// Coders: Muaz-Ur-Rehman (25L-0771), Muhammad Abdullah Qammar (25L-0754), Ayesha Sajjad (25L-0779)
// Resolution: 1024x768

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <string>
#include <fstream>
#include <cmath>

using namespace std;
using namespace sf;

// ============================================================
// CONFIGURATION - Global constants that define game parameters
// ============================================================

const unsigned int WINDOW_W = 1024; // Window width in pixels
const unsigned int WINDOW_H = 768; // Window height in pixels

const int ENEMY_ROWS = 8; // Number of rows in enemy array
const int ENEMY_COLS = 16; // Number of columns in enemy array
const int MAX_ENEMIES = ENEMY_ROWS * ENEMY_COLS;

const int BULLET_ROWS = 16; // Number of rows in bullet array
const int BULLET_COLS = 16; // Number of columns in bullet array
const int MAX_BULLETS = BULLET_ROWS * BULLET_COLS;

const int E_BULLET_ROWS = 8; // Number of rows in enemy bullet array
const int E_BULLET_COLS = 16; // Number of columns in enemy bullet array
const int MAX_ENEMY_BULLETS = E_BULLET_ROWS * E_BULLET_COLS;

const int PWR_ROWS = 2; // Number of rows in powerup array
const int PWR_COLS = 4; // Number of columns in powerup array
const int MAX_POWERUPS = PWR_ROWS * PWR_COLS; // Maximum powerups = 8

const int MAX_LEVEL = 5; // Maximum level before victory

const float PLAYER_SPEED = 420.0f; // Player movement speed
const float BULLET_SPEED = 900.0f; // Player bullet speed
const float ENEMY_BULLET_SPEED = 220.0f; // Enemy bullet speed
const float PLAYER_SHOOT_COOLDOWN = 0.18f; // Minimum time between player shots (seconds)
const float ENEMY_SPAWN_Y_MIN = -300.0f; // Minimum Y position for enemy spawn (above screen)
const float ENEMY_SPAWN_Y_MAX = -40.0f; // Maximum Y position for enemy spawn (above screen)

// File paths for saving game data
const char* SAVE_FILENAME = "savegame.dat"; // Save game file
const char* HIGHSCORE_FILENAME = "highscore.txt"; // High score file

// Sound effect file paths
const char* SOUND_SHOOT = "assets/sounds/shoot.wav";       // Player shooting sound
const char* SOUND_EXPLODE = "assets/sounds/explode.wav";      // Explosion sound
const char* SOUND_POWERUP = "assets/sounds/powerup.wav";      // Powerup collection sound
const char* SOUND_GAMEOVER = "assets/sounds/gameover.wav";     // Game over sound

//Background Image
Texture bgTexture;
Sprite bgSprite;
bool haveBackground = false;

// =====================================================
// ENUMS AND STRUCTS - Data structures for game entities
// =====================================================

// Game states - controls what screen/mode the game is in
enum GameState {
	GS_MENU,         // Main menu screen
	GS_INSTRUCTIONS, // Instructions screen
	GS_PLAYING,      // Gameplay screen
	GS_PAUSED,       // Game paused
	GS_GAMEOVER,     // Game over screen
	GS_VICTORY       // Victory screen
};

// Sprite entity - represents any moving object (enemy, bullet, powerup)
struct SpriteEntity {
	bool active;   // Is this thingy alive or dead?
	Sprite sprite;  // SFML sprite for rendering
	float vx;  // Velocity in X direction
	float vy;  // Velocity in Y direction
};

// Player state - all data about the player
struct PlayerState {
	float x;  // X position of player
	float y;  // Y position of player
	int lives;  // Number of lives remaining
	bool shieldActive;  // Is the shield powerup active?
	float shootTimer;  // Timer for shooting cooldown
};

// ===========================================
// GLOBAL VARIABLES - Game state and resources
// ===========================================

GameState gameState = GS_MENU; // Current game state (starts at menu)
RenderWindow gWindow;  // Main game window

// Textures ()
Font gFont; // Font for rendering text

PlayerState player; // The player's state

//Fighter Jet
Texture playerTexture;  
Sprite playerSprite;    
bool havePlayerTexture = false; 

//Enemy UFO
Texture enemyTexture;        
bool haveEnemyTexture = false;

// 2D arrays for all game entities
SpriteEntity bullets[BULLET_ROWS][BULLET_COLS];           // Player bullets
SpriteEntity enemies[ENEMY_ROWS][ENEMY_COLS];             // Enemies
SpriteEntity enemyBullets[E_BULLET_ROWS][E_BULLET_COLS]; // Enemy bullets
SpriteEntity powerups[PWR_ROWS][PWR_COLS];                // Powerups (shields)

// Game statistics
int score = 0;  // Current score
int highScore = 0;  // High score (loaded from file)
int levelNow = 1;  // Current level

// Level timing
float levelTimer = 0.0f;     // Time elapsed in current level
float levelDuration = 25.0f;     // Minimum duration per level (changes with level)

int enemiesThisLevel = 0;    // Total enemies spawned this level
int enemiesAlive = 0;     // Current number of alive enemies

// Sound effects
SoundBuffer bufShoot, bufExplode, bufPowerup, bufGameover;  // Sound buffers
Sound sndShoot, sndExplode, sndPowerup, sndGameover;  // Sound objects
bool haveSoundShoot = false;   // Did shoot sound load successfully?
bool haveSoundExplode = false;  // Did explode sound load successfully?
bool haveSoundPowerup = false;  // Did powerup sound load successfully?
bool haveSoundGameover = false;  // Did gameover sound load successfully?

// Text objects for UI
Text hudScore;   // Score display
Text hudLives;   // Lives display
Text hudLevel;   // Level display
Text textLarge;   // Large text (titles)
Text textSmall;   // Small text (instructions)

// ==========================================================
// UTILITY FUNCTIONS - Helper functions for common operations
// ==========================================================

// Generate random integer between a and b (inclusive)
int randInt(int a, int b) {
	return a + (rand() % (b - a + 1)); // Random number in range [a, b]
}

// Clamp a float value between lo and hi
float clampf(float v, float lo, float hi) {
	if (v < lo) return lo; // If below minimum, return minimum
	if (v > hi) return hi; // If above maximum, return maximum
	return v; // Otherwise return value unchanged
}

// Check if two rectangles intersect (collision detection)
bool rectsIntersect(const FloatRect& a, const FloatRect& b) {
	return a.intersects(b); // Use SFML's built-in intersection test
}

// ==================================================================
// ARRAY ACCESS HELPERS - Functions to access 2D arrays with 1D index
// ==================================================================

// Get reference to bullet at given flat index
SpriteEntity& bulletAtIndex(int idx) {
	int r = idx / BULLET_COLS;  // Calculate row from index
	int c = idx % BULLET_COLS;  // Calculate column from index
	return bullets[r][c];  // Return reference to bullet
}

// Find first inactive bullet slot and return its flat index (-1 if none)
int findFreeBulletIndex() {
	for (int r = 0; r < BULLET_ROWS; ++r) { // Loop through rows
		for (int c = 0; c < BULLET_COLS; ++c) { // Loop through columns
			if (!bullets[r][c].active) {  // If this bullet is inactive
				return r * BULLET_COLS + c;                                            // Return its flat index
			}
		}
	}
	return -1; // No free bullet found
}

// Get reference to enemy bullet at given flat index
SpriteEntity& eBulletAtIndex(int idx) {
	int r = idx / E_BULLET_COLS; // Calculate row from index
	int c = idx % E_BULLET_COLS; // Calculate column from index
	return enemyBullets[r][c]; // Return reference to enemy bullet
}

// Find first inactive enemy bullet slot and return its flat index (-1 if none)
int findFreeEnemyBulletIndex() {
	for (int r = 0; r < E_BULLET_ROWS; ++r) {  // Loop through rows
		for (int c = 0; c < E_BULLET_COLS; ++c) {  // Loop through columns
			if (!enemyBullets[r][c].active) {  // If this bullet is inactive
				return r * E_BULLET_COLS + c;                                           // Return its flat index
			}
		}
	}
	return -1; // No free enemy bullet found
}

// ============================================
// FILE I/O FUNCTIONS - Load and save game data
// ============================================

// Load high score from file
void loadHighScore() {
	ifstream in(HIGHSCORE_FILENAME); // Open high score file for reading
	if (!in.is_open()) {  // If file doesn't exist or can't open
		highScore = 0;  // Set high score to 0
		return;  // Exit function
	}
	in >> highScore;  // Read high score from file
}

// Save high score to file
void saveHighScore() {
	ofstream out(HIGHSCORE_FILENAME);   // Open high score file for writing
	if (!out.is_open()) return;   // If can't open, exit
	out << highScore;  // Write high score to file
}

// Save current game state to file
void saveGame() {
	ofstream out(SAVE_FILENAME);   // Open save file for writing
	if (!out.is_open()) return;   // If can't open, exit
	// Write all game state to file (space-separated)
	out << levelNow << ' ' << score << ' ' << player.lives << ' '
		<< player.x << ' ' << player.y << ' ' << (player.shieldActive ? 1 : 0) << '\n';
	out.close(); // Close file
}

// Load saved game state from file
bool loadGame() {
	ifstream in(SAVE_FILENAME);  // Open save file for reading
	if (!in.is_open()) return false;  // If file doesn't exist, return false
	int sf = 0;  // Temporary variable for shield flag
	// Read all game state from file
	in >> levelNow >> score >> player.lives >> player.x >> player.y >> sf;
	player.shieldActive = (sf != 0);  // Convert integer to boolean
	levelTimer = 0.0f;  // Reset level timer
	in.close();   // Close file
	return true;   // Return success
}

// ======================================================
// ENTITY MANAGEMENT - Initialize and spawn game entities
// ======================================================

// Clear all entities (set all to inactive)
void clearEntities() {
	// Clear all bullets
	for (int r = 0; r < BULLET_ROWS; ++r) {
		for (int c = 0; c < BULLET_COLS; ++c) {
			bullets[r][c].active = false; // Deactivate this bullet
		}
	}
	// Clear all enemies
	for (int r = 0; r < ENEMY_ROWS; ++r) {
		for (int c = 0; c < ENEMY_COLS; ++c) {
			enemies[r][c].active = false; // Deactivate this enemy
		}
	}
	// Clear all enemy bullets
	for (int r = 0; r < E_BULLET_ROWS; ++r) {
		for (int c = 0; c < E_BULLET_COLS; ++c) {
			enemyBullets[r][c].active = false; // Deactivate this enemy bullet
		}
	}
	// Clear all powerups
	for (int r = 0; r < PWR_ROWS; ++r) {
		for (int c = 0; c < PWR_COLS; ++c) {
			powerups[r][c].active = false; // Deactivate this powerup
		}
	}
}

// Spawn enemies for a given level
void spawnEnemiesForLevel(int level) {
	// Calculate number of enemies for this level (increases with level)
	// Use min/max to keep it reasonable
	int count = level * 7;  // Start calculation
	if (count < 6) count = 6;  // Minimum 6 enemies
	if (count > MAX_ENEMIES) count = MAX_ENEMIES; // Maximum 128 enemies

	enemiesThisLevel = count;  // Store total enemies for this level
	enemiesAlive = 0;   // Reset alive counter
	levelTimer = 0.0f;   // Reset level timer

	// Set level duration (longer for higher levels)
	levelDuration = 20.0f + level * 12.0f; // Level 1 = 32s, Level 5 = 80s

	// Place enemies in grid pattern
	int placed = 0; // Counter for placed enemies
	for (int r = 0; r < ENEMY_ROWS && placed < count; ++r) {  // Loop through rows
		for (int c = 0; c < ENEMY_COLS && placed < count; ++c) {  // Loop through columns
			SpriteEntity& E = enemies[r][c];  // Get reference to this enemy slot
			E.active = true;  // Activate this enemy

			// Calculate X position (spread across screen width)
			float x = 60.0f + (c % ENEMY_COLS) * ((WINDOW_W - 120.0f) / (ENEMY_COLS < count ? ENEMY_COLS : count));

			// Calculate Y position (above screen, staggered by row)
			float y = (float)randInt((int)ENEMY_SPAWN_Y_MIN, (int)ENEMY_SPAWN_Y_MAX) - (r * 28.0f);

			// Add small random offset to X position
			E.sprite.setPosition(x + randInt(-20, 20), y);

			E.vx = 0.0f; // No horizontal movement
			// Vertical speed increases with level with slight changes (for uniqueness? idk)
			E.vy = 30.0f + level * 18.0f + randInt(-6, 6);

			++placed; // Increment placed counter
			++enemiesAlive; // Increment alive counter
		}
	}
}

// Randomly spawn a powerup (rare)
void spawnPowerupRandom() {
	// First check if any powerup is already active
	bool anyActive = false; // Flag to track if powerup exists
	for (int r = 0; r < PWR_ROWS; ++r) {  // Loop through rows
		for (int c = 0; c < PWR_COLS; ++c) {  // Loop through columns
			if (powerups[r][c].active) {  // If this powerup is active
				anyActive = true;                                                                       // Set flag
			}
		}
	}
	if (anyActive) return; // If powerup already exists, don't spawn another

	// Random chance to spawn (1 in 1600 per frame)
	int chance = randInt(0, 1600); // Generate random number
	if (chance != 0) return; // If not 0, don't spawn

	// Find first inactive powerup slot and spawn there
	for (int r = 0; r < PWR_ROWS; ++r) {
		for (int c = 0; c < PWR_COLS; ++c) {
			if (!powerups[r][c].active) {  // If this slot is free
				powerups[r][c].active = true;  // Activate it
				// Spawn at random X position, above screen and which comes down
				float x = (float)randInt(40, WINDOW_W - 40);
				float y = ENEMY_SPAWN_Y_MIN - 20.0f;
				powerups[r][c].sprite.setPosition(x, y);
				powerups[r][c].vx = 0.0f;     // No horizontal movement
				powerups[r][c].vy = 110.0f;      // Downward movement
				return; // Exit after spawning one powerup
			}
		}
	}
}

// =========================================================
// COLLISION DETECTION - Helper functions for bounding boxes
// =========================================================

// Get safe bounding rectangle for sprite (with fallback size)
FloatRect getSafeBounds(const Sprite& s, float fallbackW, float fallbackH) {
	FloatRect b = s.getGlobalBounds(); // Get sprite's bounding box
	if (b.width <= 0.001f || b.height <= 0.001f) {
		float x = s.getPosition().x; // Get sprite position
		float y = s.getPosition().y;
		// Return rectangle centered at position
		return FloatRect(x - fallbackW * 0.5f, y - fallbackH * 0.5f, fallbackW, fallbackH);
	}
	return b; // Return actual bounds
}

// ==================================================================
// COLLISION HANDLERS - Detect and handle collisions between entities
// ==================================================================

// Handle collisions between player bullets and enemies
void handleBulletEnemyCollisions() {
	// Loop through all bullets
	for (int br = 0; br < BULLET_ROWS; ++br) {
		for (int bc = 0; bc < BULLET_COLS; ++bc) {
			SpriteEntity& B = bullets[br][bc]; // Get reference to bullet
			if (!B.active) continue; // Skip if bullet inactive

			// Get bullet's bounding box
			FloatRect brb = getSafeBounds(B.sprite, 8.0f, 8.0f);

			// Loop through all enemies
			for (int er = 0; er < ENEMY_ROWS; ++er) {
				for (int ec = 0; ec < ENEMY_COLS; ++ec) {
					SpriteEntity& E = enemies[er][ec]; // Get reference to enemy
					if (!E.active) continue; // Skip if enemy inactive

					// Get enemy's bounding box
					FloatRect erb = getSafeBounds(E.sprite, 48.0f, 48.0f);

					// Check if bullet and enemy intersect
					if (brb.intersects(erb)) {
						E.active = false; // Destroy enemy
						B.active = false; // Destroy bullet
						// Decrement alive counter (ensure it doesn't go negative)
						enemiesAlive = enemiesAlive - 1;
						if (enemiesAlive < 0) enemiesAlive = 0;
						// Award points (more points for higher levels)
						score += (levelNow * 10);
						// Play explosion sound
						if (haveSoundExplode) sndExplode.play();
						goto next_bullet; // Move to next bullet (collision handled)
					}
				}
			}
		next_bullet:;                                                                       // Label to skip to next bullet
		}
	}
}

// Handle collisions between enemies and player
void handleEnemyPlayerCollisions() {
	Sprite ps; // Create temporary sprite for player position
	ps.setPosition(player.x, player.y); // Set to player position
	FloatRect pr = getSafeBounds(ps, 40.0f, 40.0f); // Get player bounds

	// Loop through all enemies
	for (int er = 0; er < ENEMY_ROWS; ++er) {
		for (int ec = 0; ec < ENEMY_COLS; ++ec) {
			SpriteEntity& E = enemies[er][ec]; // Get reference to enemy
			if (!E.active) continue;  // Skip if enemy inactive

			// Get enemy's bounding box
			FloatRect erb = getSafeBounds(E.sprite, 48.0f, 48.0f);

			// Check if player and enemy intersect
			if (pr.intersects(erb)) {
				E.active = false; // Destroy enemy
				// Decrement alive counter
				enemiesAlive = enemiesAlive - 1;
				if (enemiesAlive < 0) enemiesAlive = 0;

				// Check if player has shield
				if (player.shieldActive) {
					player.shieldActive = false; // Remove shield
					if (haveSoundPowerup) sndPowerup.play(); // Play powerup sound
				}
				else {
					player.lives--; // Lose a life
					if (haveSoundExplode) sndExplode.play(); // Play explosion sound
				}
			}
		}
	}
}

// Handle collisions between powerups and player
void handlePowerupPlayerCollisions() {
	Sprite ps; // Create temporary sprite for player position
	ps.setPosition(player.x, player.y); // Set to player position
	FloatRect pr = getSafeBounds(ps, 40.0f, 40.0f); // Get player bounds

	// Loop through all powerups
	for (int r = 0; r < PWR_ROWS; ++r) {
		for (int c = 0; c < PWR_COLS; ++c) {
			SpriteEntity& P = powerups[r][c]; // Get reference to powerup
			if (!P.active) continue;  // Skip if powerup inactive

			// Get powerup's bounding box
			FloatRect pb = getSafeBounds(P.sprite, 28.0f, 28.0f);

			// Check if player and powerup intersect
			if (pr.intersects(pb)) {
				P.active = false; // Destroy powerup
				player.shieldActive = true; // Activate shield
				if (haveSoundPowerup) sndPowerup.play(); // Play powerup sound
			}
		}
	}
}

// =====================================
// ENEMY BEHAVIOR - Enemy shooting logic
// =====================================

// Enemies randomly shoot bullets
void enemyTryShoot(float dt) {
	// Calculate shooting chance (easier on lower levels, harder on higher)
	int effectiveChance = 1600 - levelNow * 120; // Base chance minus level scaling
	if (effectiveChance < 60) effectiveChance = 60; // Minimum chance threshold

	// Loop through all enemies
	for (int er = 0; er < ENEMY_ROWS; ++er) {
		for (int ec = 0; ec < ENEMY_COLS; ++ec) {
			SpriteEntity& E = enemies[er][ec]; // Get reference to enemy
			if (!E.active) continue; // Skip if enemy inactive

			int r = randInt(0, effectiveChance); // Random roll for shooting
			if (r == 0) { // If rolled 0, shoot!
				int ib = findFreeEnemyBulletIndex(); // Find free bullet slot
				if (ib >= 0) { // If slot found
					SpriteEntity& EB = eBulletAtIndex(ib); // Get reference to bullet
					EB.active = true; // Activate bullet

					// Get enemy bounds to spawn bullet from center-bottom
					FloatRect ebounds = getSafeBounds(E.sprite, 48.0f, 48.0f);
					float bx = ebounds.left + ebounds.width * 0.5f;  // Center X
					float by = ebounds.top + ebounds.height;  // Bottom Y
					EB.sprite.setPosition(bx, by); // Set bullet position

					EB.vx = 0.0f; // No horizontal movement
					// Bullet speed increases with level
					EB.vy = ENEMY_BULLET_SPEED + levelNow * 12.0f;
				}
			}
		}
	}
}

// ==================================================
// UI HELPERS - Text creation and rendering utilities
// ==================================================

// Create and configure a text object
void makeText(Text& t, const Font& font, const string& s, unsigned int size, float x, float y) {
	t.setFont(font); // Set font
	t.setString(s); // Set text content
	t.setCharacterSize(size); // Set font size
	t.setFillColor(Color::White); // Set text color to white
	t.setPosition(x, y); // Set position on screen

	// FOR BETTER READABILITY:
	t.setOutlineColor(Color::Black);
	t.setOutlineThickness(2.0f);
}

// Draw an entity with fallback rendering (colored shapes instead of textures)
void drawEntityFallback(RenderWindow& win, const SpriteEntity& ent, bool isPlayer = false, bool isEnemy = false) {
	if (!ent.active) return; // Don't draw if inactive

	// Create fallback rectangle shape
	RectangleShape rect;
	rect.setSize(Vector2f(36.0f, 24.0f)); // Set size
	rect.setOrigin(rect.getSize().x / 2.0f, rect.getSize().y / 2.0f); // Center origin
	rect.setPosition(ent.sprite.getPosition()); // Set position from entity

	// Color based on entity type
	if (isPlayer) rect.setFillColor(Color::Green);      // Player is green
	else if (isEnemy) rect.setFillColor(Color::Red);    // Enemy is red
	else rect.setFillColor(Color::Yellow);              // Default is yellow

	win.draw(rect); // Draw the rectangle
}

// ==========================================
// INITIALIZATION - Set up graphics and audio
// ==========================================

// Initialize all graphics and audio resources
void initGraphicsAndAudio() {
	// Try to load font (try assets folder first, then Windows fonts folder)
	if (!gFont.loadFromFile("assets/fonts/arial.ttf")) {
		gFont.loadFromFile("C:\\Windows\\Fonts\\arial.ttf");
	}
	//Enemy UFO
	if (enemyTexture.loadFromFile("assets/images/UFO.png")) {
		haveEnemyTexture = true;
	}

	// Try to load player texture:  Fighter Jet
	if (playerTexture.loadFromFile("assets/images/fighting-jet.png")) {
		playerSprite.setTexture(playerTexture);
		havePlayerTexture = true;
		// CALCULATE SCALE TO MATCH TRIANGLE SIZE
		float scale = 0.035f; 
		playerSprite.setScale(scale, scale);

		// Center the origin (same as triangle center)
		FloatRect bounds = playerSprite.getLocalBounds();
		playerSprite.setOrigin(bounds.width / 2, bounds.height / 2);
	}

	//TRY TO LOAD BACKGROND IMAGE
	if (bgTexture.loadFromFile("assets/images/background.png")) {
		bgSprite.setTexture(bgTexture);
		haveBackground = true;

		// SCALE BACKGROUND TO FIT WINDOW - add these 2 lines:
		float scaleX = (float)WINDOW_W / bgTexture.getSize().x;
		float scaleY = (float)WINDOW_H / bgTexture.getSize().y;
		bgSprite.setScale(scaleX, scaleY);
	}

	// Try to load sound effects
	if (bufShoot.loadFromFile(SOUND_SHOOT)) {
		sndShoot.setBuffer(bufShoot);
		haveSoundShoot = true;
	}
	if (bufExplode.loadFromFile(SOUND_EXPLODE)) {
		sndExplode.setBuffer(bufExplode);
		haveSoundExplode = true;
	}
	if (bufPowerup.loadFromFile(SOUND_POWERUP)) {
		sndPowerup.setBuffer(bufPowerup);
		haveSoundPowerup = true;
	}
	if (bufGameover.loadFromFile(SOUND_GAMEOVER)) {
		sndGameover.setBuffer(bufGameover);
		haveSoundGameover = true;
	}

	// Initialize HUD text objects
	makeText(hudScore, gFont, "Score: 0", 22, 10.0f, 10.0f);
	makeText(hudLives, gFont, "Lives: 0", 22, 10.0f, 36.0f);
	makeText(hudLevel, gFont, "Level: 1", 22, 10.0f, 10.0f + 2 * 26.0f);
	makeText(textLarge, gFont, "", 48, WINDOW_W / 2 - 220.0f, WINDOW_H / 2 - 80.0f);
	makeText(textSmall, gFont, "", 20, WINDOW_W / 2 - 200.0f, WINDOW_H / 2 + 20.0f);
}

// ===============================================
// GAME SETUP - Initialize game state for new game
// ===============================================

// Initialize game state for a new game
void initGame() {
	player.x = WINDOW_W / 2.0f;// Center player horizontally
	player.y = WINDOW_H - 90.0f;// Place player near bottom
	player.lives = 3;// Start with 3 lives
	player.shieldActive = false;// No shield at start
	player.shootTimer = 0.0f;// Reset shoot timer
	score = 0;// Reset score
	levelNow = 1;// Start at level 1
	levelTimer = 0.0f;// Reset level timer
	clearEntities();// Clear all entities
	spawnEnemiesForLevel(levelNow);// Spawn enemies for level 1
	loadHighScore();// Load high score from file
}

// ==================================
// GAME UPDATE - Main game logic loop
// ==================================

// Update game state during playing mode
void updatePlaying(float dt) {
	// Update level timer
	levelTimer += dt; // Add elapsed time to timer

	// PLAYER MOVEMENT
	float move = 0.0f; // Movement direction (-1 = left, 1 = right, 0 = none)
	// Check for left movement keys
	if (Keyboard::isKeyPressed(Keyboard::A) || Keyboard::isKeyPressed(Keyboard::Left)) {
		move -= 1.0f; // Move left
	}
	// Check for right movement keys
	if (Keyboard::isKeyPressed(Keyboard::D) || Keyboard::isKeyPressed(Keyboard::Right)) {
		move += 1.0f; // Move right
	}
	player.x += move * PLAYER_SPEED * dt; // Apply movement
	player.x = clampf(player.x, 16.0f, WINDOW_W - 16.0f); // Keep player on screen

	// PLAYER SHOOTING
	player.shootTimer += dt; // Increment shoot timer
	// Check if shoot key pressed and cooldown expired
	if ((Keyboard::isKeyPressed(Keyboard::Space) || Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W))
		&& player.shootTimer >= PLAYER_SHOOT_COOLDOWN) {
		int idx = findFreeBulletIndex(); // Find free bullet slot
		if (idx >= 0) { // If slot found
			SpriteEntity& B = bulletAtIndex(idx); // Get reference to bullet
			B.active = true;  // Activate bullet
			B.vx = 0.0f;  // No horizontal movement
			B.vy = -BULLET_SPEED;  // Move upward (negative Y)
			B.sprite.setPosition(player.x, player.y - 20.0f);  // Spawn at player position
			player.shootTimer = 0.0f;  // Reset shoot timer
			if (haveSoundShoot) sndShoot.play();  // Play shoot sound
		}
	}

	// MOVE PLAYER BULLETS
	for (int r = 0; r < BULLET_ROWS; ++r) {
		for (int c = 0; c < BULLET_COLS; ++c) {
			SpriteEntity& B = bullets[r][c]; // Get reference to bullet
			if (!B.active) continue; // Skip if inactive
			B.sprite.move(B.vx * dt, B.vy * dt); // Move bullet by velocity
			// Deactivate if off screen (top)
			if (B.sprite.getPosition().y < -12.0f) {
				B.active = false;
			}
		}
	}

	// MOVE ENEMIES
	for (int r = 0; r < ENEMY_ROWS; ++r) {
		for (int c = 0; c < ENEMY_COLS; ++c) {
			SpriteEntity& E = enemies[r][c]; // Get reference to enemy
			if (!E.active) continue; // Skip if inactive
			E.sprite.move(E.vx * dt, E.vy * dt); // Move enemy by velocity
			// Check if enemy reached bottom of screen
			if (E.sprite.getPosition().y > WINDOW_H + 40.0f) {
				E.active = false; // Deactivate enemy
				// Decrement alive counter
				enemiesAlive = enemiesAlive - 1;
				if (enemiesAlive < 0) enemiesAlive = 0;
				player.lives--; // Player loses a life
				// Check for game over
				if (player.lives <= 0) {
					gameState = GS_GAMEOVER;
					if (haveSoundGameover) sndGameover.play();
				}
			}
		}
	}
	// ENEMY SHOOTING
	enemyTryShoot(dt); // Enemies attempt to shoot

	// MOVE ENEMY BULLETS AND CHECK PLAYER COLLISION
	for (int r = 0; r < E_BULLET_ROWS; ++r) {
		for (int c = 0; c < E_BULLET_COLS; ++c) {
			SpriteEntity& EB = enemyBullets[r][c]; // Get reference to enemy bullet
			if (!EB.active) continue; // Skip if inactive
			EB.sprite.move(EB.vx * dt, EB.vy * dt); // Move bullet by velocity
			// Deactivate if off screen (bottom)
			if (EB.sprite.getPosition().y > WINDOW_H + 50.0f) {
				EB.active = false;
				continue;
			}
			// Check collision with player
			FloatRect ebb = getSafeBounds(EB.sprite, 8.0f, 8.0f); // Get bullet bounds
			Sprite ps; // Create temporary sprite for player
			ps.setPosition(player.x, player.y);
			FloatRect pr = getSafeBounds(ps, 40.0f, 40.0f); // Get player bounds
			if (ebb.intersects(pr)) { // If bullet hit player
				EB.active = false; // Destroy bullet
				if (player.shieldActive) { // If player has shield
					player.shieldActive = false; // Remove shield
					if (haveSoundPowerup) sndPowerup.play();
				}
				else { // No shield
					player.lives--; // Lose a life
					if (haveSoundExplode) sndExplode.play();
					// Check for game over
					if (player.lives <= 0) {
						gameState = GS_GAMEOVER;
						if (haveSoundGameover) sndGameover.play();
					}
				}
			}
		}
	}

	// MOVE POWERUPS
	for (int r = 0; r < PWR_ROWS; ++r) {
		for (int c = 0; c < PWR_COLS; ++c) {
			SpriteEntity& P = powerups[r][c]; // Get reference to powerup
			if (!P.active) continue; // Skip if inactive
			P.sprite.move(P.vx * dt, P.vy * dt); // Move powerup by velocity
			// Deactivate if off screen (bottom)
			if (P.sprite.getPosition().y > WINDOW_H + 50.0f) {
				P.active = false;
			}
		}
	}

	// HANDLE COLLISIONS
	handleBulletEnemyCollisions(); // Check bullet-enemy collisions
	handleEnemyPlayerCollisions(); // Check enemy-player collisions
	handlePowerupPlayerCollisions(); // Check powerup-player collisions

	// SPAWN POWERUPS
	spawnPowerupRandom(); // Randomly spawn powerups

	// UPDATE HUD TEXT
	char buf[64]; // Buffer for text formatting
	sprintf_s(buf, "Score: %d", score); // Format score text
	hudScore.setString(buf);                                           // Update score display
	sprintf_s(buf, "Lives: %d", player.lives); // Format lives text
	hudLives.setString(buf);                                           // Update lives display
	sprintf_s(buf, "Level: %d", levelNow); // Format level text
	hudLevel.setString(buf);                                           // Update level display

	// LEVEL PROGRESSION
	// Check if all enemies are dead
	bool anyEnemyActive = false; // Flag to track if any enemy is alive
	for (int r = 0; r < ENEMY_ROWS && !anyEnemyActive; ++r) {
		for (int c = 0; c < ENEMY_COLS; ++c) {
			if (enemies[r][c].active) { // If enemy is active
				anyEnemyActive = true;  // Set flag
				break;                  // Exit inner loop
			}
		}
	}

	// If all enemies dead, advance to next level
	if (!anyEnemyActive) {
		levelNow++; // Increase level
		if (levelNow > MAX_LEVEL) { // If beat all levels
			gameState = GS_VICTORY; // Victory!
			if (haveSoundGameover) sndGameover.play();
			// Update high score if needed
			if (score > highScore) {
				highScore = score;
				saveHighScore();
			}
		}
		else { // More levels to go
			spawnEnemiesForLevel(levelNow); // Spawn enemies for next level
			// Heal player (bonus for beating level)
			player.lives = player.lives + 1;
			if (player.lives > 5) player.lives = 5; // Cap at 5 lives
		}
	}

	// CHECK FOR GAME OVER
	if (player.lives <= 0 && gameState != GS_GAMEOVER) {
		gameState = GS_GAMEOVER; // Set game over state
		if (haveSoundGameover) sndGameover.play();
		// Update high score if needed
		if (score > highScore) {
			highScore = score;
			saveHighScore();
		}
	}
}
// ==================================
// RENDERING - Draw all game entities
// ==================================
// Draw game frame (all entities and sprites)
void drawFrame(RenderWindow& win) {
	// Draw background (solid dark color)
	 // DRAW BACKGROUND (replace the Solid Dark Color with this)
	if (haveBackground) {
		win.draw(bgSprite);
	}
	else {
		win.clear(Color(12, 12, 20)); // Original background color
	}
	// DRAW ENEMIES
	for (int r = 0; r < ENEMY_ROWS; ++r) {
		for (int c = 0; c < ENEMY_COLS; ++c) {
			SpriteEntity& E = enemies[r][c];
			if (!E.active) continue;

			if (haveEnemyTexture) {
				// Draw UFO sprite
				Sprite ufo;
				ufo.setTexture(enemyTexture);
				ufo.setPosition(E.sprite.getPosition());

				// Scale UFO
				float scale = 0.035f; // Adjust this as needed
				ufo.setScale(scale, scale);

				// Center the UFO
				FloatRect bounds = ufo.getLocalBounds();
				ufo.setOrigin(bounds.width / 2, bounds.height / 2);

				win.draw(ufo);
			}
			else {
				// Fallback: red rectangle
				RectangleShape rect;
				rect.setSize(Vector2f(36.0f, 24.0f));
				rect.setOrigin(18.0f, 12.0f);
				rect.setPosition(E.sprite.getPosition());
				rect.setFillColor(Color::Red);
				win.draw(rect);
			}
		}
	}

	// DRAW PLAYER BULLETS
	for (int r = 0; r < BULLET_ROWS; ++r) {
		for (int c = 0; c < BULLET_COLS; ++c) {
			SpriteEntity& B = bullets[r][c]; // Get reference to bullet
			if (!B.active) continue; // Skip if inactive
			// Draw bullet as yellow circle
			CircleShape sh(4.0f); // Create circle with radius 4
			sh.setOrigin(4.0f, 4.0f); // Center origin
			sh.setPosition(B.sprite.getPosition()); // Set position
			sh.setFillColor(Color::Yellow); // Yellow for player bullets
			win.draw(sh); // Draw circle
		}
	}

	// DRAW ENEMY BULLETS
	for (int r = 0; r < E_BULLET_ROWS; ++r) {
		for (int c = 0; c < E_BULLET_COLS; ++c) {
			SpriteEntity& EB = enemyBullets[r][c]; // Get reference to enemy bullet
			if (!EB.active) continue; // Skip if inactive
			// Draw enemy bullet as reddish circle
			CircleShape sh(5.0f); // Create circle with radius 5
			sh.setOrigin(5.0f, 5.0f); // Center origin
			sh.setPosition(EB.sprite.getPosition()); // Set position
			sh.setFillColor(Color(255, 120, 120)); // Light red for enemy bullets
			win.draw(sh); // Draw circle
		}
	}

	// DRAW POWERUPS
	for (int r = 0; r < PWR_ROWS; ++r) {
		for (int c = 0; c < PWR_COLS; ++c) {
			SpriteEntity& P = powerups[r][c]; // Get reference to powerup
			if (!P.active) continue; // Skip if inactive
			// Draw powerup as cyan circle
			CircleShape sh(14.0f); // Create circle with radius 14
			sh.setOrigin(14.0f, 14.0f); // Center origin
			sh.setPosition(P.sprite.getPosition()); // Set position
			sh.setFillColor(Color::Cyan); // Cyan for powerups
			win.draw(sh); // Draw circle
		}
	}

	// DRAW PLAYER
	// Draw player as Fighter Jet
	if (havePlayerTexture) {
		playerSprite.setPosition(player.x, player.y);
		win.draw(playerSprite);
	}
	else {
		// Fallback: keep original triangle code
		ConvexShape ship;
		ship.setPointCount(3);
		ship.setPoint(0, Vector2f(player.x, player.y - 18.0f));
		ship.setPoint(1, Vector2f(player.x - 12.0f, player.y + 12.0f));
		ship.setPoint(2, Vector2f(player.x + 12.0f, player.y + 12.0f));
		ship.setFillColor(Color::Green);
		win.draw(ship);
	}

	// Draw shield if active
	if (player.shieldActive) {
		CircleShape cir(40.0f);  // Create circle with radius 40
		cir.setOrigin(40.0f, 40.0f);  // Center origin
		cir.setPosition(player.x, player.y);  // Position at player
		cir.setOutlineThickness(3.0f);  // Set outline thickness
		cir.setFillColor(Color(0, 0, 0, 0));  // Transparent fill
		cir.setOutlineColor(Color(80, 200, 255, 140));  // Light blue outline
		win.draw(cir);  // Draw circle
	}

	// DRAW HUD
	win.draw(hudScore); // Draw score text
	win.draw(hudLives); // Draw lives text
	win.draw(hudLevel); // Draw level text
}
// =========================================
// MAIN FUNCTION - Entry point and game loop
// =========================================
int main() {
	srand((unsigned int)time(nullptr)); // Seed random number generator
	// Create game window
	RenderWindow window(VideoMode(WINDOW_W, WINDOW_H), "Minimalist Space Shooter - 2D Arrays");
	window.setFramerateLimit(60); // Limit to 60 FPS

	initGraphicsAndAudio(); // Initialize graphics and audio
	initGame(); // Initialize game state

	Clock clock; // Clock for delta time calculation

	// MAIN GAME LOOP
	while (window.isOpen()) {
		float dt = clock.restart().asSeconds(); // Get elapsed time since last frame

		// EVENT HANDLING
		Event ev; // Event object
		while (window.pollEvent(ev)) { // Poll all events
			if (ev.type == Event::Closed) { // Window close button clicked
				window.close(); // Close window
			}
			if (ev.type == Event::KeyPressed) { // Key pressed event
				// MENU STATE
				if (gameState == GS_MENU) {
					if (ev.key.code == Keyboard::Enter) { // Enter key
						initGame(); // Start new game
						gameState = GS_PLAYING; // Switch to playing state
					}
					else if (ev.key.code == Keyboard::L) {  // L key (load)
						if (loadGame()) {   // Try to load saved game
							spawnEnemiesForLevel(levelNow);  // Spawn enemies for loaded level
							gameState = GS_PLAYING;  // Switch to playing state
						}
					}
					else if (ev.key.code == Keyboard::I) {  // I key (instructions)
						gameState = GS_INSTRUCTIONS;  // Switch to instructions state
					}
					else if (ev.key.code == Keyboard::Escape) {  // Escape key
						window.close();  // Quit game
					}
				}
				// INSTRUCTIONS STATE
				else if (gameState == GS_INSTRUCTIONS) {
					if (ev.key.code == Keyboard::Escape) {  // Escape key
						gameState = GS_MENU;  // Return to menu
					}
				}
				// PLAYING STATE
				else if (gameState == GS_PLAYING) {
					if (ev.key.code == Keyboard::P) {  // P key (pause)
						gameState = GS_PAUSED;  // Switch to paused state
					}
					else if (ev.key.code == Keyboard::S) {  // S key (save)
						saveGame();  // Save current game
					}
					else if (ev.key.code == Keyboard::L) {  // L key (load)
						if (loadGame()) {  // Try to load saved game
							spawnEnemiesForLevel(levelNow);  // Spawn enemies
						}
					}
				}
				// PAUSED STATE
				else if (gameState == GS_PAUSED) {
					if (ev.key.code == Keyboard::P) {  // P key (unpause)
						gameState = GS_PLAYING;  // Resume playing
					}
					if (ev.key.code == Keyboard::Escape) {  // Escape key
						gameState = GS_MENU;  // Return to menu
					}
				}
				// GAME OVER OR VICTORY STATE
				else if (gameState == GS_GAMEOVER || gameState == GS_VICTORY) {
					if (ev.key.code == Keyboard::Enter) {  // Enter key
						gameState = GS_MENU;  // Return to menu
					}
				}
			}
		}

		// UPDATE GAME LOGIC (only if playing)
		if (gameState == GS_PLAYING) {
			updatePlaying(dt); // Update game state
		}

		// RENDERING
		window.clear(Color(12, 12, 20));  // Clear window with dark blue color

		// MENU SCREEN
		if (gameState == GS_MENU) {
			string title = "Space Shooter"; // Title text
			textLarge.setString(title); // Set title
			textSmall.setString("Enter: Start    L: Load    I: Instruction    Esc: Quit");
			// Center title text
			textLarge.setPosition(WINDOW_W / 2 - textLarge.getGlobalBounds().width / 2, WINDOW_H / 2 - 80.0f);
			// Center instructions text
			textSmall.setPosition(WINDOW_W / 2 - textSmall.getGlobalBounds().width / 2, WINDOW_H / 2 + 10.0f);
			window.draw(textLarge); // Draw title
			window.draw(textSmall); // Draw instructions

			// Draw high score
			char hsbuf[64];
			sprintf_s(hsbuf, "High Score: %d", highScore); // Format high score text
			Text t(hsbuf, gFont, 20); // Create text object
			t.setFillColor(Color::White); // White color
			t.setPosition(WINDOW_W / 2 - 80.0f, WINDOW_H / 2 + 60.0f); // Position
			window.draw(t); // Draw high score
		}
		// INSTRUCTIONS SCREEN
		else if (gameState == GS_INSTRUCTIONS) {
			textLarge.setString("Instructions"); // Set title
			// Center title
			textLarge.setPosition(WINDOW_W / 2 - textLarge.getGlobalBounds().width / 2, 120.0f);
			window.draw(textLarge); // Draw title

			// Create instructions text
			Text lines;
			lines.setFont(gFont);
			lines.setCharacterSize(20);
			lines.setFillColor(Color::White);
			lines.setPosition(160.0f, 220.0f);
			lines.setString(
				"Move: A/D or Left/Right\n"
				"Shoot: Space or Up\n"
				"Pause: P\n"
				"Save: S    Load: L\n"
				"Collect shield to absorb one hit\n"
				"Clear each wave or wait the level timer to advance\n\n"
				"Press Esc to return to menu"
			);
			window.draw(lines); // Draw instructions
		}
		// PLAYING SCREEN
		else if (gameState == GS_PLAYING) {
			drawFrame(window); // Draw game entities
		}
		// PAUSED SCREEN
		else if (gameState == GS_PAUSED) {
			drawFrame(window); // Draw game entities (frozen)
			// Draw pause text
			Text p("Paused - P to resume  Esc to quit to menu", gFont, 24);
			p.setFillColor(Color::White);
			// Center pause text
			p.setPosition(WINDOW_W / 2 - p.getGlobalBounds().width / 2, WINDOW_H / 2 - 20.0f);
			window.draw(p); // Draw pause text
		}
		// GAME OVER SCREEN
		else if (gameState == GS_GAMEOVER) {
			textLarge.setString("Game Over"); // Set title
			// Center title
			textLarge.setPosition(WINDOW_W / 2 - textLarge.getGlobalBounds().width / 2, WINDOW_H / 2 - 80.0f);
			window.draw(textLarge); // Draw title

			// Draw score and high score
			char buf2[128];
			sprintf_s(buf2, "Score: %d    High Score: %d", score, highScore);
			Text t2(buf2, gFont, 22);
			t2.setFillColor(Color::White);
			// Center score text
			t2.setPosition(WINDOW_W / 2 - t2.getGlobalBounds().width / 2, WINDOW_H / 2 + 10.0f);
			window.draw(t2); // Draw score

			// Draw return to menu prompt
			Text t3("Press Enter to return to Menu", gFont, 18);
			t3.setFillColor(Color::White);
			// Center prompt
			t3.setPosition(WINDOW_W / 2 - t3.getGlobalBounds().width / 2, WINDOW_H / 2 + 60.0f);
			window.draw(t3); // Draw prompt
		}
		// VICTORY SCREEN
		else if (gameState == GS_VICTORY) {
			textLarge.setString("You Won the Game!"); // Set title
			// Center title
			textLarge.setPosition(WINDOW_W / 2 - textLarge.getGlobalBounds().width / 2, WINDOW_H / 2 - 80.0f);
			window.draw(textLarge); // Draw title

			// Draw final score and high score
			char buf2[128];
			sprintf_s(buf2, "Final Score: %d    High Score: %d", score, highScore);
			Text t2(buf2, gFont, 22);
			t2.setFillColor(Color::White);
			// Center score text
			t2.setPosition(WINDOW_W / 2 - t2.getGlobalBounds().width / 2, WINDOW_H / 2 + 10.0f);
			window.draw(t2); // Draw score

			// Draw return to menu prompt
			Text t3("Press Enter to return to Menu", gFont, 18);
			t3.setFillColor(Color::White);
			// Center prompt
			t3.setPosition(WINDOW_W / 2 - t3.getGlobalBounds().width / 2, WINDOW_H / 2 + 60.0f);
			window.draw(t3); // Draw prompt
		}

		window.display(); // Display everything drawn this frame
	}

	saveHighScore(); // Save high score before exiting
	return 0;        // Exit program
}