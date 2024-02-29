#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/helper/Scheduler.h>

namespace assist::pylib {

static PyObject * open_glfw_gui(PyObject */*self*/, PyObject */*args*/) {
    if (assist::visual::GlfwBackend::getBackend() == NULL) {
        return AssistPython::returnError("Backend not created");
    }


//    assist::visual::MainWindow::setBackend(assist::visual::GlfwBackend::getBackend());
    assist::core::helper::Scheduler::executeLater([]{
        auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("Assist blueprint", 25);
        if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;
    });

    return AssistPython::returnNone();
}


static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {"open_gui",  open_glfw_gui, METH_NOARGS, "Open a gui"},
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
    AssistPythonModule::initModule();
}

}
