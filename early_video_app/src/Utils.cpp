/*******************************************************************************
Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
SPDX-License-Identifier: BSD-3-Clause-Clear

******************************************************************************/

#include "../inc/Utils.h"
#include "../inc/VidcLog.h"

#include <dirent.h>
#include <cerrno>
#include <cstring>

#ifndef major
#define major(dev) ((dev) >> 8)
#endif
#ifndef minor
#define minor(dev) ((dev) & 0xff)
#endif

using namespace early_video_app;

void scanDevDirectory(const std::string& devPath) {
    VIDC_MED("Utils::scanDevDirectory, devPath = %s\n", devPath.c_str());

    DIR* dir = opendir(devPath.c_str());
    if (dir == nullptr) {
        VIDC_ERR("Utils::scanDevDirectory, Error accessing %s: %s\n",
                 devPath.c_str(), strerror(errno));
        return;
    }

    struct dirent* entry = nullptr;

    while ((entry = readdir(dir)) != nullptr) {
        if (!strcmp(entry->d_name, ".") ||
            !strcmp(entry->d_name, "..")) {
            continue;
        }

        std::string filename = entry->d_name;
        std::string fullPath = devPath + "/" + filename;

        struct stat statbuf {};
        if (stat(fullPath.c_str(), &statbuf) != 0) {
            VIDC_ERR("Utils::scanDevDirectory, stat failed for %s: %s\n",
                     fullPath.c_str(), strerror(errno));
            continue;
        }

        if (!S_ISCHR(statbuf.st_mode)) {
            continue;
        }

        VIDC_MED(
            "Utils::scanDevDirectory, device: %s, Major: %u, Minor: %u, "
            "Permissions: %03o\n",
            fullPath.c_str(),
            major(statbuf.st_rdev),
            minor(statbuf.st_rdev),
            statbuf.st_mode & 0777);
    }

    closedir(dir);
}

bool createDirIfNotExists(const std::string& path) {
    struct stat statbuf;
    if (stat(path.c_str(), &statbuf) == 0) {
        return S_ISDIR(statbuf.st_mode);
    }
    size_t pos = path.find_last_of('/');
    if (pos != std::string::npos && pos > 0) {
        if (!createDirIfNotExists(path.substr(0, pos))) {
            return false;
        }
    }
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}
