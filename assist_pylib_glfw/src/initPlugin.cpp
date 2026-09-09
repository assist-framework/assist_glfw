#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/helper/Scheduler.h>
#include <thread>
#include <dlfcn.h>
#include <GLFW/glfw3.h>

namespace assist::pylib {

//static bool s_running = false;
//static bool s_pause = false;
//static std::thread * s_async_thread = NULL;

static PyObject * create_window(PyObject */*self*/, PyObject */*args*/) {
    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_pylib", 25);
    if (window_glfw==NULL) return AssistPython::returnError("Cannot create glfw window");

    return AssistPython::makePyPtr(window_glfw);
}

static PyObject * create_headless_window(PyObject*, PyObject*) {
    auto* window = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_pylib_headless", 25);
    if (!window) return AssistPython::returnError("Cannot create glfw window");
    window->setSize({1280, 720});
    glfwHideWindow(assist::visual::GlfwBackend::getGLFWWindow(window));
    return AssistPython::makePyPtr(window);
}

static PyObject * render(PyObject*, PyObject* args) {
    auto parsed = AssistPython::parseArguments<assist::visual::MainWindow>(args);
    if (!parsed->isValid()) return AssistPython::returnError(parsed->error());
    assist::visual::GlfwBackend::renderOnce(parsed->get<0>());
    return AssistPython::returnNone();
}

static PyObject * save_bmp(PyObject*, PyObject* args) {
    auto parsed = AssistPython::parseArguments<assist::visual::MainWindow, std::string>(args);
    if (!parsed->isValid()) return AssistPython::returnError(parsed->error());
    if (!assist::visual::GlfwBackend::saveBMP(parsed->get<0>(), *parsed->get<1>(),true))
        return AssistPython::returnError("Cannot save BMP");
    return AssistPython::returnNone();
}

//static PyObject * open_glfw_window(PyObject */*self*/, PyObject */*args*/) {
//    if (assist::visual::MainWindow::getBackend() == NULL) return AssistPython::returnError("Error you must first initialize glfw");

//    assist::core::helper::Scheduler::executeLater([]{
//        if (assist::visual::GlfwBackend::getBackend()->getNbMainWindows() == 0) {
//            auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("Assist blueprint", 25);
//            if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;
//        }
//    });

//    return AssistPython::returnNone();
//}

//PyObject * assist_stop(PyObject */*self*/, PyObject */*args*/)  {
//    if (s_async_thread==NULL)
//        return AssistPython::returnError("The thread scheduler is not started");

//    s_running = false;
//    s_async_thread->join();
//    delete s_async_thread;
//    s_async_thread = NULL;

//    return AssistPython::returnNone();
//}

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {"create_window",  create_window, METH_NOARGS, "Open a gui"},
        {"create_headless_window", create_headless_window, METH_NOARGS, "Create a hidden render window."},
        {"render", render, METH_VARARGS, "Render one frame."},
        {"save_bmp", save_bmp, METH_VARARGS, "Save the current framebuffer as BMP."},
        {NULL, NULL, 0, NULL}        /* Sentinel */
    };

    static struct PyModuleDef libassist_pylib_glfw_Module = {
        PyModuleDef_HEAD_INIT,
        "pylib_glfw",   /* name of module */
        NULL, /* module documentation, may be NULL */
        -1,       /* size of per-interpreter state of the module,
                     or -1 if the module keeps state in global variables. */
        module_commands,
        NULL,
        NULL,
        NULL,
        NULL
    };

    return &libassist_pylib_glfw_Module;
}

PyMODINIT_FUNC PyInit_libassist_pylib_glfw(void) {
    static PyObject* m_assistObject = NULL;
    if (m_assistObject == NULL) m_assistObject = PyModule_Create(getModule());
    return m_assistObject;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AssistPythonModule::make_module_available(PyInit_libassist_pylib_glfw());
}

}
