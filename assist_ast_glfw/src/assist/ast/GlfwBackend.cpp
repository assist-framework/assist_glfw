#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstParser.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/window/ImguiWindow.h>

namespace assist::ast {

namespace AST_GlfwBackend {

    bool load(visual::GlfwBackend * glfw,AstElement * elmt) {
        auto loaded = elmt->as<AstInternalDataElement>();
        if (!loaded) return false;

        auto window_it = glfw->getAllWindows().begin();
        for (auto e : loaded->getChilds()) {
            if (e->getClassName() != std::string("Window")) continue; // e have already processed that

            double freq = 25;
            bool vsync = false;
            int x = -1;
            int y = -1;
            int w = -1;
            int h = -1;
            float ui_scale = 1.0f;
            bool split_views = false;
            std::string split_layout;
            std::string split_panes;
            std::string tab_style = "auto";

            std::string name = std::string("external_window_") + std::to_string((long) glfw);
            size_t ids = 0;

            if (auto attr = e->getAttribute("name")) attr->readValue(name);
            if (auto attr = e->getAttribute("frequency")) attr->readValue(freq);
            if (auto attr = e->getAttribute("vsync")) attr->readValue(vsync);
            if (auto attr = e->getAttribute("x")) attr->readValue(x);
            if (auto attr = e->getAttribute("y")) attr->readValue(y);
            if (auto attr = e->getAttribute("w")) attr->readValue(w);
            if (auto attr = e->getAttribute("h")) attr->readValue(h);
            if (auto attr = e->getAttribute("ui_scale")) attr->readValue(ui_scale);
            if (auto attr = e->getAttribute("split_views")) attr->readValue(split_views);
            if (auto attr = e->getAttribute("split_layout")) attr->readValue(split_layout);
            if (auto attr = e->getAttribute("split_panes")) attr->readValue(split_panes);
            if (auto attr = e->getAttribute("tab_style")) attr->readValue(tab_style);
            if (auto attr = e->getAttribute("id")) attr->readValue(ids);

            visual::MainWindow * mw = NULL;
            if (window_it != glfw->getAllWindows().cend()) {
                mw = window_it->first;
                window_it++;
            }

            //OPEN EXTERNAL WINDOW (LATER ==> custom gui cannot yet be associated))
            assist::core::helper::Scheduler::executeLater([mw,freq,vsync,x,y,w,h,ui_scale,split_views,split_layout,split_panes,tab_style,name,ids] {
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

                // Old scenes have no "vsync" attribute and remain unthrottled
                // by the display's swap interval by default.
                if (auto * windowBackend = window->getBackend()->getBackend())
                    windowBackend->setVSync(window, vsync);

                if (ids!=0) window->setId(ids);
                window->setUiScale(ui_scale);
                window->setViewSplitEnabled(split_views);
                window->setViewSplitLayout(split_layout);
                window->setViewSplitPanes(split_panes);
                window->setViewTabStyle(tab_style);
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

    bool save(visual::GlfwBackend * c,AstElement * elmt) {
        auto currElem = elmt->as<AstInternalDataElement>();
        if (! currElem) return false;

        auto ast_backend = AstInternalDataElement::create("GlfwBackend");
        currElem->addChild(ast_backend);

        for (auto it = c->getAllWindows().cbegin();it!=c->getAllWindows().cend();it++) {
            visual::MainWindow* w = it->first;

            auto ast_window = AstInternalDataElement::create("Window");
            ast_backend->addChild(ast_window);

            auto name = AstAttribute::create("name");
            name->setValue(w->getName());
            ast_window->addAttribute(name);

            auto frequency = AstAttribute::create("frequency");
            frequency->setValue(w->getFrequency());
            ast_window->addAttribute(frequency);

            auto vsync = AstAttribute::create("vsync");
            vsync->setValue(c->getVSync(w));
            ast_window->addAttribute(vsync);

            auto x = AstAttribute::create("x");
            x->setValue(w->getPos().first);
            ast_window->addAttribute(x);

            auto y = AstAttribute::create("y");
            y->setValue(w->getPos().second);
            ast_window->addAttribute(y);

            auto width = AstAttribute::create("w");
            width->setValue(w->getSize().first);
            ast_window->addAttribute(width);

            auto height = AstAttribute::create("h");
            height->setValue(w->getSize().second);
            ast_window->addAttribute(height);

            // Window-local interface zoom belongs to the GLFW view state next
            // to the native position and size. Old scenes omit the attribute
            // and retain the neutral 1.0 multiplier.
            auto interface_scale = AstAttribute::create("ui_scale");
            interface_scale->setValue(w->getUiScale());
            ast_window->addAttribute(interface_scale);

            // Store the active-view layout in the paired .view file together
            // with the native window geometry. Files written before this
            // attribute keep the historical tabbed layout.
            auto split_views = AstAttribute::create("split_views");
            split_views->setValue(w->viewSplitEnabled());
            ast_window->addAttribute(split_views);

            auto split_layout = AstAttribute::create("split_layout");
            split_layout->setValue(w->viewSplitLayout());
            ast_window->addAttribute(split_layout);

            auto split_panes = AstAttribute::create("split_panes");
            split_panes->setValue(w->viewSplitPanes());
            ast_window->addAttribute(split_panes);

            auto tab_style = AstAttribute::create("tab_style");
            tab_style->setValue(w->viewTabStyle());
            ast_window->addAttribute(tab_style);

            auto id = AstAttribute::create("id");
            id->setValue(w->getId());
            ast_window->addAttribute(id);
        }

        return true;
    }

    static const bool pluginInitialized = []() {
        AstLoadFactory::add<visual::GlfwBackend>(&load);
        AstSaveFactory::add<visual::GlfwBackend>(&save);
        return true;
    }();
}

}
