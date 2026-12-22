"""Структурные проверки под UHT и архитектуру. Не заменяет UHT."""
import glob, os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'Source', 'ZeroAsh')
bad, names, props = [], {}, 0
files = sorted(glob.glob(SRC + '/**/*.h', recursive=True) + glob.glob(SRC + '/**/*.cpp', recursive=True))
known = {os.path.relpath(f, SRC).replace(os.sep, '/') for f in files}
base = {}
for f in files:
    rel = os.path.relpath(f, SRC).replace(os.sep, '/')
    raw = open(f, encoding='utf-8').read()
    t = re.sub(r'/\*.*?\*/', '', re.sub(r'//[^\n]*', '', raw), flags=re.S)
    inc = re.findall(r'#include "([^"]+)"', t)
    err = lambda m: bad.append(f'{rel}: {m}')
    folder = rel.split('/')[0]
    base.setdefault(os.path.basename(f), []).append(rel)
    for i in inc:
        top = i.split('/')[0]
        if top in ('Core', 'Gameplay', 'AI', 'UI') and i in known or (i.split('/')[0] in ('Gameplay', 'UI')):
            if i not in known: err(f'нет файла {i}')
            if top != 'Core' and top != folder: err(f'запрещённая зависимость {i}')
            if folder == 'Core' and top != 'Core': err(f'Core зависит от {i}')
        elif top == 'Core': err(f'нет файла {i}')
    if re.search(r'TEXT\("[^"]*[А-Яа-яЁё]', t) and not re.search(r'UE_LOG', t): err('русский текст в коде')
    if re.search(r'FText::FromString\(|NSLOCTEXT|LOCTEXT|INVTEXT', t): err('текст UI не из String Table')
    if re.search(r'UnrealEd|Editor\.h', t): err('editor-only')
    if t.count('{') != t.count('}'): err('скобки')
    if rel.endswith('.cpp'):
        if inc[0] != rel[:-4] + '.h': err('первым должен идти свой заголовок')
        continue
    if not raw.startswith('#pragma once'): err('нет #pragma once')
    if inc[0] != 'CoreMinimal.h': err('первым должен идти CoreMinimal.h')
    macros = re.findall(r'^(USTRUCT|UCLASS|UINTERFACE)\(', t, re.M)
    uht = macros or re.search(r'^UENUM\(', t, re.M) or 'DECLARE_DYNAMIC' in t
    gen = os.path.basename(f)[:-2] + '.generated.h'
    if uht and inc[-1] != gen: err('generated.h должен быть последним')
    if not uht and gen in inc: err('generated.h без макросов UHT')
    if t.count('GENERATED_BODY()') != len(macros) + macros.count('UINTERFACE'): err('число GENERATED_BODY')
    if re.search(r'^UENUM[^\n]*\n(?!enum class \w+ : uint8)', t, re.M): err('UENUM не uint8')
    for spec, decl in re.findall(r'UPROPERTY\(((?:[^()]|\([^()]*\))*)\)\s*\n\s*([^\n]+)', t):
        props += 1
        if 'Category' not in spec and spec.strip() not in ('', 'Transient') and 'BindWidget' not in spec: err(f'нет Category: {decl}')
        if 'private' in spec: err('private')
        if re.match(r'(float|bool|int32|double|E[A-Z]\w+) \w+;', decl): err(f'не инициализировано: {decl}')
        if re.match(r'(?:class )?[UA][A-Z]\w+\s*\*', decl): err(f'сырой указатель: {decl}')
        if 'BlueprintReadOnly' in spec or 'BlueprintReadWrite' in spec:
            before = t[:t.index(decl)]
            acc = re.findall(r'^(public|protected|private):', before[before.rfind('GENERATED_BODY()'):], re.M)
            if acc and acc[-1] == 'private': err(f'Blueprint-доступ к private: {decl}')
    # AddDynamic требует UFUNCTION
    for cls in re.findall(r'(?:struct|class|enum class) (?:ZEROASH_API )?([UFIEA][A-Z]\w+)(?=\s*(?:final\s*)?(?::|\n))', t):
        if cls in names: err(f'дубль {cls} в {names[cls]}')
        names[cls] = rel
    for d in re.findall(r'DECLARE_DYNAMIC_MULTICAST_DELEGATE\w*\(\s*(\w+)', t):
        if d in names: err(f'дубль делегата {d}')
        names[d] = rel
for b, r in base.items():
    if len(r) > 1: bad.append(f'одинаковые имена файлов {r}')
for f in files:
    if not f.endswith('.cpp'): continue
    t = open(f, encoding='utf-8').read(); h = f[:-4] + '.h'; ht = open(h, encoding='utf-8').read()
    for fn in re.findall(r'Add(?:Unique)?Dynamic\(this, &\w+::(\w+)\)', t):
        if not re.search(r'UFUNCTION\([^)]*\)\s*\n\s*(?:virtual )?void ' + fn + r'\(', ht): bad.append(f'{os.path.basename(f)}: {fn} без UFUNCTION')
b = open(os.path.join(SRC, 'ZeroAsh.Build.cs'), encoding='utf-8').read(); code = re.sub(r'//[^\n]*', '', b)
if 'UnrealEd' in code: bad.append('Build.cs: UnrealEd')
if b.count('{') != b.count('}'): bad.append('Build.cs: скобки')
import csv
rows = list(csv.DictReader(open(os.path.join(ROOT, 'docs', 'data', 'ST_UI_keys.csv'), encoding='utf-8-sig')))
ui = {r['Key'] for r in rows}
if len(ui) != len(rows): bad.append('ST_UI_keys.csv: повторяются ключи')
bad += [f"ST_UI_keys.csv: пустая строка {r['Key']}" for r in rows if not (r['Key'] and r['SourceString'])]
used = set()
for f in files: used |= set(re.findall(r'TEXT\("((?:Interact|Action|Headphones|Intro|Menu)\.[\w.]+)"\)', open(f, encoding='utf-8').read()))
bad += [f'нет ключа {k} в ST_UI_keys.csv' for k in sorted(used - ui)]
# Ключи и ссылки в документах
for f in sorted(glob.glob(ROOT + '/docs/*.md')) + [os.path.join(ROOT, 'CLAUDE.md')]:
    t = open(f, encoding='utf-8').read(); name = os.path.basename(f)
    bad += [f'{name}: нет ключа {k} в ST_UI_keys.csv' for k in re.findall(r'`((?:Intro|Menu|Headphones)\.[\w.]+)`', t) if k not in ui]
    for link, anchor in re.findall(r'\]\((?!https?:)([^)#]*)(?:#([^)]*))?\)', t):
        target = os.path.join(os.path.dirname(f), link) if link else f
        if not os.path.exists(target): bad.append(f'{name}: битая ссылка {link}'); continue
        heads = [re.sub(r'[^\w\- ]', '', h.lower()).replace(' ', '-') for h in re.findall(r'^#+ (.+)$', open(target, encoding='utf-8').read(), re.M)] if anchor else []
        if anchor and anchor not in heads: bad.append(f'{name}: нет раздела {link}#{anchor}')
print(f'lint       файлов {len(files)}, UPROPERTY {props}, типов {len(names)}, ошибок {len(bad)}')
print('\n'.join(bad)); sys.exit(bool(bad))
