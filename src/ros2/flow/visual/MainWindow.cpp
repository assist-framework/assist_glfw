#include <GL/glew.h>

#include <ros2/flow/visual/MainWindow.h>
#include <ros2/flow/helper/Scheduler.h>
#include <stdio.h>
#include <GLFW/glfw3.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::visual {

//extern GLenum init_glew();



//void MainWindow::update() {
//    glfwMakeContextCurrent(get_gl_main_context());

//    // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
//    // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application.
//    // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application.
//    // Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
//    glfwPollEvents();

//    auto windows_list = MainWindow::getWindows();
//    for (auto it=windows_list.begin();it!=windows_list.end();it++) {
//        if (glfwWindowShouldClose((*it)->m_window)) {
//            delete (*it);
//        } else {
//            (*it)->glfw_draw();
//        }
//    }
//}

MainWindow::~MainWindow() {
//    auto it = getWindows().find(this);
//    if (it==getWindows().cend()) return;

//    getWindows().erase(this);

    ros2::flow::helper::Scheduler::removeScheduler(this);

    if (m_window)
        glfwDestroyWindow(m_window);

    if (m_closeOnQuit)
        ros2::flow::helper::Scheduler::stop();
}

bool MainWindow::glfw_init(const char * name, bool closeOnQuit,double f) {
    m_closeOnQuit = closeOnQuit;
    m_name = name;
    //share opengl context
    m_window = glfwCreateWindow(1280, 720, name, NULL, get_gl_main_context());

    if (!m_window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return false;
    }
    glfwMakeContextCurrent(m_window);

    if (! init()) return false;

    if (glewInit()) {
        std::cerr << "cannot init_glew" << std::endl;
        return false;
    }

    ros2::flow::helper::Scheduler::addScheduler(this,std::bind(&MainWindow::draw,this),f);

    return true;
}

void MainWindow::setFrequency(double f) {
    auto data = ros2::flow::helper::Scheduler::getSchedulingData(this);
    data.m_desiredEllapsedTime = f;
}

void MainWindow::glfw_draw() {
    if (glfwWindowShouldClose(m_window)) {
        delete this;
        return;
    }

    glfwMakeContextCurrent(m_window);

    draw();

    glfwSwapBuffers(m_window);
}

//std::set<MainWindow*> & MainWindow::getWindows() {
//    static std::set<MainWindow*> s_windows;
//    return s_windows;
//}

}
