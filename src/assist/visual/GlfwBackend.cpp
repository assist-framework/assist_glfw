#include <GL/glew.h>

#include <assist/visual/GlfwBackend.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/core/helper/Scheduler.h>
#include <stdio.h>
#include <GLFW/glfw3.h>
#include <assist/core/helper/Scheduler.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_glfw.cpp>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual {

struct WindowContent {
    GLFWwindow* glfw;
    std::string name;
    std::set<BaseCustomGUI*> custom_gui;
};

static GlfwBackend * s_backend = NULL;
static std::map<MainWindow*, WindowContent> s_windows_content;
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

void GlfwBackend::setClosePolicy(CLOSE_POLICY p) {
    s_close_policy = p;
}

void GlfwBackend::setLoadWindows(bool b) {
    s_load_windows = b;
}

void GlfwBackend::handle_keys() {
    glfwMakeContextCurrent(s_main_window);
    glfwPollEvents();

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

        if (s_windows_content.size() > 1 && it->second.custom_gui.empty()) {
            toDelete_mw.push_back(it->first);
            assist::core::helper::Scheduler::removeScheduler(it->first);
        }
    }

    if (toDelete_mw.size() && s_close_policy == CLOSE_APP_ON_FIRST_WINDOW_CLOSED) {
        closeApplication();
    } else {
        for (auto it=toDelete_mw.begin();it!=toDelete_mw.end();it++) {
            GLFWwindow* glfw = s_windows_content[*it].glfw;
//            for (auto itc=s_windows_content[*it].custom_gui.cbegin();itc!=s_windows_content[*it].custom_gui.cend();itc++) {
//                (*itc)->p_window.setValue("");
//            }

            s_windows_content.erase(*it);
            delete (*it); // now we can safely delete the pointer

            glfwDestroyWindow(glfw);
        }

        if (s_windows_content.empty() && s_close_policy == CLOSE_APP_ON_LAST_WINDOW_CLOSED)
            closeApplication();
    }
}


WindowBackend * GlfwBackend::getBackend() {
    if (s_backend == NULL) {
        s_backend = new GlfwBackend();

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#ifdef GLFW_COCOA_RETINA_FRAMEBUFFER
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GL_TRUE);
#endif
#ifdef GLFW_COCOA_GRAPHICS_SWITCHING
    glfwWindowHint(GLFW_COCOA_GRAPHICS_SWITCHING, GL_TRUE);
#endif
#endif
        if (!glfwInit()) {
            std::cerr << "Cannot glfwInit" << std::endl;
            return NULL;
        }

        glfwWindowHint(GLFW_VISIBLE, false);

        s_main_window = glfwCreateWindow(800, 600, "main context", NULL, NULL);

        glfwWindowHint(GLFW_VISIBLE, true);

        if (! s_main_window) {
            std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
            return NULL;
        }

        assist::core::helper::Scheduler::addScheduler(s_main_window,"glfw key",std::bind(&handle_keys),30);

    //    glfwSetWindowFocusCallback(m_window, window_focus_callback);
    //    s_focusedWindow=m_window;

        glfwMakeContextCurrent(s_main_window);
        if (glewInit()) {
            std::cerr << "cannot init_glew" << std::endl;
            return NULL;
        }


        glfwSwapInterval(0); // Disable vsync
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
    auto data = assist::core::helper::Scheduler::getSchedulingData(mw);
    if (data) return data->m_desiredEllapsedTime;
    return 0.0;
}

std::string GlfwBackend::getWindowName(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        return it->second.name;

    std::cerr << "Cannot find window name" << std::endl;
    return std::string("????");
}

void GlfwBackend::setWindowPos(MainWindow * mw, std::pair<int,int> pos) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwSetWindowPos(it->second.glfw, pos.first, pos.second);
}

void GlfwBackend::setWindowSize(MainWindow * mw, std::pair<int, int> size) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend())
        glfwSetWindowSize(it->second.glfw, size.first, size.second);
}

void GlfwBackend::setWindowName(MainWindow * mw, const std::string & name) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend()) {
        std::string full_name = name + " : " + core::helper::FileRepository::getScenePath();
        glfwSetWindowTitle(it->second.glfw,full_name.c_str());
        it->second.name = name;
        for (auto itc = it->second.custom_gui.cbegin();itc != it->second.custom_gui.cend(); itc++) {
            (*itc)->p_window.setValue(name);
        }
    }
}

void GlfwBackend::setFrequency(MainWindow * mw, double f) {
    auto data = assist::core::helper::Scheduler::getSchedulingData(mw);
    if (data) data->m_desiredEllapsedTime = f;
}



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

    ImGui_ImplGlfw_NewFrame();

    double clear_color[4] = {0.125f, 0.125f, 0.125f, 1.00f};
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);

    glClear(GL_COLOR_BUFFER_BIT);

    bool draw_menu = true;

    auto it = s_windows_content.find(MainMenuBar::getMenuBar()->getMainWindow());

    if (it == s_windows_content.cend()) {
        draw_menu = mw == s_windows_content.cbegin()->first;
    } else {
        draw_menu = mw == it->first;
    }

    mw->draw_begin();
        if (draw_menu) MainMenuBar::getMenuBar()->draw_menu(mw);
        mw->draw_content();
    mw->draw_end();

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
    ImGui_ImplGlfw_CursorPosCallback(window,xpos,ypos);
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
    GLFWwindow* window = glfwCreateWindow(1280, 720, name, NULL, s_main_window);

    if (!window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return false;
    }

    glfwMakeContextCurrent(window);

//    glfwSetWindowFocusCallback(m_window, window_focus_callback);
//    s_focusedWindow=m_window;

//    if (glewInit()) {
//        std::cerr << "cannot init_glew" << std::endl;
//        return false;
//    }


    mw->setContext();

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
    s_windows_content[mw] = content;

    glfwSetMouseButtonCallback(window, &s_mouse_button_callback);
    glfwSetCursorPosCallback(window, &s_cursor_position_callback);
    glfwSetScrollCallback(window, &s_scroll_callback);
    glfwSetCursorEnterCallback(window, &s_cursor_enter_callback);
    glfwSetKeyCallback(window, &s_key_callback);
    glfwSetCharCallback(window, &s_character_callback);
//    glfwSetWindowPosCallback(window, &s_window_pos_callback);
//    glfwSetWindowSizeCallback(window, &s_window_size_callback);

    assist::core::helper::Scheduler::addScheduler(mw,name,std::bind(&update_window,window),f);

    return true;
}

void GlfwBackend::closeApplication() {
    for(auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        glfwDestroyWindow(it->second.glfw);
        it->first->close_window();
        assist::core::helper::Scheduler::removeScheduler(it->first);
        delete it->first; // now we can safely delete the pointer
    }

    s_windows_content.clear();

    assist::core::helper::Scheduler::stop();
}


const std::set<BaseCustomGUI*> & GlfwBackend::getCustomGui(MainWindow * mw) {
    auto it = s_windows_content.find(mw);
    if (it != s_windows_content.cend()) {
        return it->second.custom_gui;
    }
    std::cerr << "Cannot find window in backend" << std::endl;
    static std::set<BaseCustomGUI*> tmp;
    return tmp;
}

MainWindow * GlfwBackend::getWindow(BaseCustomGUI * mw) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        auto itc = it->second.custom_gui.find(mw);
        if (itc != it->second.custom_gui.cend()) {
            return it->first;
        }
    }

    return NULL;
}

void GlfwBackend::del_custom_gui_from_windows(BaseCustomGUI * gui) {
    gui->p_window.setValue("");
    for (auto it=s_windows_content.begin();it!=s_windows_content.end();it++) {
        it->second.custom_gui.erase(gui);

        //Specific case to close windows when no custom gui remains
//        if (it->second.custom_gui.empty()) {
////            if (it->first->isClosable())
//            std::cout << "CLOW WIN" << std
//            it->first->close_window();
//        }
    }
}

void GlfwBackend::setWindow(BaseCustomGUI * gui, MainWindow * mw) {
    if (mw == NULL) {
        del_custom_gui_from_windows(gui);
        return;
    }

    auto it = s_windows_content.find(mw);
    if (it == s_windows_content.cend()) {
        std::cerr << "Error cannot find window" << std::endl;
        return;
    }
    auto itc = it->second.custom_gui.find(gui);
    if (itc != it->second.custom_gui.cend()) return; // the customgui is already in the correct window

    //remove the custom_gui from other windows
    for (auto itd=s_windows_content.begin();itd!=s_windows_content.end();itd++) {
        auto itc = itd->second.custom_gui.find(gui);
        if (itc == itd->second.custom_gui.cend()) continue;
        itd->second.custom_gui.erase(gui);

//        //Specific case to close windows when no custom gui remains
//        if (itd->second.custom_gui.empty()) {
//            if (itd->first->isClosable()) itd->first->close_window();
//        }
    }

    it->second.custom_gui.insert(gui);
    gui->notifySetWindow(it->first);
}

void GlfwBackend::setWindow(BaseCustomGUI * gui, const std::string & name) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->first->getName() == name) {
            setWindow(gui,it->first);
        }
    }
}

MainWindow * GlfwBackend::getWindow(const std::string & name) {
    for (auto it=s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        if (it->second.name == name) {
            return it->first;
        }
    }

    return NULL;
}

void GlfwBackend::loadBackendFromXml(core::helper::TreeElement::SPtr loadedInternalData) {
    m_loaded_view_data = loadedInternalData;

    clearCustomGui();

    //CREATE CUSTOM GUI
    for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
        core::helper::TreeElement::SPtr e = *it;
        if (e->Value() == std::string("ExternalWindow")) continue; // e have already processed that

        BaseCustomGUI * CGUI = CustomGUIFactory::getFactory()->createCustomGUI(e->Value());
        if (CGUI) {
            CGUI->loadFromXml(e);

            MainWindow::getBackend()->add_custom_gui(CGUI);
        } else {
            std::cerr << "Error cannot create custom GUI with type " << e->Value() << std::endl;
        }
    }

    if (s_load_windows) openWindows();
}

void GlfwBackend::openWindows() {
    core::helper::TreeElement::SPtr loadedInternalData = m_loaded_view_data;

    auto window_it = s_windows_content.begin();
    for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
        core::helper::TreeElement::SPtr e = *it;
        if (e->Value() != std::string("ExternalWindow")) continue; // e have already processed that

        double freq = 25;
        int x = -1;
        int y = -1;
        int w = -1;
        int h = -1;

        std::string name = std::string("external_window_") + std::to_string((long) this);

        if (e->Attribute("name")) {
            name = e->Attribute("name");
        }

        if (e->Attribute("frequency")) {
            std::istringstream buffer(e->Attribute("frequency"));
            buffer >> freq;
        }

        if (e->Attribute("x")) {
            std::istringstream buffer(e->Attribute("x"));
            buffer >> x;
        }

        if (e->Attribute("y")) {
            std::istringstream buffer(e->Attribute("y"));
            buffer >> y;
        }

        if (e->Attribute("w")) {
            std::istringstream buffer(e->Attribute("w"));
            buffer >> w;
        }

        if (e->Attribute("h")) {
            std::istringstream buffer(e->Attribute("h"));
            buffer >> h;
        }

        MainWindow * mw = NULL;
        if (window_it != s_windows_content.cend()) {
            mw = window_it->first;
            window_it++;
        }

        //OPEN EXTERNAL WINDOW (LATER ==> custom gui cannot yet be associated))
        assist::core::helper::Scheduler::executeLater([this,mw,freq,x,y,w,h,name] {
            MainWindow * window = mw;

            if (window==NULL) {
                window = assist::visual::MainWindow::create<assist::visual::ImguiWindow>(name.c_str(), freq);
                if (window==NULL) {
                    std::cerr << "Cannot create external glfw window" << std::endl;
                    return;
                }
            } else {
                window->setName(name);
                window->setFrequency(freq);
            }

            if (x!=-1 || y!=-1) window->setPos(std::pair<int,int>(x,y));
            if (w!=-1 || h!=-1) window->setSize(std::pair<int,int>(w,h));

            for (auto it=m_custom_gui.begin();it!=m_custom_gui.end();it++) {
                const std::string & wname = (*it)->p_window.getValue();

                if (wname == name) {
                    setWindow(*it,window);
                }
            }
        });
    }

    if (! s_windows_content.empty()) {
        //never delete first window
        if (window_it == s_windows_content.cbegin())
            window_it++;

        //destroy ununsed windows
        for(;window_it!=s_windows_content.cend();window_it++) {
            window_it->first->close_window();
        }
    }
}

void GlfwBackend::saveBackendToXml(core::helper::TreeElement::SPtr currXmlElem) {
    for (auto it=m_custom_gui.cbegin();it!=m_custom_gui.cend();it++) {
        BaseCustomGUI * object = (*it);
        object->saveToXml(currXmlElem);
    }

    for (auto it = s_windows_content.cbegin();it!=s_windows_content.cend();it++) {
        MainWindow* w = it->first;

        core::helper::TreeElement::SPtr component = core::helper::TreeElement::create("ExternalWindow");
        component->setAttribute("name", w->getName());
        component->setAttribute("frequency", w->getFrequency());
        component->setAttribute("x", w->getPos().first);
        component->setAttribute("y", w->getPos().second);
        component->setAttribute("w", w->getSize().first);
        component->setAttribute("h", w->getSize().second);

        currXmlElem->insertEndChild(component);
    }
}

void GlfwBackend::loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) {
    for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
        core::helper::TreeElement::SPtr e = *it;

        if (e->Value() == std::string("GlfwBackend")) {
            loadBackendFromXml(e);
        }

    }
}

void GlfwBackend::saveToXml(core::helper::TreeElement::SPtr currXmlElem) {
    core::helper::TreeElement::SPtr glfw = core::helper::TreeElement::create("GlfwBackend");

    saveBackendToXml(glfw);

    currXmlElem->insertEndChild(glfw);
}

}
