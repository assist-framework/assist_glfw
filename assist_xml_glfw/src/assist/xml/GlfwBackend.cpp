#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/XmlLoader.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/window/ImguiWindow.h>

namespace assist::xml {

namespace XML_GlfwBackend {

    bool load(visual::GlfwBackend * glfw,TreeElement * loaded_xml) {

        auto window_it = glfw->getAllWindows().begin();
        for (auto it=loaded_xml->childs().cbegin();it!=loaded_xml->childs().cend();it++) {
            TreeElement * e = (*it);
            if (e->Value() != std::string("Window")) continue; // e have already processed that

            double freq = 25;
            int x = -1;
            int y = -1;
            int w = -1;
            int h = -1;

            std::string name = std::string("external_window_") + std::to_string((long) glfw);
            size_t ids;

            e->getAttribute("name",name);
            e->getAttribute("frequency",freq);
            e->getAttribute("x",x);
            e->getAttribute("y",y);
            e->getAttribute("w",w);
            e->getAttribute("h",h);
            e->getAttribute("id",ids);

            visual::MainWindow * mw = NULL;
            if (window_it != glfw->getAllWindows().cend()) {
                mw = window_it->first;
                window_it++;
            }

            //OPEN EXTERNAL WINDOW (LATER ==> custom gui cannot yet be associated))
            assist::core::helper::Scheduler::executeLater([glfw,mw,freq,x,y,w,h,name,ids] {
                visual::MainWindow * window = mw;

                if (window==NULL) {
                    window = assist::visual::MainWindow::create<assist::visual::ImguiWindow>(name.c_str(), freq);
                    if (window==NULL) {
                        std::cerr << "Cannot create external glfw window" << std::endl;
                        return;
                    }
                } else {
                    window->setName(name);
                    window->setFrequency(freq);
                }

                if (ids!=0) window->setId(ids);
                if (x!=-1 || y!=-1) window->setPos(std::pair<int,int>(x,y));
                if (w!=-1 || h!=-1) window->setSize(std::pair<int,int>(w,h));
            });
        }

        if (! glfw->getAllWindows().empty()) {
            //never delete first window
            if (window_it == glfw->getAllWindows().cbegin())
                window_it++;

            //destroy ununsed windows
            for(;window_it!=glfw->getAllWindows().cend();window_it++) {
                window_it->first->close_window();
            }
        }

        return true;
    }



    bool save(visual::GlfwBackend * c,TreeElement * currXmlElem) {
        TreeElement * glfw = currXmlElem->createChild("GlfwBackend");

        for (auto it = c->getAllWindows().cbegin();it!=c->getAllWindows().cend();it++) {
            visual::MainWindow* w = it->first;

            TreeElement * component = glfw->createChild("Window");
            component->setAttribute("name", w->getName());
            component->setAttribute("frequency", w->getFrequency());
            component->setAttribute("x", w->getPos().first);
            component->setAttribute("y", w->getPos().second);
            component->setAttribute("w", w->getSize().first);
            component->setAttribute("h", w->getSize().second);
            component->setAttribute("id", w->getId());
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        XMLLoadFactory::add<visual::GlfwBackend>(&load);
        XMLSaveFactory::add<visual::GlfwBackend>(&save);
    }
}

}
