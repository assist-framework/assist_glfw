#include <GL/glew.h>

#include <assist/visual/MainWindow.h>
#include <assist/core/helper/Scheduler.h>
#include <stdio.h>
#include <GLFW/glfw3.h>
#include <assist/core/helper/Scheduler.h>

namespace assist::visual {

//static GLFWwindow* s_focusedWindow = NULL;

//static void window_focus_callback(GLFWwindow* window, int focused)
//{
//    if (focused) {
//        s_focusedWindow = window;
//    }

//    std::cout << "FOCUS : " << s_focusedWindow << " " << focused << std::endl;
//}
static std::map<GLFWwindow*, MainWindow*> s_callback_windows;


static void s_mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->mouse_button_callback(button,action,mods);
    }
}

static void s_cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->cursor_position_callback(xpos,ypos);
    }
}

static void s_scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->scroll_callback(xoffset,yoffset);
    }
}

static void s_cursor_enter_callback(GLFWwindow* window, int entered) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->cursor_enter_callback(entered);
    }
}

static void s_key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->key_callback(key,scancode,action,mods);
    }
}

static void s_character_callback(GLFWwindow* window, unsigned int codepoint) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->character_callback(codepoint);
    }
}

static void s_window_size_callback(GLFWwindow* window, int width, int height) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->window_size_callback(width,height);
    }
}

std::map<GLFWwindow*, MainWindow*> & MainWindow::getMainWindows() {
    return s_callback_windows;
}


void MainWindow::setupCallback(MainWindow * mw) {
    s_callback_windows[mw->m_window] = mw;
    glfwSetMouseButtonCallback(mw->m_window, &s_mouse_button_callback);
    glfwSetCursorPosCallback(mw->m_window, &s_cursor_position_callback);
    glfwSetScrollCallback(mw->m_window, &s_scroll_callback);
    glfwSetCursorEnterCallback(mw->m_window, &s_cursor_enter_callback);
    glfwSetKeyCallback(mw->m_window, &s_key_callback);
    glfwSetCharCallback(mw->m_window, &s_character_callback);
    glfwSetWindowSizeCallback(mw->m_window, &s_window_size_callback);


    int width, height;
    glfwGetWindowSize(mw->m_window, &width, &height);
    mw->window_size_callback(width,height);
}



//extern GLenum init_glew();
GLFWwindow* MainWindow::get_gl_main_context() {
    //Never delete this context
    static GLFWwindow* s_main_window = NULL;

    if (s_main_window == NULL) {
        if (!glfwInit()) {
            std::cerr << "Cannot glfwInit" << std::endl;
            return NULL;
        }

        glfwWindowHint(GLFW_VISIBLE, false);

        s_main_window = glfwCreateWindow(800, 600, "main context", NULL, NULL);

        glfwWindowHint(GLFW_VISIBLE, true);

        assist::core::helper::Scheduler::addScheduler(s_main_window,"glfw key",[=]() {
            glfwMakeContextCurrent(s_main_window);
            glfwPollEvents();

            //Executing it asynchronously to avoid segfault :
            // Indeed this destructor is always called during the mainWindow callback, but after the callback, the iterator pointing to its Scheduler::SchedulingData
            // in the Scheduler s_callbacks unordered_map is still in used (update the timer). So removing it now (deleting its entry in the map) will cause a segfault
            // But it is safe to do it asynchronously because it is never accessed again before the asynchronous execution.

            std::set<GLFWwindow*> toDelete_glfw;
            std::set<MainWindow*> toDelete_mw;
            for(auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
                if (it->second->m_want_to_close) {
                    toDelete_glfw.insert(it->first);
                    toDelete_mw.insert(it->second);
                    assist::core::helper::Scheduler::removeScheduler(it->second);
                    glfwDestroyWindow(it->first);

                }
            }

            for (auto it=toDelete_glfw.begin();it!=toDelete_glfw.end();it++) {
                s_callback_windows.erase(*it);
            }

            for (auto it=toDelete_mw.begin();it!=toDelete_mw.end();it++) {
                delete (*it); // now we can safely delete the pointer
            }
        },30);

        if (! s_main_window) {
            std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
            return NULL;
        }

        glfwSwapInterval(0); // Disable vsync
    }

    return s_main_window;
}

MainWindow::~MainWindow() {
    if (!m_want_to_close) {
        std::cerr << "ERROR DELETING WHILE STILL IN SCHEDULER" << std::endl;
    }

    if (m_closeOnQuit)
        assist::core::helper::Scheduler::stop();
}

bool MainWindow::glfw_init(const char * name, bool closeOnQuit,double f) {
    m_closeOnQuit = closeOnQuit;
//    m_name = name;
    //share opengl context
    m_window = glfwCreateWindow(1280, 720, name, NULL, get_gl_main_context());


    if (!m_window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return false;
    }
    glfwMakeContextCurrent(m_window);

//    glfwSetWindowFocusCallback(m_window, window_focus_callback);
//    s_focusedWindow=m_window;

    if (glewInit()) {
        std::cerr << "cannot init_glew" << std::endl;
        return false;
    }

    if (init()) {
        assist::core::helper::Scheduler::addScheduler(this,name,std::bind(&MainWindow::glfw_draw,this),f);
        return true;
    }

    return false;
}

//bool MainWindow::hasFocus() {
//    return m_window == s_focusedWindow;
//}

void MainWindow::glfw_draw() {
    if (m_want_to_close) return;

    if (glfwWindowShouldClose(m_window)) {
        m_want_to_close = true;
        return;
    }

    glfwMakeContextCurrent(m_window);

//    glfwPollEvents();

    double clear_color[4] = {0.125f, 0.125f, 0.125f, 1.00f};
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);

    glClear(GL_COLOR_BUFFER_BIT);

    draw();

    glfwSwapBuffers(m_window);
}

void MainWindow::close_window() {
    m_want_to_close = true;
}


void MainWindow::setName(const std::string & name) {
    m_name = name;
    glfwSetWindowTitle(m_window,m_name.c_str());
}

double MainWindow::getFrequency() {
    auto data = assist::core::helper::Scheduler::getSchedulingData(this);
    if (data) return data->m_desiredEllapsedTime;
    else return 0.0;
}

void MainWindow::setFrequency(double f) {
    auto data = assist::core::helper::Scheduler::getSchedulingData(this);
    if (data) data->m_desiredEllapsedTime = f;
}



}
