"""drops.comp -> ../include/cwater/shaders.h: one program per pass. Needs glslangValidator: from the Vulkan SDK (VULKAN_SDK), or on the PATH."""
import os, re, subprocess, struct, tempfile
here = os.path.dirname(os.path.abspath(__file__)); src = open(os.path.join(here, 'drops.comp'), encoding='utf-8').read(); n = 1 + max(int(x) for x in re.findall(r'PASS == (\d+)', src))
sdk = os.environ.get('VULKAN_SDK'); tool = os.path.join(sdk, 'Bin' if os.name == 'nt' else 'bin', 'glslangValidator') if sdk else 'glslangValidator'; out = ['// Made by shaders/make.py out of drops.comp: do not edit', '#pragma once', '#include <cstdint>', 'namespace cwater::drops {']
for p in range(n):
    with tempfile.TemporaryDirectory() as t:
        o = os.path.join(t, 'o.spv'); r = subprocess.run([tool, '-V', '--target-env', 'vulkan1.2', '-S', 'comp', f'-DPASS={p}', os.path.join(here, 'drops.comp'), '-o', o], capture_output=True, text=True)
        if r.returncode: raise SystemExit(f'pass {p}: ' + r.stdout[:1500])
        b = open(o, 'rb').read()
    w = struct.unpack(f'<{len(b) // 4}I', b); out.append(f'inline const uint32_t kPass{p}[] = {{' + ','.join(hex(x) for x in w) + '};')
out.append('struct Code { const uint32_t* w; size_t bytes; };'); out.append('inline const Code kCode[] = {' + ', '.join(f'{{kPass{p}, sizeof(kPass{p})}}' for p in range(n)) + '};'); out.append('} // namespace cwater::drops')
open(os.path.join(here, '..', 'include', 'cwater', 'shaders.h'), 'w', newline='\n').write('\n'.join(out) + '\n'); print(n, 'programs')
