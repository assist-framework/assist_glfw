#include <GL/glew.h>

#include <ros2/flow/visual/MainWindow.h>
#include <ros2/flow/helper/Scheduler.h>
#include <stdio.h>
#include <GLFW/glfw3.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::visual {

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

        if (! s_main_window) {
            std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
            return NULL;
        }

        glfwSwapInterval(0); // Disable vsync
    }

    return s_main_window;
}

MainWindow::~MainWindow() {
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

    if (glewInit()) {
        std::cerr << "cannot init_glew" << std::endl;
        return false;
    }

    if (init()) {
        ros2::flow::helper::Scheduler::addScheduler(this,name,std::bind(&MainWindow::glfw_draw,this),f);
        return true;
    } else return false;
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

    glfwPollEvents();

    double clear_color[4] = {0.125f, 0.125f, 0.125f, 1.00f};
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);

    glClear(GL_COLOR_BUFFER_BIT);

    draw();

    glfwSwapBuffers(m_window);
}

}
