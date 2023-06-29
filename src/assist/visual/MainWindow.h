#pragma once

#include <memory>
#include <assist/core/Context.h>

class GLFWwindow;

namespace assist::visual {

class MainWindow : public core::InternalDataOwner {
public:
    template<class WINDOW, class... Vargs>
    static WINDOW * create(const char * name, bool closeOnQuit, double freq, unsigned x, unsigned y, unsigned w, unsigned h, Vargs... args) {
        WINDOW * mw = new WINDOW(name,args...);

        if (! mw->glfw_init(closeOnQuit)) {
            delete mw;
            return NULL;
        }

        MainWindow::setupCallback(mw, freq, x, y, w, h);

        return mw;
    }

    template<class WINDOW, class... Vargs>
    static WINDOW * create(const char * name, bool closeOnQuit, double freq, unsigned w, unsigned h, Vargs... args) {
        WINDOW * mw = new WINDOW(name,args...);

        if (! mw->glfw_init(closeOnQuit)) {
            delete mw;
            return NULL;
        }

        MainWindow::setupCallback(mw, freq, w, h);

        return mw;
    }

    template<class WINDOW, class... Vargs>
    static WINDOW * create(const char * name, bool closeOnQuit, double freq, Vargs... args) {
        WINDOW * mw = new WINDOW(name,args...);

        if (! mw->glfw_init(closeOnQuit)) {
            delete mw;
            return NULL;
        }

        MainWindow::setupCallback(mw, freq);

        return mw;
    }

    static GLFWwindow* get_gl_main_context();

    virtual void draw() {}

    virtual bool init() { return true; }

    MainWindow(const char * n)
    : m_name(n)
    , m_internalData(this)
    , m_want_to_close(false)
    , m_closeOnQuit(false) {}

    core::InternalDataContainer & internalData() override {
        return m_internalData;
    }

    virtual ~MainWindow();

    virtual void mouse_button_callback(int /*button*/, int /*action*/, int /*mods*/) {}

    virtual void cursor_position_callback(double /*xpos*/, double /*ypos*/) {}

    virtual void scroll_callback(double /*xoffset*/, double /*yoffset*/) {}

    virtual void cursor_enter_callback(int /*entered*/) {}

    virtual void key_callback(int /*key*/, int /*scancode*/, int /*action*/, int /*mods*/) {}

    virtual void character_callback(unsigned int /*codepoint*/) {}

    virtual void window_size_callback(int /*width*/, int /*height*/) {}

    virtual void window_pos_callback(int /*width*/, int /*height*/) {}

    static std::map<GLFWwindow*, MainWindow*> & getMainWindows();

    inline const std::string & getName() { return m_name; }

    void setName(const std::string & name);

    int getPosX();

    int getPosY();

    int getSizeW();

    int getSizeH();

    void setPosX(int x);

    void setPosY(int y);

    void setSizeW(int w);

    void setSizeH(int w);

    double getFrequency();

    void setFrequency(double f);

    void close_window();

    const std::type_info& getTypeInfo() const {
        return typeid(*this);
    }

    void setPos(int x,int y);

    void setSize(int w,int h);

protected:

    bool glfw_init(bool closeOnQuit = true);

    void glfw_draw();

    static void setupCallback(MainWindow * mw,double f);

    static void setupCallback(MainWindow * mw,double f,unsigned x,unsigned y,unsigned w,unsigned h);

    static void setupCallback(MainWindow * mw,double f,unsigned w,unsigned h);

    GLFWwindow* m_window;
    std::string m_name;
    int m_pos_x,m_pos_y;
    int m_size_w,m_size_h;
    core::InternalDataContainer m_internalData;
    bool m_want_to_close;
    bool m_closeOnQuit;
};

}

