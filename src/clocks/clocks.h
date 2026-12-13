/*
 * SmallOLED-PCMonitor - Clock Display Module
 *
 * All clock style implementations (Mario, Standard, Space, Pong, Pac-Man).
 */

#ifndef CLOCKS_H
#define CLOCKS_H

#include "../config/config.h"

// ========== Common Clock Helpers ==========

// Get time with timeout (defined in main.cpp)
bool getTimeWithTimeout(struct tm* timeinfo, unsigned long timeout_ms = 100);
// Single non-blocking read - use in render paths instead of a 0ms timeout.
bool peekLocalTime(struct tm* info);

// Animation detection for adaptive refresh rate
bool isAnimationActive();

// Helper to determine if colon should be displayed (blinking mode)
bool shouldShowColon();

// Convert 24-hour time to the configured display representation
void formatTimeForDisplay(int hour24, int minute, int& displayHour,
                          int& displayMin, bool& isPM);

// Sync the shared rendered clock state from real time
void syncDisplayedTime(const struct tm* timeinfo);

// Advance the shared rendered clock state by exactly one minute
void advanceDisplayedTimeOneMinute();

// Check whether the rendered clock state matches the supplied real time
bool displayedTimeMatches(const struct tm* timeinfo);

// Read or update individual rendered digits
uint8_t getDisplayedDigitValue(uint8_t digitIndex);
void updateDisplayedTimeDigit(uint8_t digitIndex, uint8_t newValue);

// Animated-clock time-override maintenance (clears stuck overrides)
void maintainTimeOverride(const struct tm* timeinfo, bool animationIdle);

// Reset every clock's animation state to a clean baseline (used on
// touch-button cycle, /save, and /api/import when clockStyle changes).
void resetClockAnimationState();

// settings.dateFormat applied to t; out needs 11 bytes
void formatDate(char* out, size_t len, const struct tm& t);

// Draw a compact AM/PM indicator when 12-hour mode is active
void drawMeridiemIndicator(int x, int y, bool isPM);

// Digit bounce animation shared by multiple clocks
void triggerDigitBounce(int digitIndex);
void updateDigitBounce();

// Calculate target digits for minute changes
void calculateTargetDigits(int current_hour, int current_min, bool current_is_pm);

// ========== Standard Clock ==========
void displayStandardClock();

// ========== Large Clock ==========
void displayLargeClock();

// ========== Mario Clock ==========
void displayClockWithMario();
void updateMarioAnimation(struct tm* timeinfo);
void drawMario(int x, int y, bool facingRight, int frame, bool jumping);

// ========== Space Invaders Clock ==========
void displayClockWithSpaceInvader();
void updateSpaceAnimation(struct tm* timeinfo);
void handleSpacePatrolState();
void handleSpaceSlidingState();
void handleSpaceShootingState();
void handleSpaceExplodingState();
void handleSpaceMovingNextState();
void handleSpaceReturningState();
bool allSpaceFragmentsInactive();

// ========== Pong Clock ==========
void displayClockWithPong();
void initPongAnimation();
void resetPongAnimation();
void updatePongAnimation(struct tm* timeinfo);
void drawPongBall();
void drawPongDigits();
void drawBreakoutPaddle();
void drawPongFragments();
void updatePongBall(int ballIndex);
void checkPongCollisions(int ballIndex);
void updateBreakoutPaddle();
void updatePongFragments();
void updateAssemblyFragments();
void updateDigitTransitions();
void updateDigitBouncePong();
void spawnPongBall(int ballIndex);
void triggerDigitTransition(int digitIndex, char oldChar, char newChar);

// ========== Pac-Man Clock ==========
void displayClockWithPacman();
void updatePacmanAnimation(struct tm* timeinfo);
void updatePacmanPatrol();
void updatePacmanEating();
void startEatingDigit(uint8_t digitIndex, uint8_t digitValue);
void finishEatingDigit();
void generatePellets();
void updatePellets();
void drawPellets();
void drawPacman(int x, int y, int direction, int mouthFrame);

// ========== Snake Clock ==========
void displayClockWithSnake();
void resetSnakeAnimation();

// ========== Tetris Clock ==========
void displayClockWithTetris();
void resetTetrisAnimation();
bool tetrisIsAnimating();

// ========== Asteroids Clock ==========
void displayClockWithAsteroids();
void resetAsteroidsAnimation();

// ========== TRON Clock ==========
void displayClockWithTron();
void resetTronAnimation();
bool tronIsAnimating();

// ========== Dino Runner Clock ==========
void displayClockWithDino();
void resetDinoAnimation();

// ========== Weather Clock ==========
void displayClockWithWeather();

// ========== Game of Life Clock ==========
void displayClockWithLife();
void resetLifeAnimation();
bool lifeIsAnimating();

// ========== Dragon Ball Clock ==========
void displayClockWithDragonBall();
void resetDragonBallAnimation();
bool dragonBallIsAnimating();
// Demo: play every act in turn (only = -1), one act (0..acts-1), or stop (-2).
// When it ends, clockStyle and the forced-clock flag go back to prevStyle/prevForce.
void dragonBallStartDemo(int only, int prevStyle = -1, bool prevForce = false);
int dragonBallDemoActs();

#endif // CLOCKS_H
