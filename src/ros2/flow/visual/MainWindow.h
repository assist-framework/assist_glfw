#pragma once

#include <memory>
#include <ros2/flow/Context.h>

class GLFWwindow;

namespace ros2::flow::visual {

extern GLFWwindow* get_gl_main_context();

class MainWindow {
public:

    template<class WINDOW, class... Vargs>
    static MainWindow * create(const char * name, bool closeOnQuit, double freq, Vargs... args) {
//    MainWindow * MainWindow::create(Context * fc, bool closeOnQuit) {
        MainWindow * mw = new WINDOW(args...);

        if (! mw->glfw_init(name, closeOnQuit,freq)) {
            delete mw;
            return NULL;
        }

        return mw;
    }

    virtual void draw() = 0;

    virtual bool init() = 0;

    virtual ~MainWindow();

    void setFrequency(double f);

protected:

    bool glfw_init(const char * name, bool closeOnQuit = true, double f = 20);

    void glfw_draw();

    MainWindow();

    GLFWwindow* m_window;
    bool m_closeOnQuit;
    const char * m_name;
};

}

