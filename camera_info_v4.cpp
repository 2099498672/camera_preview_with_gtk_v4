#include "camera_info_v4.h"

camera_info_v4::camera_info_v4() {
    
}

camera_info_v4::~camera_info_v4() {
    
}

void camera_info_v4::get_camera_info() {
    DIR *dir = opendir("/dev");
    if (!dir) {
        pr_err("Failed to open /dev directory : %s", strerror(errno));
        return;
    }

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (strncmp(ent->d_name, "video", 5) == 0) {
            if (!isdigit(ent->d_name[5]))
                continue;

            char path[128];
            snprintf(path, sizeof(path), "/dev/%s", ent->d_name);
            check_video_device(path);
        }
    }
    closedir(dir);
}

void camera_info_v4::fourcc_to_string(__u32 fmt, char* out)
{
    out[0] = fmt & 0xff;
    out[1] = (fmt >> 8) & 0xff;
    out[2] = (fmt >> 16) & 0xff;
    out[3] = (fmt >> 24) & 0xff;
    out[4] = '\0';
}

void camera_info_v4::get_video_fmt(const char *dev) {
    int fd = open(dev, O_RDWR);
    if (fd < 0) {
        pr_err("open %s failed: %s", dev, strerror(errno));
        return;
    }

    struct v4l2_fmtdesc fmtdesc;
    memset(&fmtdesc, 0, sizeof(fmtdesc));
    fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;

    for (fmtdesc.index = 0;
         ioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) == 0;
         fmtdesc.index++) {
        
        // video fmt
        video_format_info info; 

        char fourcc[5];
        fourcc_to_string(fmtdesc.pixelformat, fourcc);

        // video fmt
        info.format = std::string(fourcc);
        info.format_description = std::string((char*)fmtdesc.description);
        pr_info("Pixel Format: %s (%s)",
                fourcc, fmtdesc.description);
        
        struct v4l2_frmsizeenum fsize;
        memset(&fsize, 0, sizeof(fsize));
        fsize.pixel_format = fmtdesc.pixelformat;

        for (fsize.index = 0;
             ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &fsize) == 0;
             fsize.index++) {

            if (fsize.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
                // pr_info("        %ux%u",
                //         fsize.discrete.width,
                //         fsize.discrete.height);
            } else if (fsize.type == V4L2_FRMSIZE_TYPE_STEPWISE ||
                       fsize.type == V4L2_FRMSIZE_TYPE_CONTINUOUS) {
                pr_info("        min: %ux%u  max: %ux%u",
                        fsize.stepwise.min_width,
                        fsize.stepwise.min_height,
                        fsize.stepwise.max_width,
                        fsize.stepwise.max_height);

                // info.width_min  = fsize.stepwise.min_width;
                // info.height_min = fsize.stepwise.min_height;
                // info.width_max  = fsize.stepwise.max_width;
                // info.height_max = fsize.stepwise.max_height;
            }
        }
    }

    close(fd);
    return;    
}

void camera_info_v4::check_video_device(const char *dev) {
    int fd = open(dev, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        // pr_err("Failed to open device %s : %s", dev, strerror(errno));
        return;
    }


    struct v4l2_capability cap;
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        close(fd);
        return;
    }
    std::string card = reinterpret_cast<const char*>(cap.card);
    // if (card !=  "rkisp_mainpath" && card != "rkisp_selfpath") {
    //     close(fd);
    //     return;
    // }
    // if (card !=  "rkisp_mainpath") {
    //     // pr_err("Device %s: Not rkisp_mainpath device. ret = %s", dev, cap.card);
    //     close(fd);
    //     return;
    // }
    if (card !=  "rkisp_selfpath") {
        // pr_err("Device %s: Not rkisp_mainpath device. ret = %s", dev, cap.card);
        close(fd);
        return;
    }


    int is_capture =
        (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) ||
        (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE);
    if (!is_capture) {
        // pr_err("Device %s: Not a video capture device.", dev);
        close(fd);
        return;
    }
    close(fd);

    pr_info("\n\n=============== Checking device: %s ===============", dev);
    pr_info("Card: %s", cap.card);
    pr_info("Bus info: %s", cap.bus_info);

    get_video_fmt(dev);

    camera_info info;
    info.device = std::string(dev);
    info.card   = std::string((char*)cap.card);
    info.bus_info = std::string((char*)cap.bus_info);


    v4l2_capture_image cap_(dev);
    if (!cap_.device_init())  return;
    if (!cap_.set_format(640, 480, V4L2_PIX_FMT_UYVY)) return;
    if (!cap_.buffer_init(4)) return;
    if (!cap_.stream_on()) {
        pr_info("stream on failed");
        info.is_connected = false;
    } else {
        pr_info("stream on success");
        info.is_connected = true;
    }
    camera_info_vector.push_back(info);
}