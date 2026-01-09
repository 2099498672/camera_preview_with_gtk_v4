#include "main_window.h"

MainWindow::MainWindow()
: box(Gtk::ORIENTATION_VERTICAL)
{
    set_title("Main Control Panel");
    set_default_size(300, 200);

    add(box);

    camera_info_v4 info;
    info.get_camera_info();

    bool is_all_disconnected = true;
    for (const auto& cam : info.camera_info_vector) {
        if (cam.is_connected) {
            is_all_disconnected = false;
            break;
        }
    }

    if (info.camera_info_vector.empty() || is_all_disconnected) {
        text_buffer = Gtk::TextBuffer::create();

        text_view.set_buffer(text_buffer);
        text_view.set_editable(false);
        text_view.set_cursor_visible(false);
        text_view.set_wrap_mode(Gtk::WRAP_WORD_CHAR);

        scroll.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
        scroll.add(text_view);
        box.pack_start(scroll, Gtk::PACK_EXPAND_WIDGET);

        text_buffer->set_text("No connected cameras found.");
    } else {
        for (const auto& cam : info.camera_info_vector) {
            if (!cam.is_connected)
                continue;

            auto cam_ui = std::make_unique<camera_ui>();
            cam_ui->cam_info = cam;
            cam_ui->btn.set_label("Open " + cam.device);
            auto* cam_ui_ptr = cam_ui.get();
            cam_ui->btn.signal_clicked().connect(
                [cam_ui_ptr]() {
                    cam_ui_ptr->preview_win.reset();

                    cam_ui_ptr->preview_win =
                        std::make_unique<PreviewWindow>(
                            cam_ui_ptr->cam_info.device);

                    cam_ui_ptr->preview_win->show_all();
                }
            );
            box.pack_start(cam_ui->btn, Gtk::PACK_SHRINK);
            camera_ui_vector.emplace_back(std::move(cam_ui));
        }
    }

    show_all_children();
}
