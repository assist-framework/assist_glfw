#include <ros2/flow/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>
#include <GLFW/glfw3.h>
#include <ros2/flow/visual/MainWindow.h>

namespace ros2::flow::visual {

//Never delete this context
GLFWwindow* s_main_window = NULL;

GLFWwindow* get_gl_main_context() { return s_main_window; }

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    // Setup window
//    glfwSetErrorCallback(error_callback);

    if (!glfwInit())
        return ;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_VISIBLE, false);

    s_main_window = glfwCreateWindow(800, 600, "main context", NULL, NULL);

    if (! s_main_window) {
        std::cerr << "CANNOT CREATE OPENGL MAIN CONTEXT !!!!" << std::endl;
        return;
    }

    glfwSwapInterval(0); // Disable vsync

    glfwWindowHint(GLFW_VISIBLE, true);

#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#ifdef GLFW_COCOA_RETINA_FRAMEBUFFER
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GL_TRUE);
#endif
#ifdef GLFW_COCOA_GRAPHICS_SWITCHING
    glfwWindowHint(GLFW_COCOA_GRAPHICS_SWITCHING, GL_TRUE);
#endif
#endif

//    ros2::flow::helper::Scheduler::addScheduler(get_gl_main_context(),[=]() {
//        glfwMakeContextCurrent(s_main_window);
//       glfwPollEvents();
//    },10);


    ros2::flow::helper::Scheduler::addCleanup(get_gl_main_context(),[=]() {
        glfwTerminate();
    });
}

}

