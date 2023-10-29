#include <GL/glew.h>

#include <assist/visual/GlfwBackend.h>
#include <assist/core/helper/Scheduler.h>
#include <stdio.h>
#include <GLFW/glfw3.h>
#include <assist/core/helper/Scheduler.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_glfw.cpp>

namespace assist::visual {

static std::map<GLFWwindow*, MainWindow*> s_callback_windows;
static GLFWwindow* s_main_window = NULL;

void GlfwBackend::handle_keys() {
    glfwMakeContextCurrent(s_main_window);
    glfwPollEvents();

    //Executing it asynchronously to avoid segfault :
    // Indeed this destructor is always called during the mainWindow callback, but after the callback, the iterator pointing to its Scheduler::SchedulingData
    // in the Scheduler s_callbacks unordered_map is still in used (update the timer). So removing it now (deleting its entry in the map) will cause a segfault
    // But it is safe to do it asynchronously because it is never accessed again before the asynchronous execution.

    std::vector<GLFWwindow*> toDelete_glfw;
    std::vector<MainWindow*> toDelete_mw;
    for(auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second->want_to_close()) {
            toDelete_glfw.push_back(it->first);
            toDelete_mw.push_back(it->second);
        }
    }

    for (auto it=toDelete_glfw.begin();it!=toDelete_glfw.end();it++) {
        s_callback_windows.erase(*it);
        glfwDestroyWindow(*it);
    }

    for (auto it=toDelete_mw.begin();it!=toDelete_mw.end();it++) {
        assist::core::helper::Scheduler::removeScheduler(*it);
        delete (*it); // now we can safely delete the pointer
    }
}


WindowBackend * GlfwBackend::getBackend() {
    static GlfwBackend * s_backend = NULL;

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

        assist::core::helper::Scheduler::addScheduler(s_main_window,"glfw key",std::bind(&handle_keys),30);

        if (! s_main_window) {
            std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
            return NULL;
        }

        glfwSwapInterval(0); // Disable vsync
    }

    return s_backend;
}

void GlfwBackend::getMainWindows(std::vector<MainWindow *> &mw)  {
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        mw.push_back(it->second);
    }
}



std::pair<int,int> GlfwBackend::getWindowPos(MainWindow * mw) {
    std::pair<int,int> res;
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second == mw) {
            glfwGetWindowPos(it->first, &res.first, &res.second);
            return res;
        }
    }

    return res;
}

std::pair<int,int> GlfwBackend::getWindowSize(MainWindow * mw) {
    std::pair<int,int> res;
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second == mw) {
            glfwGetWindowSize(it->first, &res.first, &res.second);
            return res;
        }
    }

    return res;
}

double GlfwBackend::getFrequency(MainWindow * mw) {
    auto data = assist::core::helper::Scheduler::getSchedulingData(mw);
    if (data) return data->m_desiredEllapsedTime;
    return 0.0;
}

std::string GlfwBackend::getWindowName(MainWindow * mw) {
    return mw->getName();
}


void GlfwBackend::setWindowPos(MainWindow * mw, std::pair<int,int> pos) {
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second == mw) {
            glfwSetWindowPos(it->first, pos.first, pos.second);
            return;
        }
    }
}

void GlfwBackend::setWindowSize(MainWindow * mw, std::pair<int, int> size) {
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second == mw) {
            glfwSetWindowSize(it->first, size.first, size.second);
            return;
        }
    }
}

void GlfwBackend::setWindowName(MainWindow * mw, const std::string & name) {
    for (auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        if (it->second == mw) {
            glfwSetWindowTitle(it->first,name.c_str());
            return;
        }
    }
}

void GlfwBackend::setFrequency(MainWindow * mw, double f) {
    auto data = assist::core::helper::Scheduler::getSchedulingData(mw);
    if (data) data->m_desiredEllapsedTime = f;
}

void GlfwBackend::update_window(GLFWwindow * window) {
    auto it = s_callback_windows.find(window);
    if (it == s_callback_windows.cend()) {
        std::cerr << "Cannot find glfw window !!!" << std::endl;
        return;
    }
    MainWindow * mw = it->second;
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

    mw->draw();

    glfwSwapBuffers(window);

}

static void s_mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_MouseButtonCallback(window,button,action,mods);
    }
}

static void s_cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_CursorPosCallback(window,xpos,ypos);
    }
}

static void s_scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_ScrollCallback(window,xoffset,yoffset);
    }
}

static void s_cursor_enter_callback(GLFWwindow* window, int entered) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_CursorEnterCallback(window,entered);
    }
}

static void s_key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_KeyCallback(window,key,scancode,action,mods);
    }
}

static void s_character_callback(GLFWwindow* window, unsigned int codepoint) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setContext();
        ImGui_ImplGlfw_CharCallback(window,codepoint);
    }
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


bool GlfwBackend::createWindow(MainWindow * mw, double f) {
//    m_name = name;
    //share opengl context
    GLFWwindow* window = glfwCreateWindow(1280, 720, mw->getName().c_str(), NULL, s_main_window);

    if (!window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return false;
    }

    glfwMakeContextCurrent(window);

//    glfwSetWindowFocusCallback(m_window, window_focus_callback);
//    s_focusedWindow=m_window;

    if (glewInit()) {
        std::cerr << "cannot init_glew" << std::endl;
        return false;
    }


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

    s_callback_windows[window] = mw;

    glfwSetMouseButtonCallback(window, &s_mouse_button_callback);
    glfwSetCursorPosCallback(window, &s_cursor_position_callback);
    glfwSetScrollCallback(window, &s_scroll_callback);
    glfwSetCursorEnterCallback(window, &s_cursor_enter_callback);
    glfwSetKeyCallback(window, &s_key_callback);
    glfwSetCharCallback(window, &s_character_callback);
//    glfwSetWindowPosCallback(window, &s_window_pos_callback);
//    glfwSetWindowSizeCallback(window, &s_window_size_callback);

    assist::core::helper::Scheduler::addScheduler(mw,mw->getName().c_str(),std::bind(&update_window,window),f);

    return true;
}

void GlfwBackend::closeApplication() {
    for(auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
        glfwDestroyWindow(it->first);
        it->second->close_window();
        assist::core::helper::Scheduler::removeScheduler(it->second);
        delete it->second; // now we can safely delete the pointer
    }

    s_callback_windows.clear();

    assist::core::helper::Scheduler::stop();
}

}
