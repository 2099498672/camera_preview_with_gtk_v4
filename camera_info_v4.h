#ifndef __CAMERA_INFO_V4_H__
#define __CAMERA_INFO_V4_H__

#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>

#include <iostream>
#include <string>
#include <vector>

#include "v4l2_capture_image.h"
#include "log.h"

struct video_format_info {
    std::string format;
    std::string format_description;
    unsigned int width_min;
    unsigned int height_min;
    unsigned int width_max;
    unsigned int height_max;
};

struct camera_info {
    std::string device;
    std::string card;
    std::string bus_info;
    bool is_connected;

    std::vector<video_format_info> video_formats;
};


class camera_info_v4 {
public:
    camera_info_v4();
    ~camera_info_v4();

    void get_camera_info();
        std::vector<camera_info> camera_info_vector;

private:
    void check_video_device(const char *dev);
    
    void fourcc_to_string(__u32 fmt, char* out);
    void get_video_fmt(const char *dev);

private:    

};


#endif // __camera_info_v4_H__