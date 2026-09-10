#include <assist/core/model/Context.h>
#include <assist/visual/GlfwBackend.h>

namespace assist::visual {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    auto backend = assist::core::RootContext::getRootContext()->internalData().get_or_create<assist::visual::Backend>();
    backend->setBackend(assist::visual::GlfwBackend::getBackend());
}

}

