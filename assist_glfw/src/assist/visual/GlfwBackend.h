#pragma once

#include <assist/core/model/Context.h>
#include <assist/visual/window/WindowBackend.h>
#include <assist/visual/window/MainWindow.h>

struct GLFWwindow;

namespace assist::visual {

enum CLOSE_POLICY {
    CLOSE_APP_NEVER,
    CLOSE_APP_ON_LAST_WINDOW_CLOSED,
    CLOSE_APP_ON_FIRST_WINDOW_CLOSED
};

class GlfwBackend : public WindowBackend {
public:
    virtual ~GlfwBackend() = default;

    struct WindowContent {
        GLFWwindow* glfw;
        std::string name;
        double requested_interval_ms = 0.0;
        bool vsync = false;
        bool shown_after_first_frame = false;
        bool participates_in_lifetime = true;
        // GLFW window-coordinate units per logical ImGui unit, applied last frame.
        float applied_ui_scale = 1.0f;
    };

    std::pair<int,int> getWindowPos(MainWindow * mw) override;

    std::pair<int,int> getWindowSize(MainWindow * mw) override;

    static GLFWwindow* getGLFWWindow(MainWindow * mw);
    static void renderOnce(MainWindow* mw);
    static bool saveBMP(MainWindow* mw, const std::string& path, bool offline);
    bool saveImage(MainWindow* mw, const std::string& path,bool offline) override { return saveBMP(mw, path,offline); }

    double getFrequency(MainWindow * mw) override;
    bool getVSync(MainWindow * mw) override;
    void setVSync(MainWindow * mw, bool enabled) override;
    double getDisplayRefreshRate(MainWindow * mw) override;

    std::string getWindowName(MainWindow * mw) override;

    void setWindowPos(MainWindow * mw, const std::pair<int,int> & pos) override;

    void setWindowSize(MainWindow * mw, const std::pair<int,int> & size) override;

    void setFrequency(MainWindow * mw, double f) override;

    void setWindowName(MainWindow * mw, const std::string & name) override;

    bool createWindow(const char * name, MainWindow * mw,double f) override;

    void getMainWindows(std::vector<MainWindow *> & mw) override;

    static WindowBackend * getBackend();

    static void setClosePolicy(CLOSE_POLICY p);

    static void setLoadWindows(bool b);

    // A foreign GLFWwindow is tracked for close policy only. The external
    // library still owns its rendering, GLFW callbacks and destruction.
    static void registerExternalWindow(GLFWwindow * window);
    static void unregisterExternalWindow(GLFWwindow * window);

    // A standalone ASSIST host is omitted from the active-window count
    // while hidden, but is still a managed MainWindow internally.
    static void setManagedWindowParticipating(GLFWwindow * window, bool active);
    static unsigned getNbActiveWindows();

    std::string getClassName() override { return "GlfwBackend"; }

    unsigned getNbMainWindows() override;

    static std::unordered_map<MainWindow*, WindowContent> & getAllWindows();

    MainWindow * getWindow(const std::string & name) override;

    MainWindow * getWindow(size_t id) override;

private:
    static void handle_keys();

    static void update_window(GLFWwindow * window);

};

}
