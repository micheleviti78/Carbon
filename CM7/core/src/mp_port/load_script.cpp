/**
 ******************************************************************************
 * @file           load_script.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          load python script into ram
 ******************************************************************************
 * @attention
 * Copyright (c) 2022-2027 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include <carbon/diag.hpp>
#include <carbon/error.hpp>
#include <carbon/mp_port/load_script.hpp>

#include <printf.h>

#include <sd_diskio.h>

using namespace CARBON;

Result<UniqueBuffer> load_script(const char *filename) {
    DIAG(SYSTEM_DIAG "reading file %s into buffer", filename);
    FIL fs_read;
    UINT byte_read;
    char path[64];

    int len = snprintf(path, sizeof(path), "0:/%s", filename);

    if (len < 0 || static_cast<size_t>(len) >= sizeof(path)) {
        DIAG(MP "filename too long or invalid %s", filename);
        return FileNameNotValid;
    }

    FRESULT fres = f_open(&fs_read, path, FA_READ);

    if (fres != 0) {
        if (fres == FR_NOT_ENABLED) {
            DIAG(MP "SD card not present or not mounted");
            return FileNotFound;
        } else if (fres == FR_NO_FILE) {
            DIAG(MP "file %s not found", path);
            return FileNotFound;
        } else {
            DIAG(MP "error %d opening file %s", fres, path);
            return InternalError;
        }
    } else {
        FSIZE_t file_size = f_size(&fs_read);

        UniqueBuffer buffer(file_size + 1);

        uint8_t *readBuffer = buffer.data();

        if (readBuffer) {
            size_t byte_to_read = file_size;
            uint8_t *head = readBuffer;
            while (byte_to_read > 0) {
                fres = f_read(&fs_read, head, byte_to_read, &byte_read);
                if (fres != 0) {
                    DIAG(MP "error copying file %d", fres);
                    f_close(&fs_read);
                    return InternalError;
                }
                byte_to_read -= byte_read;
                head += byte_read;
            }
            readBuffer[file_size] = 0;
        } else {
            DIAG(MP "allocation failure");
            return InternalError;
        }

        /* Close open files */
        f_close(&fs_read);
        DIAG(SYSTEM_DIAG "file %s closed", path);
        return buffer;
    }
}
