#ifndef __PREVIEW_WINDOW_H__
#define __PREVIEW_WINDOW_H__

#include <gtkmm/window.h>
#include <gtkmm/drawingarea.h>
#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <cairomm/context.h>
#include "capture_worker.h"

class PreviewWindow : public Gtk::Window {
public:
    PreviewWindow(const std::string& dev);
    ~PreviewWindow() override;

private:
    bool on_draw(const Cairo::RefPtr<Cairo::Context>& cr);
    bool on_timeout();
    bool on_delete_event(GdkEventAny* event) override;

private:
    std::string device;
    Gtk::DrawingArea draw_area;

    unsigned char* rgb_buf;
    CaptureWorker worker;
};

#endif // __PREVIEW_WINDOW_H__
