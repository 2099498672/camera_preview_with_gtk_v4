#ifndef __V4L2_CAPTURE_IMAGE_H__
#define __V4L2_CAPTURE_IMAGE_H__

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

#include <string>
#include <vector>

#include "log.h"

class v4l2_capture_image {
public:
    v4l2_capture_image(const std::string& path);
    ~v4l2_capture_image();

    bool device_init();
    bool set_format(uint32_t width, uint32_t height, uint32_t pixfmt);
    bool buffer_init(uint32_t buffer_count);
    bool stream_on();
    bool stream_off();

    bool capture_frame(void** data, size_t* len);
    bool capture_frame(std::vector<uint8_t>& out);

private:
    struct buffer {
        void*  start;
        size_t length;
    };

private:
    std::string device_path;
    int fd;

    uint32_t width;
    uint32_t height;
    uint32_t pixelformat;

    std::vector<buffer> buffers;
};

#endif  // __V4L2_CAPTURE_IMAGE_H__
