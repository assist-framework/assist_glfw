#pragma once

#include <memory>
#include <assist/core/Context.h>
#include <assist/visual/window/WindowBackend.h>
#include <assist/visual/window/MainWindow.h>

class GLFWwindow;

namespace assist::visual {

enum CLOSE_POLICY {
    CLOSE_APP_NEVER,
    CLOSE_APP_ON_LAST_WINDOW_CLOSED,
    CLOSE_APP_ON_FIRST_WINDOW_CLOSED
};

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

    bool createWindow(const char * name, MainWindow * mw,double f) override;

    void getMainWindows(std::vector<MainWindow *> & mw) override;

    MainWindow * getWindow(BaseCustomGUI * mw) override;

    void del_custom_gui_from_windows(BaseCustomGUI * gui) override;

    void setWindow(BaseCustomGUI * gui, MainWindow * mw) override;

    void setWindow(BaseCustomGUI * gui, const std::string & name) override;

    const std::set<BaseCustomGUI*> & getCustomGui(MainWindow * ) override;

    void loadFromXml(core::helper::TreeElement::SPtr currXmlElem) override;

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override;

    MainWindow * getWindow(const std::string & name) override;

    static WindowBackend * getBackend();

    static void closeApplication();

    static void setClosePolicy(CLOSE_POLICY p);

    static void setLoadWindows(bool b);

    void openWindows() override;


private:
    core::helper::TreeElement::SPtr m_loaded_view_data;

    void loadBackendFromXml(core::helper::TreeElement::SPtr loadedInternalData);

    void saveBackendToXml(core::helper::TreeElement::SPtr currXmlElem);

    GlfwBackend()
    : m_loaded_view_data(NULL) {
        if (visual::MainWindow::getBackend()==NULL) {
            MainWindow::setBackend(this);
        }
    }

    static void handle_keys();

    static void update_window(GLFWwindow * window);

};

}

