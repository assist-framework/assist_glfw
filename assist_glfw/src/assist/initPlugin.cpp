#include <assist/core/model/Context.h>
#include <assist/visual/GlfwBackend.h>

namespace assist::visual {

static void initPlugin(void);
static void initPlugin(void) {
    auto backend = assist::core::RootContext::getRootContext()->internalData().get_or_create<assist::visual::Backend>();
    backend->setBackend(assist::visual::GlfwBackend::getBackend());
}

// Run at shared-library load on MSVC, Apple Clang and GCC alike.
static const bool glfwAutoregistered = []() {
    initPlugin();
    return true;
}();

}

