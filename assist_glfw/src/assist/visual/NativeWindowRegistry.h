#pragma once

// ABI-neutral window-lifetime interface for plugins which use a different
// Dear ImGui version (notably SofaImGui). Do not include MainWindow.h or
// GlfwBackend.h here: those can introduce ASSIST's ImGui headers.
struct GLFWwindow;

namespace assist::visual {

// External libraries keep ownership, rendering and GLFW callbacks.
GLFWwindow * firstManagedGLFWWindow();
void registerExternalGLFWWindow(GLFWwindow * window);
void unregisterExternalGLFWWindow(GLFWwindow * window);
void setManagedGLFWWindowParticipating(GLFWwindow * window, bool active);

} // namespace assist::visual
