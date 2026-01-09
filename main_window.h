#ifndef __MAIN_WINDOW_H__   
#define __MAIN_WINDOW_H__

#include <gtkmm/window.h>
#include <gtkmm/button.h>
#include <gtkmm/box.h>

#include <gtkmm/scrolledwindow.h>
#include <gtkmm/textview.h>
#include <gtkmm/textbuffer.h>

#include <glibmm/refptr.h>

#include <memory>
#include "preview_window.h"
#include "camera_info_v4.h"

struct camera_ui {
    Gtk::Button btn;
    std::unique_ptr<PreviewWindow> preview_win;
    camera_info cam_info;
};

class MainWindow : public Gtk::Window {
public:
    MainWindow();

private:
    // void on_open_cam1();
    // void on_open_cam2();

private:
    Gtk::Box box;
    // std::vector<camera_ui> camera_ui_vector;
    std::vector<std::unique_ptr<camera_ui>> camera_ui_vector;

    // Gtk::Button btn1;
    // Gtk::Button btn2;

    Gtk::ScrolledWindow scroll;
    Gtk::TextView text_view;
    Glib::RefPtr<Gtk::TextBuffer> text_buffer;


    // std::unique_ptr<PreviewWindow> win1;
    // std::unique_ptr<PreviewWindow> win2;
};

#endif // __MAIN_WINDOW_H__ 
