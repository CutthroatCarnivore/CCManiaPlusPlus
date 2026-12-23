#ifndef CC_TOUCH_H
#define CC_TOUCH_H

// CC fork: on-screen controls for phones and tablets.
// In a song: four full-height columns (Left Down Up Right) across the bottom of the
// screen, any number of fingers at once, sliding allowed. Everywhere else: hold the
// screen edges for the arrows, swipe in the middle, tap the middle for Start, and the
// top-left corner is Back.
namespace CCTouch {
enum Button { LEFT, DOWN, UP, RIGHT, START, BACK, NUM_BUTTONS, NONE = -1 };

void SetGameplay(bool bGameplay);
bool IsGameplay();
void SetTouchSeen();  // hides the controls until the screen is touched once
// Which button is under a point (0..1, 0..1).
Button HitTest(float x, float y);
void SetHeld(Button b, bool bHeld);  // for drawing only
void Draw(int iWidth, int iHeight);
}  // namespace CCTouch

#endif
