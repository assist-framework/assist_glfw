#include <ros2/flow/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>
#include <GLFW/glfw3.h>
#include <ros2/flow/visual/MainWindow.h>

namespace ros2::flow::visual {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    // Setup window
//    glfwSetErrorCallback(error_callback);


    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //initialize main opengl context
    auto mw = MainWindow::get_gl_main_context();

#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#ifdef GLFW_COCOA_RETINA_FRAMEBUFFER
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GL_TRUE);
#endif
#ifdef GLFW_COCOA_GRAPHICS_SWITCHING
    glfwWindowHint(GLFW_COCOA_GRAPHICS_SWITCHING, GL_TRUE);
#endif
#endif

//    ros2::flow::helper::Scheduler::addScheduler(mw,[=]() {
//        glfwMakeContextCurrent(mw);
//        glfwPollEvents();
//    },20);

    ros2::flow::helper::Scheduler::addCleanup(mw,[=]() {
        glfwTerminate();
    });
}

}

