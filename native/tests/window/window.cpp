#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "appdimens/window.h"

int follow(adg_window *screen, GLFWwindow *window) { return adg_window_follow_glfw(screen, window); }
