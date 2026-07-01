import os, sys

def file_to_c_array(path, var_name):
    with open(path, 'rb') as f:
        data = f.read()
    lines = [f'// Auto-generated from {os.path.basename(path)} ({len(data)} bytes)']
    lines.append(f'static const unsigned char {var_name}[] = {{')
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        lines.append('    ' + ', '.join(f'0x{b:02x}' for b in chunk) + ',')
    lines.append('};')
    lines.append(f'static const int {var_name}_size = {len(data)};')
    return '\n'.join(lines)

base = r'C:\prj\passwd\passwd-tool'

font_h = file_to_c_array(os.path.join(base, 'assets', 'HarmonyOS_Sans_SC_Regular.ttf'), 'embedded_font_ttf')
with open(os.path.join(base, 'src', 'embedded_font.h'), 'w') as f:
    f.write('#pragma once\n\n')
    f.write(font_h)
print(f'Font header written')

icon_h = file_to_c_array(os.path.join(base, 'assets', 'app.ico'), 'embedded_icon_ico')
with open(os.path.join(base, 'src', 'embedded_icon.h'), 'w') as f:
    f.write('#pragma once\n\n')
    f.write(icon_h)
print(f'Icon header written')
