#include "preview_window.h"
#include <glibmm/main.h>

#define CAM_W 640
#define CAM_H 480

PreviewWindow::PreviewWindow(const std::string& dev)
: device(dev),
  rgb_buf(new unsigned char[CAM_W * CAM_H * 4]),
  worker(rgb_buf, CAM_W, CAM_H)
{
    set_title("Preview " + device);
    set_default_size(CAM_W, CAM_H);

    add(draw_area);

    draw_area.signal_draw().connect(
        sigc::mem_fun(*this, &PreviewWindow::on_draw));

    worker.start(device);

    Glib::signal_timeout().connect(
        sigc::mem_fun(*this, &PreviewWindow::on_timeout), 33);
}

PreviewWindow::~PreviewWindow()
{
    worker.stop();
    delete[] rgb_buf;
}

bool PreviewWindow::on_draw(const Cairo::RefPtr<Cairo::Context>& cr)
{
    if (!worker.frame_ready())
        return true;

    auto surface = Cairo::ImageSurface::create(
        rgb_buf,
        Cairo::FORMAT_RGB24,
        CAM_W,
        CAM_H,
        CAM_W * 4);

    cr->set_source(surface, 0, 0);
    cr->paint();

    return true;
}

bool PreviewWindow::on_timeout()
{
    draw_area.queue_draw();
    return true;
}

bool PreviewWindow::on_delete_event(GdkEventAny* event)
{
    worker.stop();
    return false;
}
