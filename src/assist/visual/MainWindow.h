#pragma once

#include <memory>
#include <assist/core/Context.h>

class GLFWwindow;

namespace assist::visual {

class MainWindow {
public:
    template<class WINDOW, class... Vargs>
    static MainWindow * create(const char * name, bool closeOnQuit, double freq, Vargs... args) {
        MainWindow * mw = new WINDOW(args...);

        if (! mw->glfw_init(name, closeOnQuit,freq)) {
            delete mw;
            return NULL;
        }

        MainWindow::setupCallback(mw);

        return mw;
    }

    static GLFWwindow* get_gl_main_context();

    virtual void draw() {}

    virtual bool init() { return true; }

    virtual ~MainWindow();

    void setFrequency(double f);

    virtual void mouse_button_callback(int /*button*/, int /*action*/, int /*mods*/) {}

    virtual void cursor_position_callback(double /*xpos*/, double /*ypos*/) {}

    virtual void scroll_callback(double /*xoffset*/, double /*yoffset*/) {}

    virtual void cursor_enter_callback(int /*entered*/) {}

    virtual void key_callback(int /*key*/, int /*scancode*/, int /*action*/, int /*mods*/) {}

    virtual void character_callback(unsigned int /*codepoint*/) {}

protected:

    bool glfw_init(const char * name, bool closeOnQuit = true, double f = 20);

    void glfw_draw();

    static void setupCallback(MainWindow * mw);

    GLFWwindow* m_window;
    bool m_closeOnQuit;
};

}

