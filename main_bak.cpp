#include <gtk/gtk.h>
#include <thread>
#include <atomic>
#include <cstring>

#include "camera_info.h"
#include "v4l2_capture_image.h"

#define CAM_W 1280
#define CAM_H 720

// ---------------- 全局资源 ----------------
static unsigned char* g_rgb_buf = nullptr;
static std::atomic<bool> g_frame_ready{false};
static std::atomic<bool> g_exit_flag{false};

// ---------------- UYVY -> RGBX ----------------
static inline unsigned char clamp(int v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

static void uyvy_to_rgb(unsigned char *src,
                        unsigned char *dst,
                        int width,
                        int height)
{
    int i, j = 0;
    int frame_size = width * height * 2;

    for (i = 0; i < frame_size; i += 4) {
        int u  = src[i + 0] - 128;
        int y0 = src[i + 1];
        int v  = src[i + 2] - 128;
        int y1 = src[i + 3];

        int r, g, b;

        r = y0 + 1.402 * v;
        g = y0 - 0.344 * u - 0.714 * v;
        b = y0 + 1.772 * u;
        dst[j++] = clamp(r);
        dst[j++] = clamp(g);
        dst[j++] = clamp(b);
        dst[j++] = 0xff;

        r = y1 + 1.402 * v;
        g = y1 - 0.344 * u - 0.714 * v;
        b = y1 + 1.772 * u;
        dst[j++] = clamp(r);
        dst[j++] = clamp(g);
        dst[j++] = clamp(b);
        dst[j++] = 0xff;
    }
}

static void capture_thread()
{
    v4l2_capture_image cap("/dev/video51");

    if (!cap.device_init()) return;
    if (!cap.set_format(CAM_W, CAM_H, V4L2_PIX_FMT_UYVY)) return;
    if (!cap.buffer_init(4)) return;
    if (!cap.stream_on()) return;

    while (!g_exit_flag.load()) {
        void* data;
        size_t len;

        if (cap.capture_frame(&data, &len)) {
            uyvy_to_rgb(
                (unsigned char*)data,
                g_rgb_buf,
                CAM_W,
                CAM_H
            );
            g_frame_ready.store(true, std::memory_order_release);
        }
    }
}

static gboolean on_draw(GtkWidget *widget, cairo_t *cr, gpointer)
{
    if (!g_frame_ready.load(std::memory_order_acquire))
        return FALSE;

    cairo_surface_t *surface =
        cairo_image_surface_create_for_data(
            g_rgb_buf,
            CAIRO_FORMAT_RGB24,
            CAM_W,
            CAM_H,
            CAM_W * 4
        );

    cairo_set_source_surface(cr, surface, 0, 0);
    cairo_paint(cr);
    cairo_surface_destroy(surface);

    return FALSE;
}

static gboolean refresh_ui(gpointer widget)
{
    gtk_widget_queue_draw(GTK_WIDGET(widget));
    return TRUE;
}

static void on_window_destroy(GtkWidget* widget, gpointer)
{
    g_exit_flag.store(true);
    gtk_main_quit();
}

// ---------------- main ----------------
int main(int argc, char *argv[])
{
    camera_info info("/dev/video51");
    info.get_camera_info();
    info.printf_camera_info();

    camera_info info2("/dev/video52");
    info2.get_camera_info();
    info2.printf_camera_info();

    gtk_init(&argc, &argv);

    g_rgb_buf = new unsigned char[CAM_W * CAM_H * 4];
    memset(g_rgb_buf, 0, CAM_W * CAM_H * 4);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "V4L2 UYVY Preview");
    gtk_window_set_default_size(GTK_WINDOW(window), CAM_W, CAM_H);

    GtkWidget *area = gtk_drawing_area_new();
    gtk_widget_set_size_request(area, CAM_W, CAM_H);
    gtk_container_add(GTK_CONTAINER(window), area);

    g_signal_connect(window, "destroy", G_CALLBACK(on_window_destroy), NULL);
    g_signal_connect(area, "draw", G_CALLBACK(on_draw), NULL);

    std::thread th(capture_thread);

    g_timeout_add(33, refresh_ui, area); 

    gtk_widget_show_all(window);
    gtk_main();

    th.join();

    delete[] g_rgb_buf;

    return 0;
}
