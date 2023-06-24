#pragma once

#include <memory>
#include <assist/core/Context.h>

class GLFWwindow;

namespace assist::visual {

class MainWindow : public core::InternalDataOwner {
public:
    template<class WINDOW, class... Vargs>
    static WINDOW * create(const char * name, bool closeOnQuit, double freq, Vargs... args) {
        WINDOW * mw = new WINDOW(name, args...);

        if (! mw->glfw_init(closeOnQuit,freq)) {
            delete mw;
            return NULL;
        }

        MainWindow::setupCallback(mw);

        return mw;
    }

    static GLFWwindow* get_gl_main_context();

    virtual void draw() {}

    virtual bool init() { return true; }

//    class MainWindowParams : public core::InternalDataContainer::InternalDataWithParams {
//    public:
//        Params<double> d_frequency;

//        MainWindowParams(MainWindow * m)
//        : d_frequency(initParams(&d_frequency, 25.0, "ell", "frequency"))
//        , m_mw(m) {
//            d_frequency.addCallback([&](){
//                core::helper::Scheduler::getSchedulingData(m_mw).m_desiredEllapsedTime = d_frequency.getValue();
//            });
//        }

//        MainWindow * m_mw;
//    };

    MainWindow(const char * n)
    : m_name(n)
    , m_frequency(25.0)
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

    static std::map<GLFWwindow*, MainWindow*> & getMainWindows();

    inline const std::string & getName() { return m_name; }

    void setName(const std::string & name);

    double getFrequency();

    void setFrequency(double f);

    void close_window();

    const std::type_info& getTypeInfo() const {
        return typeid(*this);
    }

protected:

    bool glfw_init(bool closeOnQuit = true, double f = 20);

    void glfw_draw();

    static void setupCallback(MainWindow * mw);

    GLFWwindow* m_window;
    std::string m_name;
    double m_frequency;
    core::InternalDataContainer m_internalData;
    bool m_want_to_close;
    bool m_closeOnQuit;
};

}

