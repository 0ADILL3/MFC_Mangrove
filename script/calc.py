data = {
    'r_multimeter': 10e6,
    'r_opamp': 2e6,
    'r_load': 220,
    'r_shunt': 0.1,
    'a': {
        'v_multimeter': 0.48,
        'r_internal': 150e3
    },
    'b': {
        'v_multimeter': 0.81,
        'r_internal': 3.7e6
    },
    'c': {
        'v_multimeter': 0.51,
        'r_internal': 100e3
    },
}

for point in ['a', 'b', 'c']:
    data[point]['v_internal'] = ((data['r_multimeter'] + data[point]['r_internal']) / data['r_multimeter']) * data[point]['v_multimeter']
    print(f'{point}. v_internal ocv: {data[point]['v_internal']:.9f} V')

    data[point]['v_bus_ocv'] = data['r_opamp'] / (data['r_opamp'] + data[point]['r_internal']) * data[point]['v_internal']
    print(f'{point}. v_bus ocv     : {data[point]['v_bus_ocv']:.9f} V')

    data[point]['v_bus_loaded'] = (data['r_load'] + data['r_shunt']) / ((data['r_load'] + data['r_shunt']) + data[point]['r_internal']) * data[point]['v_internal']
    print(f'{point}. v_bus loaded  : {data[point]['v_bus_loaded']:.9f} V')

    data[point]['i_main'] = data[point]['v_bus_loaded'] / (data['r_load'] + data['r_shunt'])
    print(f'{point}. i_main        : {data[point]['i_main']:.9f} A')

    data[point]['v_bus_sc'] = (data['r_shunt'] / (data['r_shunt'] + data[point]['r_internal']) * data[point]['v_internal'])
    print(f'{point}. v_bus sc      : {data[point]['v_bus_sc']:.9f} V')

    data[point]['i_max'] = data[point]['v_bus_sc'] / data['r_shunt']
    print(f'{point}. i_max         : {data[point]['i_max']:.9f} A')

    data[point]['v_load'] = data[point]['i_main'] * data['r_load']
    print(f'{point}. v_load        : {data[point]['v_load']:.9f} V')

    data[point]['v_shunt'] = data[point]['i_main'] * data['r_shunt']
    print(f'{point}. v_shunt       : {data[point]['v_shunt']:.9f} V')