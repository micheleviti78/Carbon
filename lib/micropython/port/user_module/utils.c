/**
 ******************************************************************************
 * @file           utils.c
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          micropython utility module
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

#include <stdbool.h>
#include <stdint.h>

#include "py/mpconfig.h"

#include "py/misc.h"
#include "py/obj.h"
#include "py/objstr.h"
#include "py/runtime.h"

bool execFile(const char *str);

static mp_obj_t Carbon_ExecFile(mp_obj_t filenameObj) {
    const char *filename = mp_obj_str_get_str(filenameObj);

    return mp_obj_new_bool(execFile(filename));
}

static MP_DEFINE_CONST_FUN_OBJ_1(Carbon_ExecFile_Obj, Carbon_ExecFile);

static const mp_rom_map_elem_t utils_module_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_utils)},
    {MP_ROM_QSTR(MP_QSTR_execFile), MP_ROM_PTR(&Carbon_ExecFile_Obj)},
};

static MP_DEFINE_CONST_DICT(utils_module_globals, utils_module_globals_table);

const mp_obj_module_t utils_user_cmodule = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&utils_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_utils, utils_user_cmodule);