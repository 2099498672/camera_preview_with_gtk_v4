#ifndef __CAPTURE_WORKER_H__
#define __CAPTURE_WORKER_H__

#include <atomic>
#include <thread>
#include <string>

#include "v4l2_capture_image.h"

class CaptureWorker {
public:
    CaptureWorker(unsigned char* rgb_buf, int w, int h);
    ~CaptureWorker();
    
    void start(const std::string& dev);

    void stop();

    bool frame_ready() const;

    bool is_running() const;

private:
    void run(const std::string& dev);

private:
    std::thread worker;
    std::atomic<bool> running{false};
    std::atomic<bool> frame_ok{false};

    unsigned char* rgb;
    int width;
    int height;
};

#endif // __CAPTURE_WORKER_H__
