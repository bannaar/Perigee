// Minimal SDL2 + OpenGL declarations (ABI-stable subset).
// Lets the client build on machines without SDL2/GL dev headers installed
// (e.g. a stock EliteBook). If system headers are available, define
// PERIGEE_SYSTEM_HEADERS and include <SDL2/SDL.h> / <GL/gl.h> instead.
#pragma once

#include <cstdint>

#ifdef PERIGEE_SYSTEM_HEADERS
#include <SDL2/SDL.h>
#include <GL/gl.h>
#else

extern "C" {

// ---- SDL2 subset ----
struct SDL_Window;
struct SDL_GLContextState;
using SDL_GLContext = SDL_GLContextState*;

constexpr std::uint32_t SDL_INIT_AUDIO = 0x00000010u;
constexpr std::uint32_t SDL_INIT_VIDEO = 0x00000020u;
constexpr std::uint32_t SDL_WINDOW_OPENGL = 0x00000002u;
constexpr std::uint32_t SDL_WINDOW_RESIZABLE = 0x00000020u;
constexpr int SDL_WINDOWPOS_CENTERED = 0x2FFF0000;
constexpr std::uint32_t SDL_QUIT_EVENT = 0x100;
constexpr std::uint32_t SDL_KEYDOWN_EVENT = 0x300;
constexpr std::uint32_t SDL_KEYUP_EVENT = 0x301;
constexpr std::uint32_t SDL_TEXTINPUT_EVENT = 0x303;
constexpr std::uint32_t SDL_MOUSEBUTTONDOWN_EVENT = 0x401;
constexpr std::uint32_t SDL_MOUSEBUTTONUP_EVENT = 0x402;
constexpr std::uint32_t SDL_MOUSEMOTION_EVENT = 0x400;
constexpr std::uint32_t SDL_MOUSEWHEEL_EVENT = 0x403;

enum SDL_GLattr {
    SDL_GL_RED_SIZE = 0, SDL_GL_GREEN_SIZE = 1, SDL_GL_BLUE_SIZE = 2,
    SDL_GL_ALPHA_SIZE = 3, SDL_GL_DOUBLEBUFFER = 5, SDL_GL_DEPTH_SIZE = 6,
};

union SDL_Event {
    std::uint32_t type;
    std::uint8_t padding[56];
    struct {
        std::uint32_t type; std::uint32_t timestamp; std::uint32_t windowID;
        std::uint8_t state; std::uint8_t repeat; std::uint8_t pad[2];
        std::int32_t scancode; std::int32_t sym; std::uint16_t mod;
    } key;
    struct {
        std::uint32_t type; std::uint32_t timestamp; std::uint32_t windowID;
        std::uint32_t which; std::uint8_t button; std::uint8_t state;
        std::uint8_t clicks; std::uint8_t pad;
        std::int32_t x; std::int32_t y;
    } button;
    struct {
        std::uint32_t type; std::uint32_t timestamp; std::uint32_t windowID;
        std::uint32_t which; std::uint32_t state;
        std::int32_t x; std::int32_t y; std::int32_t xrel; std::int32_t yrel;
    } motion;
    struct {
        std::uint32_t type; std::uint32_t timestamp; std::uint32_t windowID;
        std::uint32_t which; std::int32_t x; std::int32_t y;
    } wheel;
    struct {
        std::uint32_t type; std::uint32_t timestamp; std::uint32_t windowID;
        char text[32];
    } text;
};

// SDL scancodes used by the client
constexpr int SC_ESCAPE = 41, SC_SPACE = 44, SC_TAB = 43;
constexpr int SC_A = 4, SC_D = 7, SC_E = 8, SC_F = 9, SC_J = 13, SC_L = 15, SC_M = 16, SC_N = 17, SC_O = 18, SC_P = 19, SC_Q = 20,
              SC_B = 5, SC_C = 6, SC_G = 10, SC_H = 11, SC_I = 12, SC_K = 14, SC_R = 21, SC_S = 22, SC_U = 24, SC_T = 23, SC_V = 25, SC_Y = 28, SC_Z = 29, SC_W = 26, SC_X = 27;
constexpr int SC_F1 = 58, SC_F11 = 68;
constexpr int SC_RIGHT = 79, SC_LEFT = 80, SC_DOWN = 81, SC_UP = 82;
constexpr int SC_HOME = 74, SC_PAGEUP = 75, SC_END = 77, SC_PAGEDOWN = 78;
constexpr int SC_GRAVE = 53;  // ` toggles advanced details in panels

int SDL_Init(std::uint32_t flags);
int SDL_InitSubSystem(std::uint32_t flags);
void SDL_Quit();
// SDL audio subset (procedural synth in audio.h; no SDL_mixer).
struct SDL_AudioSpec {
    int freq;
    std::uint16_t format;
    std::uint8_t channels;
    std::uint8_t silence;
    std::uint16_t samples;
    std::uint16_t padding;
    std::uint32_t size;
    void (*callback)(void* userdata, std::uint8_t* stream, int len);
    void* userdata;
};
using SDL_AudioDeviceID = std::uint32_t;
SDL_AudioDeviceID SDL_OpenAudioDevice(const char* device, int iscapture,
                                      const SDL_AudioSpec* desired,
                                      SDL_AudioSpec* obtained,
                                      int allowed_changes);
void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
void SDL_CloseAudioDevice(SDL_AudioDeviceID dev);
SDL_Window* SDL_CreateWindow(const char* title, int x, int y, int w, int h, std::uint32_t flags);
void SDL_DestroyWindow(SDL_Window* window);
SDL_GLContext SDL_GL_CreateContext(SDL_Window* window);
int SDL_GL_SetAttribute(SDL_GLattr attr, int value);
void SDL_GL_SwapWindow(SDL_Window* window);
int SDL_PollEvent(SDL_Event* event);
void SDL_StartTextInput();
void SDL_StopTextInput();
std::uint32_t SDL_GetTicks();
void SDL_Delay(std::uint32_t ms);
const char* SDL_GetError();
void SDL_GetWindowSize(SDL_Window* window, int* w, int* h);
void SDL_SetWindowMinimumSize(SDL_Window* window, int min_w, int min_h);
int SDL_SetWindowFullscreen(SDL_Window* window, std::uint32_t flags);
constexpr std::uint32_t SDL_WINDOW_FULLSCREEN_DESKTOP = 0x00001001u;

// ---- OpenGL 1.x/2.x subset (HD 3000-safe) ----
using GLenum = unsigned int;
using GLbitfield = unsigned int;
using GLfloat = float;
using GLdouble = double;
using GLint = int;
using GLsizei = int;

constexpr GLenum GL_TRIANGLES = 0x0004, GL_QUADS = 0x0007, GL_LINES = 0x0001,
                 GL_LINE_LOOP = 0x0002, GL_POINTS = 0x0000, GL_LINE_STRIP = 0x0003;
constexpr GLbitfield GL_COLOR_BUFFER_BIT = 0x4000, GL_DEPTH_BUFFER_BIT = 0x0100;
constexpr GLenum GL_PROJECTION = 0x1701, GL_MODELVIEW = 0x1700;
constexpr GLenum GL_DEPTH_TEST = 0x0B71, GL_BLEND = 0x0BE2;
constexpr GLenum GL_CURRENT_COLOR = 0x0B00;
constexpr GLenum GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303, GL_ONE = 0x0001;
constexpr GLenum GL_RGB = 0x1907, GL_UNSIGNED_BYTE = 0x1401, GL_PACK_ALIGNMENT = 0x0D05;

void glClear(GLbitfield mask);
void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
void glMatrixMode(GLenum mode);
void glLoadIdentity();
void glFrustum(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f);
void glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f);
void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z);
void glScalef(GLfloat x, GLfloat y, GLfloat z);
void glPushMatrix();
void glMultMatrixd(const GLdouble* m);
void glPopMatrix();
void glBegin(GLenum mode);
void glEnd();
void glVertex3f(GLfloat x, GLfloat y, GLfloat z);
void glVertex2f(GLfloat x, GLfloat y);
void glColor3f(GLfloat r, GLfloat g, GLfloat b);
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glColor4fv(const GLfloat* v);
void glEnable(GLenum cap);
void glDisable(GLenum cap);
void glBlendFunc(GLenum sfactor, GLenum dfactor);
void glPointSize(GLfloat size);
void glLineWidth(GLfloat width);
void glGetFloatv(GLenum pname, GLfloat* params);
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void* pixels);
void glPixelStorei(GLenum pname, GLint param);
void glFinish();

}  // extern "C"
#endif
