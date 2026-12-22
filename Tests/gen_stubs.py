"""Имитация UHT для тестов: пишет *.generated.h с Super и StaticClass(). Это не UHT."""
import os, re, sys
src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
for root, _, names in os.walk(src):
    for name in names:
        if not name.endswith('.h'): continue
        text = open(os.path.join(root, name), encoding='utf-8').read()
        ident = re.sub(r'\W', '_', name[:-2])
        lines = ['#pragma once', '#undef CURRENT_FILE_ID', f'#define CURRENT_FILE_ID FID_{ident}']
        decl = re.compile(r'^(class|struct)\s+(?:ZEROASH_API\s+)?(\w+)(?:\s+final)?\s*(?::\s*public\s+(\w+)[^{]*)?\{\s*GENERATED_BODY\(\)', re.M)
        for m in decl.finditer(text):
            line = text.count('\n', 0, m.end()) + 1
            kind, cls, base = m.groups()
            body = ''
            if base: body += f'public: typedef {base} Super; '
            if kind == 'class':
                body += f'public: static UClass* StaticClass() {{ static UClass C; C.N = "{cls}"; C.Make = nullptr; return &C; }} private: '
            lines.append(f'#define FID_{ident}_{line}_GENERATED_BODY {body}')
        open(os.path.join(out, name[:-2] + '.generated.h'), 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
