#pragma once

#include <memory>
#include <assist/core/Context.h>
#include <assist/visual/WindowBackend.h>
#include <assist/visual/MainWindow.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>

class GLFWwindow;

namespace assist::visual {

class GlfwBackend : public WindowBackend {
public:

    std::pair<int,int> getWindowPos(MainWindow * mw) override;

    std::pair<int,int> getWindowSize(MainWindow * mw) override;

    double getFrequency(MainWindow * mw) override;

    std::string getWindowName(MainWindow * mw) override;

    void setWindowPos(MainWindow * mw, std::pair<int,int> pos) override;

    void setWindowSize(MainWindow * mw, std::pair<int,int>size) override;

    void setFrequency(MainWindow * mw, double f) override;

    void setWindowName(MainWindow * mw, const std::string & name) override;

    bool createWindow(MainWindow * mw,double f) override;

    void closeApplication() override;

    void getMainWindows(std::vector<MainWindow *> & mw) override;

    static WindowBackend * getBackend();

private:
    GlfwBackend() {
        //Create a guicnontext with this backend
        core::Context::getRootContext()->internalData().get_or_create<visual::CustomGuiContext>(this);
    }

    static void handle_keys();

    static void update_window(GLFWwindow * window);
};

}

