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

namespace assist::pylib {

static bool s_running = false;
static bool s_pause = false;
static std::thread * s_async_thread = NULL;

static PyObject * open_gui(PyObject */*self*/, PyObject */*args*/) {
//    std::cout << "Starting scheduler in python..."  << std::endl;
    if (s_async_thread!=NULL)
        return AssistPython::returnError("The thread scheduler is already started");

    s_running = true;
    s_async_thread = new std::thread([=]() {
        auto backend = assist::core::Context::getRootContext()->internalData().get_or_create<assist::visual::Backend>();
        backend->setBackend(assist::visual::GlfwBackend::getBackend());
//        assist::core::helper::Scheduler::start();

        auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_pylib", 25);
        if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

        while (s_running) {
            if (!s_pause) assist::core::helper::Scheduler::step();
        }
    });

//    while (s_running == false) ;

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

PyObject * assist_stop(PyObject */*self*/, PyObject */*args*/)  {
    if (s_async_thread==NULL)
        return AssistPython::returnError("The thread scheduler is not started");

    s_running = false;
    s_async_thread->join();
    delete s_async_thread;
    s_async_thread = NULL;

    return AssistPython::returnNone();
}

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
//        {"pause",  pause, METH_NOARGS, "Pause scheduler"},
//        {"resume",  resume, METH_NOARGS, "Pause scheduler"},
        {"open_gui",  open_gui, METH_NOARGS, "Open a gui"},
        {"stop",  assist_stop, METH_NOARGS, "Stop thread scheduler."},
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
