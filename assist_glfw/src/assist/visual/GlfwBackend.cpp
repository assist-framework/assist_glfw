#include <GL/glew.h>

#include <assist/visual/GlfwBackend.h>
#include <assist/visual/NativeWindowRegistry.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/core/helper/Scheduler.h>
#include <stdio.h>
#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <cstdint>
#include <unordered_set>
#include <GLFW/glfw3.h>
#include <assist/core/helper/Scheduler.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

// The GLFW backend is already compiled in this translation unit. Adapt its
// polling/warping calls at this boundary, without editing vendored ImGui.
// The cursor callback below uses the same mapping; GLFW itself stays native.
static void assist_imgui_get_cursor_pos(GLFWwindow*, double*, double*);
static void assist_imgui_set_cursor_pos(GLFWwindow*, double, double);
#define glfwGetCursorPos assist_imgui_get_cursor_pos
#define glfwSetCursorPos assist_imgui_set_cursor_pos
#include <imgui_impl_glfw.cpp>
#undef glfwSetCursorPos
#undef glfwGetCursorPos
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/window/ImguiWindow.h>

namespace assist::visual {

static std::unordered_map<MainWindow*, GlfwBackend::WindowContent> s_windows_content;
// A lookup is deliberately non-logging: ImGui may query during initialization.
static float applied_ui_scale(GLFWwindow* window) {
    for (const auto& entry : s_windows_content)
        if (entry.second.glfw == window) return entry.second.applied_ui_scale;
    return 1.0f;
}

} // namespace assist::visual

static void assist_imgui_get_cursor_pos(GLFWwindow* window, double* x, double* y) {
    glfwGetCursorPos(window, x, y);
    const float scale = assist::visual::applied_ui_scale(window);
    if (x) *x /= scale;
    if (y) *y /= scale;
}

static void assist_imgui_set_cursor_pos(GLFWwindow* window, double x, double y) {
    const float scale = assist::visual::applied_ui_scale(window);
    glfwSetCursorPos(window, x * scale, y * scale);
}

namespace assist::visual {

static std::unordered_set<GLFWwindow*> s_external_windows; // Non-owning
static CLOSE_POLICY s_close_policy = CLOSE_APP_ON_LAST_WINDOW_CLOSED;
static GLFWwindow* s_main_window = NULL; //hiddent window for opengl
static bool s_load_windows = true;
//static MainWindow* s_menu_window = NULL;

static MainWindow * mw_from_glfw(GLFWwindow * window) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->second.glfw == window) return it->first;
    }

    std::cerr << "Error cannot find main window from glfw" << std::endl;
    return NULL;
}

std::unordered_map<MainWindow*, GlfwBackend::WindowContent> & GlfwBackend::getAllWindows() {
    return s_windows_content;
}

GLFWwindow* GlfwBackend::getGLFWWindow(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    if (it == s_windows_content.cend()) return NULL;
    return it->second.glfw;
}

// Pick the monitor hosting the largest part of a window (GLFW returns nullptr
// from glfwGetWindowMonitor() for normal, non-fullscreen windows).
static GLFWmonitor* monitor_for_window(GLFWwindow* window) {
    if (GLFWmonitor* fullscreen = glfwGetWindowMonitor(window)) return fullscreen;

    int x = 0, y = 0, width = 0, height = 0;
    glfwGetWindowPos(window, &x, &y);
    glfwGetWindowSize(window, &width, &height);

    GLFWmonitor* best = nullptr;
    int largest_overlap = 0;
    int monitor_count = 0;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    for (int i = 0; monitors && i < monitor_count; ++i) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        if (!mode) continue;

        int mx = 0, my = 0;
        glfwGetMonitorPos(monitors[i], &mx, &my);
        const int overlap_width = std::max(0, std::min(x + width, mx + mode->width) - std::max(x, mx));
        const int overlap_height = std::max(0, std::min(y + height, my + mode->height) - std::max(y, my));
        const int overlap = overlap_width * overlap_height;
        if (overlap > largest_overlap) {
            largest_overlap = overlap;
            best = monitors[i];
        }
    }
    return best ? best : glfwGetPrimaryMonitor();
}

// All scheduler intervals are in milliseconds. Unknown monitor rates fall
// back to the manually requested period instead of inventing a refresh rate.
static double display_frame_interval_ms(GLFWwindow* window) {
    GLFWmonitor* monitor = monitor_for_window(window);
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    return mode && mode->refreshRate > 0 ? 1000.0 / mode->refreshRate : 0.0;
}

static void update_window_frame_interval(MainWindow* mw,
                                          const GlfwBackend::WindowContent& content) {
    auto* data = core::helper::Scheduler::getSchedulingData(mw);
    if (!data) return;

    // When VSync is enabled, schedule at the screen's refresh rate so excess
    // rendering callbacks are skipped before entering glfwSwapBuffers().
    // Without VSync, the user-selected manual frequency controls the cadence.
    const double refreshInterval = content.vsync
        ? display_frame_interval_ms(content.glfw) : 0.0;
    data->m_desiredEllapsedTime = refreshInterval > 0.0
        ? refreshInterval : std::max(0.0, content.requested_interval_ms);
}

void GlfwBackend::renderOnce(MainWindow* mw) {
    if (GLFWwindow* window = getGLFWWindow(mw)) update_window(window);
}

static bool write_bmp(const std::string& path, int width, int height,
                      const unsigned char* pixels, int channels) {
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    const unsigned row = static_cast<unsigned>((width * 3 + 3) & ~3);
    const unsigned image = row * height, size = 54 + image;
    unsigned char header[54] = {'B','M'};
    auto put = [&header](int offset, unsigned value) { for (int i = 0; i < 4; ++i) header[offset + i] = value >> (8 * i); };
    put(2, size); put(10, 54); put(14, 40); put(18, width); put(22, height); header[26] = 1; header[28] = 24; put(34, image);
    file.write(reinterpret_cast<const char*>(header), sizeof(header));
    std::vector<unsigned char> line(row, 0);
    for (int y = 0; y < height; ++y) {
        const auto* source = pixels + static_cast<size_t>(y) * width * channels;
        for (int x = 0; x < width; ++x) {
            line[x * 3] = source[x * channels + 2];
            line[x * 3 + 1] = source[x * channels + 1];
            line[x * 3 + 2] = source[x * channels];
        }
        file.write(reinterpret_cast<const char*>(line.data()), row);
    }
    return static_cast<bool>(file);
}

bool GlfwBackend::saveBMP(MainWindow* mw, const std::string& path,bool offline) {
    GLFWwindow* window = getGLFWWindow(mw);
    if (!window) return false;
    glfwMakeContextCurrent(window);
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) return false;
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    if (offline) {
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    } else {
        glReadBuffer(GL_FRONT);     // <-- important
        glFinish();                // utile pour le test

        glReadPixels(
            0, 0,
            width, height,
            GL_RGB,
            GL_UNSIGNED_BYTE,
            pixels.data()
            );
    }

    return write_bmp(path, width, height, pixels.data(), 3);
}

void GlfwBackend::setClosePolicy(CLOSE_POLICY p) {
    s_close_policy = p;
}

void GlfwBackend::setLoadWindows(bool b) {
    s_load_windows = b;
}

void GlfwBackend::registerExternalWindow(GLFWwindow * window) {
    if (!window) return;
    // A managed window is already counted via its WindowContent.
    for (const auto& [mw, content] : s_windows_content)
        if (content.glfw == window) return;
    s_external_windows.insert(window);
}

void GlfwBackend::unregisterExternalWindow(GLFWwindow * window) {
    if (!window) return;
    if (s_external_windows.erase(window) && s_close_policy == CLOSE_APP_ON_FIRST_WINDOW_CLOSED)
        core::helper::Scheduler::stop();
    // The regular GLFW scheduler checks CLOSE_APP_ON_LAST_WINDOW_CLOSED
    // after SofaGLFW finishes its callback and destroys its own window.
}

void GlfwBackend::setManagedWindowParticipating(GLFWwindow * window, bool active) {
    for (auto& [mw, content] : s_windows_content) {
        if (content.glfw == window) {
            content.participates_in_lifetime = active;
            return;
        }
    }
}

unsigned GlfwBackend::getNbActiveWindows() {
    unsigned count = static_cast<unsigned>(s_external_windows.size());
    for (const auto& [mw, content] : s_windows_content)
        if (content.participates_in_lifetime) ++count;
    return count;
}

unsigned GlfwBackend::getNbMainWindows() {
    return s_windows_content.size();
}

static bool initGlfw() {
    glfwSetErrorCallback([](int error, const char* description) {
        std::cerr << "GLFW ERROR " << error << ": "
                  << (description ? description : "")
                  << std::endl;
    });

#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
    // std::cout << "GLFW runtime: " << glfwGetVersionString() << std::endl;
    // std::cout << "GLFW X11 support: "
    //           << glfwPlatformSupported(GLFW_PLATFORM_X11) << std::endl;
    // std::cout << "GLFW Wayland support: "
    //           << glfwPlatformSupported(GLFW_PLATFORM_WAYLAND) << std::endl;

    // Assist historically relies on X11 semantics. GLFW 3.4 can otherwise
    // select Wayland automatically when both backends are available.
    if (glfwPlatformSupported(GLFW_PLATFORM_X11)) {
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    }
#endif

    if (!glfwInit()) {
        std::cerr << "Cannot glfwInit" << std::endl;
        return false;
    }

// #if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
//     std::cout << "GLFW selected platform: "
//               << glfwGetPlatform() << std::endl;
// #endif

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#ifdef GLFW_COCOA_RETINA_FRAMEBUFFER
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GL_TRUE);
#endif
#ifdef GLFW_COCOA_GRAPHICS_SWITCHING
    glfwWindowHint(GLFW_COCOA_GRAPHICS_SWITCHING, GL_TRUE);
#endif
#endif

    glfwWindowHint(GLFW_VISIBLE, false);

    s_main_window = glfwCreateWindow(800, 600, "main context", NULL, NULL);

    glfwWindowHint(GLFW_VISIBLE, true);

    if (!s_main_window) {
        std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(s_main_window);

    const GLenum glew_error = glewInit();
#if __linux__
    if (glew_error != GLEW_OK 
    && glew_error != GLEW_ERROR_NO_GLX_DISPLAY) { // Compatibility with Wayland system
#else
    if(glew_error) {
#endif
        std::cerr << "cannot init_glew: "
                  << reinterpret_cast<const char*>(glewGetErrorString(glew_error))
                  << std::endl;
        glfwDestroyWindow(s_main_window);
        s_main_window = NULL;
        glfwTerminate();
        return false;
    }

    glfwSwapInterval(0); // Disable vsync

    return true;
}

void GlfwBackend::handle_keys() {
    //Executing it asynchronously to avoid segfault :
    // Indeed this destructor is always called during the mainWindow callback, but after the callback, the iterator pointing to its Scheduler::SchedulingData
    // in the Scheduler s_callbacks unordered_map is still in used (update the timer). So removing it now (deleting its entry in the map) will cause a segfault
    // But it is safe to do it asynchronously because it is never accessed again before the asynchronous execution.

    std::vector<MainWindow*> toDelete_mw;
    for(auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->first->want_to_close()) {
            toDelete_mw.push_back(it->first);
            assist::core::helper::Scheduler::removeScheduler(it->first);
        }
    }

    if (toDelete_mw.size() && s_close_policy == CLOSE_APP_ON_FIRST_WINDOW_CLOSED) {
        toDelete_mw.clear();
        for(auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
            toDelete_mw.push_back(it->first);
        }
    }

    for (auto it=toDelete_mw.begin();it!=toDelete_mw.end();it++) {
        GLFWwindow* glfw = s_windows_content[*it].glfw;

        glfwMakeContextCurrent(glfw);

        s_windows_content.erase(*it);
        delete (*it); // now we can safely delete the pointer

        glfwDestroyWindow(glfw);
    }

    if (getNbActiveWindows() == 0 && s_close_policy == CLOSE_APP_ON_LAST_WINDOW_CLOSED) {
        assist::core::helper::Scheduler::stop();
    }


    glfwMakeContextCurrent(s_main_window);

    glfwPollEvents();

    for(auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        std::string full_name = it->second.name + " : " + core::helper::FileRepository::getScenePath();
        glfwSetWindowTitle(it->second.glfw,full_name.c_str());
        update_window_frame_interval(it->first, it->second);
        //        glfwSetWindowTitle(it->second.glfw,core::helper::FileRepository::getScenePath().c_str());
    }
}

WindowBackend * GlfwBackend::getBackend() {
    static GlfwBackend * s_backend = NULL;

    if (s_backend == NULL) {
        GlfwBackend* backend = new GlfwBackend();

        if (!initGlfw()) {
            std::cerr << "Cannot initialize glfw !" << std::endl;
            delete backend;
            return NULL;
        }

        s_backend = backend;
        assist::core::helper::Scheduler::addScheduler(
            s_backend,
            "glfw key",
            []() { handle_keys(); },
            30);
    }

    return s_backend;
}

void GlfwBackend::getMainWindows(std::vector<MainWindow *> &mw)  {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        mw.push_back(it->first);
    }
}

std::pair<int,int> GlfwBackend::getWindowPos(MainWindow * mw) {
    std::pair<int,int> res;
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwGetWindowPos(it->second.glfw, &res.first, &res.second);
    return res;
}

std::pair<int,int> GlfwBackend::getWindowSize(MainWindow * mw) {
    std::pair<int,int> res;
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwGetWindowSize(it->second.glfw, &res.first, &res.second);
    return res;
}

double GlfwBackend::getFrequency(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    // Preserve the manual period for editing and AST persistence while VSync
    // temporarily derives the effective scheduler period from the monitor.
    return it != s_windows_content.cend() ? it->second.requested_interval_ms : 0.0;
}

bool GlfwBackend::getVSync(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    return it != s_windows_content.end() && it->second.vsync;
}

double GlfwBackend::getDisplayRefreshRate(MainWindow * mw) {
    const auto it = s_windows_content.find(mw);
    if (it == s_windows_content.end()) return 0.0;
    const double refreshInterval = display_frame_interval_ms(it->second.glfw);
    return refreshInterval > 0.0 ? 1000.0 / refreshInterval : 0.0;
}

void GlfwBackend::setVSync(MainWindow * mw, bool enabled) {
    auto it = s_windows_content.find(mw);
    if (it == s_windows_content.end() || it->second.vsync == enabled) return;

    // GLFW's swap interval is set on the current GL context, so temporarily
    // select this window and restore the caller's context (possibly another
    // ImGui window) immediately afterwards.
    GLFWwindow* previous = glfwGetCurrentContext();
    glfwMakeContextCurrent(it->second.glfw);
    glfwSwapInterval(enabled ? 1 : 0);
    glfwMakeContextCurrent(previous);

    it->second.vsync = enabled;
    update_window_frame_interval(mw, it->second);
}

std::string GlfwBackend::getWindowName(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        return it->second.name;

    std::cerr << "Cannot find window name" << std::endl;
    return std::string("????");
}

void GlfwBackend::setWindowPos(MainWindow * mw, const std::pair<int, int> &pos) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwSetWindowPos(it->second.glfw, pos.first, pos.second);
}

void GlfwBackend::setWindowSize(MainWindow * mw,const std::pair<int, int> & size) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwSetWindowSize(it->second.glfw, size.first, size.second);
}

void GlfwBackend::setWindowName(MainWindow * mw, const std::string & name) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend()) {
        it->second.name = name;
    }
}

void GlfwBackend::setFrequency(MainWindow * mw, double f) {
    auto it = s_windows_content.find(mw);
    if (it == s_windows_content.end()) return;
    it->second.requested_interval_ms = f;
    update_window_frame_interval(mw, it->second);
}



// Do not switch coordinate systems in the middle of a mouse gesture.
// Reproject pending positions and the backend's leave/enter cache when
// switching at a frame boundary. Preserve ImGui's invalid-mouse sentinel.
static void apply_ui_scale(GLFWwindow* window, MainWindow* mw,
                           GlfwBackend::WindowContent& content) {
    auto& io = ImGui::GetIO();
    int width = 0, height = 0, fbWidth = 0, fbHeight = 0;
    glfwGetWindowSize(window, &width, &height);
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    if (width <= 0 || height <= 0 || fbWidth <= 0 || fbHeight <= 0)
        return;

    float dpiX = 1.0f, dpiY = 1.0f;
    glfwGetWindowContentScale(window, &dpiX, &dpiY);
    const float nativeFbScale = static_cast<float>(fbWidth) / width;
    // On Retina/Wayland the framebuffer can already be denser than GLFW's
    // window coordinate space; do not apply that monitor scale twice.
    const float desired = std::isfinite(dpiX) && dpiX > 0.0f
        ? std::clamp(mw->getUiScale() * dpiX / nativeFbScale, 0.25f, 8.0f)
        : mw->getUiScale();

    auto& context = *ImGui::GetCurrentContext();
    bool gesture = false;
    for (bool down : io.MouseDown) gesture |= down;
    for (const auto& event : context.InputEventsQueue)
        if (event.Type == ImGuiInputEventType_MouseButton && event.MouseButton.Down)
            gesture = true;

    const float previous = content.applied_ui_scale;
    if (!gesture && std::abs(desired - previous) > 0.001f) {
        const float ratio = previous / desired;
        const auto reproject = [ratio](ImVec2& pos) {
            if (ImGui::IsMousePosValid(&pos)) {
                pos.x *= ratio;
                pos.y *= ratio;
            }
        };
        reproject(io.MousePos);
        reproject(io.MousePosPrev);
        for (auto& pos : io.MouseClickedPos) reproject(pos);
        for (auto& distance : io.MouseDragMaxDistanceSqr) distance *= ratio * ratio;
        for (auto& event : context.InputEventsQueue) {
            if (event.Type != ImGuiInputEventType_MousePos) continue;
            ImVec2 pos(event.MousePos.PosX, event.MousePos.PosY);
            reproject(pos);
            event.MousePos.PosX = pos.x;
            event.MousePos.PosY = pos.y;
        }
        if (auto* backend = ImGui_ImplGlfw_GetBackendData(window))
            reproject(backend->LastValidMousePos);
        content.applied_ui_scale = desired;
    }
}

// Use native framebuffer dimensions (including fractional DPI) with a
// logical display size. The existing OpenGL renderer applies this projection
// to all draw vertices and scissor rectangles; no intermediate framebuffer.
static void set_logical_display(GLFWwindow* window, float scale) {
    int width = 0, height = 0, fbWidth = 0, fbHeight = 0;
    glfwGetWindowSize(window, &width, &height);
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    auto& io = ImGui::GetIO();
    if (width <= 0 || height <= 0 || fbWidth <= 0 || fbHeight <= 0) {
        io.DisplaySize = ImVec2(0, 0);
        return;
    }
    io.DisplaySize = ImVec2(width / scale, height / scale);
    io.DisplayFramebufferScale = ImVec2(fbWidth / io.DisplaySize.x,
                                        fbHeight / io.DisplaySize.y);
}

struct CaptureSize {
    int width = 0, height = 0;
    bool valid() const { return width > 0 && height > 0; }
    bool operator==(const CaptureSize& other) const {
        return width == other.width && height == other.height;
    }
};

static CaptureSize capture_size(const ImGuiIO& io, int outputWidth) {
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return {};
    const int nativeWidth = static_cast<int>(std::lround(io.DisplaySize.x * io.DisplayFramebufferScale.x));
    const int nativeHeight = static_cast<int>(std::lround(io.DisplaySize.y * io.DisplayFramebufferScale.y));
    if (nativeWidth <= 0 || nativeHeight <= 0) return {};
    if (outputWidth <= 0) return {nativeWidth, nativeHeight};
    const int width = std::clamp(outputWidth, 320, 8192);
    const double height = static_cast<double>(width) * nativeHeight / nativeWidth;
    if (height > 8192.0) throw std::runtime_error("Capture height exceeds 8192 pixels");
    return {width, std::max(1, static_cast<int>(std::lround(height)))};
}

// Reuse the already-built ImGui draw lists, at a new pixel density. This
// preserves layout and avoids calling model/UI callbacks twice per frame.
// The native window's framebuffer and GL state are restored on all exits.
class CaptureTarget {
public:
    CaptureTarget() {
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureBinding);
        glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer);
        glGetIntegerv(GL_PACK_ALIGNMENT, &packAlignment);
        glGetIntegerv(GL_PACK_ROW_LENGTH, &packRowLength);
        glGetIntegerv(GL_PACK_SKIP_ROWS, &packSkipRows);
        glGetIntegerv(GL_PACK_SKIP_PIXELS, &packSkipPixels);
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
        glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
        scissor = glIsEnabled(GL_SCISSOR_TEST);
    }
    ~CaptureTarget() {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFramebuffer);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, readFramebuffer);
        glBindTexture(GL_TEXTURE_2D, textureBinding);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, packBuffer);
        glPixelStorei(GL_PACK_ALIGNMENT, packAlignment);
        glPixelStorei(GL_PACK_ROW_LENGTH, packRowLength);
        glPixelStorei(GL_PACK_SKIP_ROWS, packSkipRows);
        glPixelStorei(GL_PACK_SKIP_PIXELS, packSkipPixels);
        glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
        glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
        if (scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
        if (framebuffer) glDeleteFramebuffers(1, &framebuffer);
        if (texture) glDeleteTextures(1, &texture);
    }
    CaptureTarget(const CaptureTarget&) = delete;
    CaptureTarget& operator=(const CaptureTarget&) = delete;

    std::vector<uint8_t> render(ImDrawData* draw, CaptureSize size) {
        GLint limit = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
        if (!size.valid() || size.width > std::min(8192, limit) || size.height > std::min(8192, limit))
            throw std::runtime_error("Capture resolution exceeds the supported texture size");
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // A plugin may leave a pixel-unpack buffer bound; nullptr below must
        // mean no initial data, not an offset into that buffer.
        GLint unpackBuffer = 0;
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.width, size.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpackBuffer);
        glBindTexture(GL_TEXTURE_2D, textureBinding);
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Cannot allocate capture framebuffer");
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(0.125f, 0.125f, 0.125f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        const ImVec2 previous = draw->FramebufferScale;
        draw->FramebufferScale = ImVec2(size.width / draw->DisplaySize.x, size.height / draw->DisplaySize.y);
        ImGui_ImplOpenGL3_RenderDrawData(draw);
        draw->FramebufferScale = previous;

        // Custom draw callbacks may have changed the read framebuffer.
        glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_PACK_ROW_LENGTH, 0);
        glPixelStorei(GL_PACK_SKIP_ROWS, 0);
        glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
        std::vector<uint8_t> pixels(static_cast<size_t>(size.width) * size.height * 4);
        glReadPixels(0, 0, size.width, size.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL capture failed");
        return pixels;
    }
private:
    GLuint framebuffer = 0, texture = 0;
    GLint drawFramebuffer = 0, readFramebuffer = 0, textureBinding = 0, packBuffer = 0;
    GLint packAlignment = 4, packRowLength = 0, packSkipRows = 0, packSkipPixels = 0;
    GLfloat clearColor[4]{};
    GLboolean colorMask[4]{}, scissor = GL_FALSE;
};

void GlfwBackend::update_window(GLFWwindow * window) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    if (mw->want_to_close()) return;

    if (glfwWindowShouldClose(window)) {
        mw->close_window();
        assist::core::helper::Scheduler::removeScheduler(mw);
        return;
    }


    glfwMakeContextCurrent(window);
    //    glfwPollEvents();

    mw->setContext();

    auto& content = s_windows_content.at(mw);
    apply_ui_scale(window, mw, content);
    ImGui_ImplGlfw_NewFrame();
    set_logical_display(window, content.applied_ui_scale);
    auto& io = ImGui::GetIO();
    const ImVec2 nativeDensity = io.DisplayFramebufferScale;
    mw->setNativeFramebufferScale(nativeDensity.x, nativeDensity.y);
    auto recorder = VideoRecorder::instance();
    CaptureSize screenshotSize, videoSize;
    std::string screenshotPath;
    if (io.DisplaySize.x > 0 && io.DisplaySize.y > 0) {
        if (mw->screenshotPending()) {
            screenshotPath = mw->takeScreenshotPath();
            try { screenshotSize = capture_size(io, mw->getScreenshotWidth()); }
            catch (const std::exception& e) { mw->setScreenshotStatus(e.what()); screenshotPath.clear(); }
        }
        if (recorder && recorder->wantsFrame(mw)) {
            try { videoSize = capture_size(io, recorder->outputWidth()); }
            catch (const std::exception& e) { recorder->captureFailed(e.what()); }
        }
        // ImGui 1.93 uses framebuffer density when baking fonts and when
        // tessellating draw lists. Use the highest requested density before
        // NewFrame, but preserve the native projection for screen rendering.
        for (const auto size : {screenshotSize, videoSize}) {
            if (!size.valid()) continue;
            io.DisplayFramebufferScale.x = std::max(io.DisplayFramebufferScale.x, size.width / io.DisplaySize.x);
            io.DisplayFramebufferScale.y = std::max(io.DisplayFramebufferScale.y, size.height / io.DisplaySize.y);
        }
    }

    double clear_color[4] = {0.125f, 0.125f, 0.125f, 1.00f};
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);

    glClear(GL_COLOR_BUFFER_BIT);

    mw->draw_window();

    auto* draw = ImGui::GetDrawData();
    std::vector<uint8_t> screenshotPixels;
    if (draw && screenshotSize.valid() && !screenshotPath.empty()) {
        try {
            CaptureTarget target;
            screenshotPixels = target.render(draw, screenshotSize);
            if (!write_bmp(screenshotPath, screenshotSize.width, screenshotSize.height, screenshotPixels.data(), 4))
                throw std::runtime_error("Cannot write screenshot");
            mw->setScreenshotStatus("Saved: " + screenshotPath + " (" +
                std::to_string(screenshotSize.width) + " x " + std::to_string(screenshotSize.height) + ")");
        } catch (const std::exception& e) {
            mw->setScreenshotStatus(std::string("Screenshot error: ") + e.what());
        }
    }
    if (draw && videoSize.valid() && recorder && recorder->records(mw)) {
        try {
            if (videoSize == screenshotSize && !screenshotPixels.empty()) {
                recorder->capture(mw, screenshotPixels.data(), videoSize.width, videoSize.height);
            } else {
                CaptureTarget target;
                const auto pixels = target.render(draw, videoSize);
                recorder->capture(mw, pixels.data(), videoSize.width, videoSize.height);
            }
        } catch (const std::exception& e) { recorder->captureFailed(e.what()); }
    }
    io.DisplayFramebufferScale = nativeDensity;
    if (draw) draw->FramebufferScale = nativeDensity;

    //    mw->draw_begin();
    //        MainMenuBar::getMenuBar()->draw_menu(mw);
    //        mw->draw_content();
    //    mw->draw_end();

    glfwSwapBuffers(window);
}

static void s_mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    ImGui_ImplGlfw_MouseButtonCallback(window,button,action,mods);
}

static void s_cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    const float scale = applied_ui_scale(window);
    ImGui_ImplGlfw_CursorPosCallback(window, xpos / scale, ypos / scale);
}

static void s_scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    ImGui_ImplGlfw_ScrollCallback(window,xoffset,yoffset);
}

static void s_cursor_enter_callback(GLFWwindow* window, int entered) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    ImGui_ImplGlfw_CursorEnterCallback(window,entered);
}

static void s_key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    ImGui_ImplGlfw_KeyCallback(window,key,scancode,action,mods);
}

static void s_character_callback(GLFWwindow* window, unsigned int codepoint) {
    MainWindow * mw = mw_from_glfw(window);
    if (mw==NULL) return;

    mw->setContext();
    ImGui_ImplGlfw_CharCallback(window,codepoint);
}

//static void s_window_size_callback(GLFWwindow* window, int width, int height) {
//    auto it=s_callback_windows.find(window);
//    if (it!=s_callback_windows.cend()) {
//        it->second->setSize_from_backend(width,height);
////        it->second->window_size_callback(width,height);
//    }
//}

//static void s_window_pos_callback(GLFWwindow* window, int xpos, int ypos) {
//    auto it=s_callback_windows.find(window);
//    if (it!=s_callback_windows.cend()) {
//        it->second->setPos_from_backend(xpos,ypos);
////        it->second->window_pos_callback(xpos,ypos);

//    }
//}


bool GlfwBackend::createWindow(const char *name, MainWindow * mw, double f) {
    //    m_name = name;
    //share opengl context
    // Avoid showing an unrendered black window during initialization.
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, name, NULL, s_main_window);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

    if (!window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return false;
    }

    glfwMakeContextCurrent(window);
    // Swap interval is per OpenGL context: disabling it on the hidden sharing
    // context in initGlfw() alone is insufficient for visible windows.
    glfwSwapInterval(0);

    //    glfwSetWindowFocusCallback(m_window, window_focus_callback);
    //    s_focusedWindow=m_window;

    //    if (glewInit()) {
    //        std::cerr << "cannot init_glew" << std::endl;
    //        return false;
    //    }

    mw->createContext();

    // Setup ImGui binding
    if ( !ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        std::cerr << "cannot ImGui_ImplGlfw_InitForOpenGL" << std::endl;
        glfwDestroyWindow(window);
        return false;
    }

    if (! mw->init()) {
        std::cerr << "cannot init main window" << std::endl;
        glfwDestroyWindow(window);
        return false;
    }

    WindowContent content;
    content.glfw = window;
    content.name = std::string(name);
    content.requested_interval_ms = f;
    // Keep the bootstrap ASSIST window hidden from its very first frame in
    // standalone SOFA mode; F10 can reveal it after SOFA is initialized.
    // Until SOFA actually opens, it still participates in the lifetime policy.
    const char * standalone = std::getenv("ASSIST_SOFA_STANDALONE");
    const char * offscreen = std::getenv("ASSIST_GUI_OFFSCREEN");
    if ((s_windows_content.empty() && standalone && std::strcmp(standalone, "1") == 0) ||
        (offscreen && std::strcmp(offscreen, "1") == 0))
        content.shown_after_first_frame = true;
    s_windows_content[mw] = content;

    glfwSetMouseButtonCallback(window, &s_mouse_button_callback);
    glfwSetCursorPosCallback(window, &s_cursor_position_callback);
    glfwSetScrollCallback(window, &s_scroll_callback);
    glfwSetCursorEnterCallback(window, &s_cursor_enter_callback);
    glfwSetKeyCallback(window, &s_key_callback);
    glfwSetCharCallback(window, &s_character_callback);
    //    glfwSetWindowPosCallback(window, &s_window_pos_callback);
    //    glfwSetWindowSizeCallback(window, &s_window_size_callback);

    m_active_window = mw;

    // Present one complete ImGui frame before exposing the native window.
    // Scheduler::step() copies callbacks before invoking them, so a mutable
    // lambda capture for this flag would reset on every rendered frame.
    // Remember the first show in the persistent window record instead;
    // later explicit hides must stay hidden and other apps must keep focus.
    assist::core::helper::Scheduler::addScheduler(mw, name,
        [window, mw]() {
            update_window(window);
            auto it = s_windows_content.find(mw);
            if (it != s_windows_content.end() &&
                !it->second.shown_after_first_frame &&
                !mw->want_to_close() &&
                !glfwWindowShouldClose(window)) {
                it->second.shown_after_first_frame = true;
                glfwShowWindow(window);
            }
        }, f);
    update_window_frame_interval(mw, s_windows_content[mw]);

    return true;
}

MainWindow * GlfwBackend::getWindow(const std::string & name) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->second.name == name) {
            return it->first;
        }
    }

    return NULL;
}

MainWindow * GlfwBackend::getWindow(size_t id) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->first->getId() == id) {
            return it->first;
        }
    }

    return NULL;
}


// Thin, ImGui-free interface for external GLFW owners such as SofaGLFW.
// All actual window bookkeeping stays in GlfwBackend's existing registry.
GLFWwindow * firstManagedGLFWWindow() {
    return s_windows_content.empty() ? nullptr : s_windows_content.begin()->second.glfw;
}

void registerExternalGLFWWindow(GLFWwindow * window) {
    GlfwBackend::registerExternalWindow(window);
}

void unregisterExternalGLFWWindow(GLFWwindow * window) {
    GlfwBackend::unregisterExternalWindow(window);
}

void setManagedGLFWWindowParticipating(GLFWwindow * window, bool active) {
    GlfwBackend::setManagedWindowParticipating(window, active);
}

}
