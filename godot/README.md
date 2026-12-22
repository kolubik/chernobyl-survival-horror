# Проба на Godot

Тестовая сцена для телефона. Основная версия игры остаётся на Unreal в `Source/`.

- Экран про наушники, интро из трёх актов и Главное меню (ТЗ-73). В меню работают «Играть» и «История»: сохранений в пробе нет, экран настроек ждёт вопроса В-6.
- Участки С1 (коридор), С2 (вода) и С3 (комната) соединены по кругу.
- Управление, фонарик и динамо, шаг, бег и приседание.
- «Светляк»: патруль, поиск, охота, ослепление, рывок, отход. Слышит шум и видит луч.
- Два укрытия (шкаф и стол), задержка дыхания.

Числа и правила взяты из `Source/ZeroAsh/` и `docs/data/`.

Движок: Godot 4.6.3, рендер Mobile (Vulkan), запасной — OpenGL ES 3.

## Сборка APK

1. Установить Godot 4.6.3 с шаблонами экспорта, JDK 17 и Android SDK (build-tools 35).
2. Указать пути к JDK и SDK в Editor Settings → Export → Android.
3. Создать свой ключ подписи и передать его через переменные. В репозиторий ключ не класть.

```bash
export GODOT_ANDROID_KEYSTORE_RELEASE_PATH=/путь/к/ключу.keystore
export GODOT_ANDROID_KEYSTORE_RELEASE_USER=имя
export GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD=пароль
godot --headless --path . --import
godot --headless --path . --export-release Android build/zeroash-probe.apk
```

## Проверка

```bash
for t in intro input player firefly; do
  godot --headless --fixed-fps 60 --path . -s tests/test_$t.gd
done
godot --path . -s tests/shot.gd -- /папка/для/снимков
godot --path . -s tests/shot_intro.gd -- /папка/для/снимков
```

## Материалы

Текстуры, лампа, бочка и ящик: [Poly Haven](https://polyhaven.com), лицензия CC0.

Модель «Светляка» и все звуки созданы скриптами из `tools/` (Python и numpy, для голоса диктора ещё espeak-ng). Слои интро отрендерены в Blender 5.3, это тоже скрипт:

```bash
python3 tools/make_firefly.py assets/creature/firefly.glb
python3 tools/make_sounds.py assets/sound
python3 tools/make_intro_layers.py assets/intro   # bpy, numpy, pillow
```
