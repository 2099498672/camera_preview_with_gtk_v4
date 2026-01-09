#include "capture_worker.h"
#include <cstring>

static inline unsigned char clamp(int v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

// TODO : rga acceleration
static void uyvy_to_rgb(unsigned char *src,
                        unsigned char *dst,
                        int width,
                        int height)
{
    int frame_size = width * height * 2;
    int j = 0;

    for (int i = 0; i < frame_size; i += 4) {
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

CaptureWorker::CaptureWorker(unsigned char* buf, int w, int h)
    : rgb(buf), width(w), height(h)
{
}

CaptureWorker::~CaptureWorker()
{
    stop();
}

bool CaptureWorker::is_running() const
{
    return running.load();
}

bool CaptureWorker::frame_ready() const
{
    return frame_ok.load(std::memory_order_acquire);
}

void CaptureWorker::start(const std::string& dev)
{
    if (running)
        return;

    running = true;
    frame_ok = false;

    worker = std::thread(&CaptureWorker::run, this, dev);
}

void CaptureWorker::stop()
{
    running = false;

    if (worker.joinable()) {
        pr_info("Waiting for capture worker to stop...");
        worker.join();
    }
    pr_info("Capture worker stopped.");
}

void CaptureWorker::run(const std::string& dev)
{
    v4l2_capture_image cap(dev);

    if (!cap.device_init())        { running = false; return; }
    if (!cap.set_format(width, height, V4L2_PIX_FMT_UYVY))
                                   { running = false; return; }
    if (!cap.buffer_init(4))       { running = false; return; }
    if (!cap.stream_on())          { running = false; return; }

    while (running) {
        void* data;
        size_t len;

        if (cap.capture_frame(&data, &len)) {
            uyvy_to_rgb(
                static_cast<unsigned char*>(data),
                rgb,
                width,
                height
            );
            frame_ok.store(true, std::memory_order_release);
        }
    }
}
