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
        it->second->setSize(width,height);
        it->second->window_size_callback(width,height);
    }
}

static void s_window_pos_callback(GLFWwindow* window, int xpos, int ypos) {
    auto it=s_callback_windows.find(window);
    if (it!=s_callback_windows.cend()) {
        it->second->setPos(xpos,ypos);
        it->second->window_pos_callback(xpos,ypos);
    }
}

std::map<GLFWwindow*, MainWindow*> & MainWindow::getMainWindows() {
    return s_callback_windows;
}

int MainWindow::getPosX() { return m_pos_x; }

int MainWindow::getPosY() { return m_pos_y; }

int MainWindow::getSizeW() { return m_size_w; }

int MainWindow::getSizeH() { return m_size_h; }

void MainWindow::setPos(int x,int y) {
    m_pos_x = x;
    m_pos_y = y;
}

void MainWindow::setSize(int w,int h) {
    m_size_w = w;
    m_size_h = h;
}

void MainWindow::setPosX(int x) {
    m_pos_x = x;
    glfwSetWindowPos(m_window, m_pos_x, m_pos_y);
}

void MainWindow::setPosY(int y) {
    m_pos_y = y;
    glfwSetWindowPos(m_window, m_pos_x, m_pos_y);
}

void MainWindow::setSizeW(int w) {
    m_size_w = w;
    glfwSetWindowSize(m_window, m_size_w, m_size_h);
}

void MainWindow::setSizeH(int h) {
    m_size_h = h;
    glfwSetWindowSize(m_window, m_size_w, m_size_h);
}

void MainWindow::setupCallback(MainWindow * mw,double f) {
    s_callback_windows[mw->m_window] = mw;
    glfwSetMouseButtonCallback(mw->m_window, &s_mouse_button_callback);
    glfwSetCursorPosCallback(mw->m_window, &s_cursor_position_callback);
    glfwSetScrollCallback(mw->m_window, &s_scroll_callback);
    glfwSetCursorEnterCallback(mw->m_window, &s_cursor_enter_callback);
    glfwSetKeyCallback(mw->m_window, &s_key_callback);
    glfwSetCharCallback(mw->m_window, &s_character_callback);
    glfwSetWindowPosCallback(mw->m_window, &s_window_pos_callback);
    glfwSetWindowSizeCallback(mw->m_window, &s_window_size_callback);

//    int width, height;
//    glfwSetWindowPos(mw->m_window, 100, 100);

//    mw->window_size_callback(width,height);
//    mw->m_window->m_frequency = f;
    glfwGetWindowPos(mw->m_window, &mw->m_pos_x, &mw->m_pos_y);
    glfwGetWindowSize(mw->m_window, &mw->m_size_w, &mw->m_size_h);

    assist::core::helper::Scheduler::addScheduler(mw,mw->getName().c_str(),
                                                  std::bind(&MainWindow::glfw_draw,mw),f);
}



void MainWindow::setupCallback(MainWindow * mw,double f,unsigned x,unsigned y,unsigned w,unsigned h) {
    mw->setPos(x,y);
    mw->setSize(w,h);

    glfwSetWindowPos(mw->m_window, mw->m_pos_x, mw->m_pos_y);
    glfwSetWindowSize(mw->m_window, mw->m_size_w, mw->m_size_h);

    setupCallback(mw,f);
}

void MainWindow::setupCallback(MainWindow * mw,double f,unsigned w,unsigned h) {
    mw->setSize(w,h);

    glfwSetWindowSize(mw->m_window, mw->m_size_w, mw->m_size_h);

    setupCallback(mw,f);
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

            std::set<MainWindow*> toDelete;
            for(auto it=s_callback_windows.cbegin();it!=s_callback_windows.cend();it++) {
                if (it->second->m_want_to_close) {
                    toDelete.insert(it->second);
                    assist::core::helper::Scheduler::removeScheduler(it->second);
                    glfwDestroyWindow(it->first);

                }
            }

            for (auto it=toDelete.begin();it!=toDelete.end();it++) {
                s_callback_windows.erase((*it)->m_window);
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

bool MainWindow::glfw_init(bool closeOnQuit) {
    m_closeOnQuit = closeOnQuit;
//    m_name = name;
    //share opengl context
    m_window = glfwCreateWindow(1280, 720, m_name.c_str(), NULL, get_gl_main_context());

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

    return init();
}

//bool MainWindow::hasFocus() {
//    return m_window == s_focusedWindow;
//}

void MainWindow::glfw_draw() {
    if (m_want_to_close) return;

    if (glfwWindowShouldClose(m_window)) {
        close_window();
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
    assist::core::helper::Scheduler::removeScheduler(this);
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
