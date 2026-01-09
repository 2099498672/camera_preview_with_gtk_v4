#include "v4l2_capture_image.h"

v4l2_capture_image::v4l2_capture_image(const std::string& path)
    : device_path(path),
      fd(-1),
      width(0),
      height(0),
      pixelformat(0) {
}

v4l2_capture_image::~v4l2_capture_image() {
    stream_off();

    for (auto& buf : buffers) {
        if (buf.start) {
            munmap(buf.start, buf.length);
        }
    }

    if (fd >= 0) {
        close(fd);
    }
}

bool v4l2_capture_image::device_init() {
    fd = open(device_path.c_str(), O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        pr_err("open %s failed: %s",
               device_path.c_str(), strerror(errno));
        return false;
    }

    pr_info("open %s success", device_path.c_str());
    return true;
}

bool v4l2_capture_image::set_format(uint32_t w,
                                    uint32_t h,
                                    uint32_t pixfmt) {
    struct v4l2_format fmt{};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    fmt.fmt.pix_mp.width = w;
    fmt.fmt.pix_mp.height = h;
    fmt.fmt.pix_mp.pixelformat = pixfmt;
    fmt.fmt.pix_mp.num_planes = 1;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        pr_err("VIDIOC_S_FMT failed: %s", strerror(errno));
        return false;
    }

    width = fmt.fmt.pix_mp.width;
    height = fmt.fmt.pix_mp.height;
    pixelformat = fmt.fmt.pix_mp.pixelformat;

    pr_info("set format %ux%u, fourcc=%.4s",
            width, height,
            (char*)&pixelformat);

    return true;
}

bool v4l2_capture_image::buffer_init(uint32_t buffer_count) {
    struct v4l2_requestbuffers req{};
    req.count = buffer_count;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        pr_err("VIDIOC_REQBUFS failed: %s", strerror(errno));
        return false;
    }

    buffers.resize(req.count);

    for (uint32_t i = 0; i < req.count; i++) {
        struct v4l2_buffer buf{};
        struct v4l2_plane planes[1]{};

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        buf.length = 1;
        buf.m.planes = planes;

        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
            pr_err("VIDIOC_QUERYBUF failed");
            return false;
        }

        buffers[i].length = buf.m.planes[0].length;
        buffers[i].start = mmap(nullptr,
                                 buffers[i].length,
                                 PROT_READ | PROT_WRITE,
                                 MAP_SHARED,
                                 fd,
                                 buf.m.planes[0].m.mem_offset);

        if (buffers[i].start == MAP_FAILED) {
            pr_err("mmap failed");
            return false;
        }

        if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            pr_err("VIDIOC_QBUF failed");
            return false;
        }
    }

    pr_info("buffer init success, count=%zu", buffers.size());
    return true;
}

bool v4l2_capture_image::stream_on() {
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (ioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        pr_err("VIDIOC_STREAMON failed");
        return false;
    }
    return true;
}

bool v4l2_capture_image::stream_off() {
    if (fd < 0) return true;
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    ioctl(fd, VIDIOC_STREAMOFF, &type);
    return true;
}

bool v4l2_capture_image::capture_frame(void** data, size_t* len) {
    struct v4l2_buffer buf{};
    struct v4l2_plane planes[1]{};

    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.length = 1;
    buf.m.planes = planes;

    if (ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
        if (errno != EAGAIN)
            pr_err("VIDIOC_DQBUF failed");
        return false;
    }

    *data = buffers[buf.index].start;
    *len  = buf.m.planes[0].bytesused;

    // ioctl(fd, VIDIOC_QBUF, &buf);
    if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
        pr_err("VIDIOC_QBUF failed");
        return false;
    }
    return true;
}


bool v4l2_capture_image::capture_frame(std::vector<uint8_t>& out)
{
    struct v4l2_buffer buf{};
    struct v4l2_plane planes[1]{};

    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.length = 1;
    buf.m.planes = planes;

    if (ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
        if (errno != EAGAIN)
            pr_err("VIDIOC_DQBUF failed");
        return false;
    }

    size_t size = buf.m.planes[0].bytesused;
    out.resize(size);
    memcpy(out.data(), buffers[buf.index].start, size);

    if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
        pr_err("VIDIOC_QBUF failed");
        return false;
    }

    return true;
}
