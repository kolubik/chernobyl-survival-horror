# Проба на Godot

Тестовая сцена для телефона: коридор С1 и комната С3, управление, фонарик и динамо. Основная версия игры остаётся на Unreal в `Source/`.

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
godot --headless --path . -s tests/test_input.gd
godot --path . -s tests/shot.gd -- /папка/для/снимков
```

## Материалы

Текстуры и модели: [Poly Haven](https://polyhaven.com), лицензия CC0.
