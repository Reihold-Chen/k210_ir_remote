#include "obj.h"
#include "IR_remote_gree.h"

STATIC mp_obj_t hello()
{
    mp_printf(&mp_plat_print, "hello from my_lib");
    return mp_const_none;
}

STATIC mp_obj_type_t send_gree_on()
{
    ir_send_gree_on();
    return mp_const_none;
}

//  MP_DEFINE_CONST_FUN_OBJ_0(obj_name, fun_name)
MP_DEFINE_CONST_FUN_OBJ_0(my_lib_func_hello_obj, hello);

STATIC const mp_map_elem_t my_lib_globals_table[] = {
    {MP_OBJ_NEW_QSTR(MP_QSTR___name__), MP_OBJ_NEW_QSTR(MP_QSTR_my_lib)},
    {MP_OBJ_NEW_QSTR(MP_QSTR_hello), (mp_obj_t)&my_lib_func_hello_obj},
    {MP_ROM_QSTR(MP_QSTR_A), MP_ROM_PTR(&my_lib_A_type)}, // 注册红外遥控类

};

/*
将my_lib_globals_table这个键值对变成MaixPy层面
能理解的dict对象（mp_map_elem_t只是C层面能理解）
mp_module_my_lib_globals_dict, 这个对象也被上一步中定义模块的时候使用
*/
STATIC MP_DEFINE_CONST_DICT(
    mp_module_my_lib_globals_dict,
    my_lib_globals_table);

/*
    这里my_lib_module是定义的my_lib模块对象,
    mp_type_module表明是一个模块，
    mp_module_my_lib_globals_dict是模块的全局变量和函数，
    是一个dict对象，有我们自己定义， 现在还没定义
*/

// const mp_obj_dict_t  mp_module_my_lib_globals_dict;

const mp_obj_module_t my_lib_module = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&mp_module_my_lib_globals_dict,
};

// 注册模块 module, MODULE_MY_LIB_ENABLED 在mpconfigport.h中宏定义
MP_REGISTER_MODULE(MP_QSTR_my_lib, my_lib_module, MODULE_MY_LIB_ENABLED);
