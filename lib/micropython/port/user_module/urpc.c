/**
 ******************************************************************************
 * @file           urpc.c
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          micropython uRPC module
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

bool uprcEcho(const char *str, uint32_t size, char *str_res);

static mp_obj_t urpc_echo(mp_obj_t str_obj) {
    size_t size;
    const char *str = mp_obj_str_get_data(str_obj, &size);

    if (size > UINT32_MAX) {
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("String too large"));
    }

    // Allocate at least one byte, also for an empty string.
    size_t alloc_size = size > 0 ? size : 1;
    char *str_res = m_new(char, alloc_size);

    bool res = uprcEcho(str, (uint32_t)size, str_res);

    if (!res) {
        m_del(char, str_res, alloc_size);
        mp_raise_msg(&mp_type_RuntimeError,
                     MP_ERROR_TEXT("uRPC request failed"));
    }

    mp_obj_t result = mp_obj_new_str(str_res, size);

    m_del(char, str_res, alloc_size);

    return result;
}

static MP_DEFINE_CONST_FUN_OBJ_1(urpc_echo_obj, urpc_echo);

// Module globals.
static const mp_rom_map_elem_t urpc_module_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_urpc)},
    {MP_ROM_QSTR(MP_QSTR_echo), MP_ROM_PTR(&urpc_echo_obj)},
};

static MP_DEFINE_CONST_DICT(urpc_module_globals, urpc_module_globals_table);

// Module definition.
const mp_obj_module_t urpc_user_cmodule = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&urpc_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_urpc, urpc_user_cmodule);