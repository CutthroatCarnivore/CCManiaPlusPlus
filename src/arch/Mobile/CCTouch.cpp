#include "CCTouch.h"

#include <GL/glew.h>

#include <atomic>
#include <cmath>
#include <initializer_list>

namespace {
std::atomic<bool> g_bGameplay{false}, g_bSeen{false};
std::atomic<bool> g_bHeld[CCTouch::NUM_BUTTONS];

const float kPadTop = 0.52f;  // gameplay columns start here
const float kEdge = 0.16f;

void Quad(float l, float t, float r, float b, float a, float v) {
  glColor4f(v, v, v, a);
  glBegin(GL_TRIANGLES);
  glVertex2f(l, t); glVertex2f(r, t); glVertex2f(r, b);
  glVertex2f(l, t); glVertex2f(r, b); glVertex2f(l, b);
  glEnd();
}

// An arrow around (cx, cy); dir is a CCTouch::Button LEFT..RIGHT.
void Arrow(float cx, float cy, float s, int dir, float r, float g, float b, float a) {
  static const float p[9][2] = {{0, -1}, {-1, 0}, {1, 0}, {-.4f, 0}, {.4f, 0},
                                {.4f, .9f}, {-.4f, 0}, {.4f, .9f}, {-.4f, .9f}};
  glColor4f(r, g, b, a);
  glBegin(GL_TRIANGLES);
  for (const auto& q : p) {
    float x = q[0], y = q[1], t;
    switch (dir) {
      case CCTouch::DOWN: y = -y; break;
      case CCTouch::LEFT: t = x; x = y; y = t; break;
      case CCTouch::RIGHT: t = x; x = -y; y = t; break;
      default: break;
    }
    glVertex2f(cx + x * s, cy + y * s);
  }
  glEnd();
}
}  // namespace

namespace CCTouch {

void SetGameplay(bool b) { g_bGameplay = b; }
bool IsGameplay() { return g_bGameplay; }
void SetTouchSeen() { g_bSeen = true; }
void SetHeld(Button b, bool bHeld) {
  if (b != NONE) g_bHeld[b] = bHeld;
}

Button HitTest(float x, float y) {
  if (x < 0.10f && y < 0.16f) return BACK;
  if (g_bGameplay) {
    if (y < kPadTop) return NONE;
    const int c = static_cast<int>(x * 4);
    return static_cast<Button>(c < 0 ? 0 : c > 3 ? 3 : c);
  }
  if (x < kEdge) return LEFT;
  if (x > 1 - kEdge) return RIGHT;
  if (y < kEdge) return UP;
  if (y > 1 - kEdge) return DOWN;
  return START;
}

void Draw(int w, int h) {
  if (!g_bSeen || w <= 0 || h <= 0) return;
  GLint prog = 0;
  glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
  glUseProgram(0);
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
  GLint vbo = 0, ebo = 0;
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vbo);
  glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &ebo);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  for (int i = 3; i >= 0; --i) {
    glActiveTexture(GL_TEXTURE0 + i);
    glDisable(GL_TEXTURE_2D);
  }
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_LIGHTING);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_SCISSOR_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glViewport(0, 0, w, h);
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, w, h, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  const float W = static_cast<float>(w), H = static_cast<float>(h);
  // His noteskin's column colors.
  static const float c[4][3] = {
      {.78f, .2f, .95f}, {.15f, .8f, .95f}, {.95f, .2f, .2f}, {1.f, .55f, .1f}};
  if (g_bGameplay) {
    for (int i = 0; i < 4; ++i) {
      const bool on = g_bHeld[i];
      const float l = W * i / 4, r = W * (i + 1) / 4;
      if (on) Quad(l, H * kPadTop, r, H, .16f, 1);
      Arrow((l + r) / 2, H * .82f, H * .10f, i, c[i][0], c[i][1], c[i][2],
            on ? .85f : .38f);
    }
  } else {
    const float s = H * .045f;
    const float at[4][2] = {{W * kEdge / 2, H / 2}, {W / 2, H * (1 - kEdge / 2)},
                            {W / 2, H * kEdge / 2}, {W * (1 - kEdge / 2), H / 2}};
    for (int i = 0; i < 4; ++i)
      Arrow(at[i][0], at[i][1], s, i, 1, 1, 1, g_bHeld[i] ? .85f : .30f);
  }
  // Back: an X in the corner.
  {
    const float cx = W * .035f, cy = H * .06f, s = H * .022f, t = s * .35f;
    glColor4f(1, 1, 1, g_bHeld[BACK] ? .9f : .4f);
    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 2; ++k) {
      const float f = k ? -1.f : 1.f;
      const float q[4][2] = {{cx - s - t, cy - f * (s - t)}, {cx - s + t, cy - f * (s + t)},
                             {cx + s + t, cy + f * (s - t)}, {cx + s - t, cy + f * (s + t)}};
      for (int i : {0, 1, 2, 0, 2, 3}) glVertex2f(q[i][0], q[i][1]);
    }
    glEnd();
  }

  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glPopClientAttrib();
  glPopAttrib();
  glColor4f(1, 1, 1, 1);
  glUseProgram(prog);
}

}  // namespace CCTouch
