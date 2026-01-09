#include "main_window.h"
#include <gtkmm/application.h>

int main(int argc, char *argv[])
{
    auto app = Gtk::Application::create(argc, argv, "com.example.camera");

    MainWindow window;

    return app->run(window);
}
