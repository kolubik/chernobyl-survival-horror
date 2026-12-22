# Первая сборка на Windows

Проект создаётся в `C:\Projects\ZeroAsh\`. Файлов `.uproject` и `*.Target.cs` в репозитории нет намеренно: их генерирует ваша версия UE.

> Версию UE 5.8 и лимиты П-12 сверьте с локально установленным движком и страницами требований Epic / Google Play. Если версия другая, замените `UE_5.8` в командах.

## 1. Что установить

- [ ] Unreal Engine 5.8 с компонентом **Android** (Epic Games Launcher → Options).
- [ ] Visual Studio 2022: «Разработка классических приложений на C++» и «Разработка игр на C++».
- [ ] Android Studio, SDK и NDK той версии, которую требует ваш UE. Затем скрипт `Engine\Extras\Android\SetupAndroid.bat`.
- [ ] Git.

## 2. Пустой проект

1. Unreal Editor → Games → **Blank** → **C++**, Target Platform **Mobile**, Starter Content выключен.
2. Папка `C:\Projects`, имя **`ZeroAsh`**. Имя важно: так называется C++-модуль.
3. Дождитесь открытия редактора и **закройте** его и Visual Studio.

## 3. Слияние с репозиторием

В PowerShell:

```powershell
cd C:\Projects\ZeroAsh
git init
git remote add origin https://github.com/kolubik/chernobyl-survival-horror.git
git fetch origin
git checkout -f -B main --track origin/main
```

`checkout -f` заменит шаблонный `Source\ZeroAsh\ZeroAsh.Build.cs` версией из репозитория. Файлы `ZeroAsh.uproject`, `Config\`, `Content\` и `Source\*.Target.cs` останутся.

**Проверьте три файла из шаблона:**

- [ ] `Source\ZeroAsh\ZeroAsh.h` — `#pragma once` и `#include "CoreMinimal.h"`.
- [ ] `Source\ZeroAsh\ZeroAsh.cpp` — строка `IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, ZeroAsh, "ZeroAsh" );`
- [ ] `ZeroAsh.uproject` — модуль и плагин ввода:

```json
"Modules": [ { "Name": "ZeroAsh", "Type": "Runtime", "LoadingPhase": "Default" } ],
"Plugins": [ { "Name": "EnhancedInput", "Enabled": true } ]
```

## 4. `Config\DefaultEngine.ini`

Добавьте строки в уже существующие секции с тем же именем, а не дублируйте секции.

```ini
[/Script/Engine.CollisionProfile]
+DefaultChannelResponses=(Channel=ECC_GameTraceChannel1,DefaultResponse=ECR_Block,bTraceType=True,bStaticObject=False,Name="SurfaceProbe")

[/Script/Engine.PhysicsSettings]
+PhysicalSurfaces=(Type=SurfaceType1,Name="Water_Deep")
+PhysicalSurfaces=(Type=SurfaceType2,Name="Concrete_Dry")

[/Script/Engine.RendererSettings]
r.Mobile.ShadingPath=0
r.MobileHDR=True
r.AllowStaticLighting=True
r.DynamicGlobalIlluminationMethod=0
r.ReflectionMethod=0
r.Nanite.ProjectEnabled=False

[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]
MinSDKVersion=29
TargetSDKVersion=35
bPackageDataInsideApk=True
bBuildForArm64=True
bSupportsVulkan=True
bBuildForES31=True
```

- `r.Mobile.ShadingPath=0` — Mobile Forward. В UE 5.8 по умолчанию включён Deferred, поэтому строка обязательна.
- `bBuildForES31` — это OpenGL ES 3.2, имя ключа историческое.
- Имена ключей даны по памяти о стандартном UE 5.x. **После правки откройте Project Settings и убедитесь, что галочки встали:** Rendering → Mobile Shading = Forward; Android → Package game data inside .apk; Android → Support Vulkan.
- `Package game data inside .apk` удобен для Quick Launch. Для Google Play не подойдёт: базовый модуль ограничен 200 МБ, там нужны AAB и asset packs.

**Канал должен быть первым.** Если в проекте уже есть другой канал, `SurfaceProbe` получит не `ECC_GameTraceChannel1`, и вода перестанет определяться.

В `Config\DefaultInput.ini`:

```ini
[/Script/Engine.InputSettings]
bEnableMotionControls=True
bUseMouseForTouch=True
DefaultTouchInterface=None
```

- `DefaultTouchInterface=None` убирает стандартные джойстики UE, иначе они перехватят касания.
- `bUseMouseForTouch` нужен для проверки в редакторе.

В `Config\DefaultGame.ini`, чтобы таблицы строк попали в сборку:

```ini
[/Script/UnrealEd.ProjectPackagingSettings]
+DirectoriesToAlwaysCook=(Path="/Game/Localization")
```

## 5. Сборка

В `cmd`, при закрытом редакторе:

```bat
set UE="C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles"

%UE%\Build.bat ZeroAshEditor Win64 Development -Project="C:\Projects\ZeroAsh\ZeroAsh.uproject" -WaitMutex
```

Когда редактор собрался, проверьте Android:

```bat
%UE%\Build.bat ZeroAsh Android Development -Project="C:\Projects\ZeroAsh\ZeroAsh.uproject" -WaitMutex

%UE%\RunUAT.bat BuildCookRun -project="C:\Projects\ZeroAsh\ZeroAsh.uproject" -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -package -deploy -run
```

Перед второй командой телефон должен быть виден в `adb devices`.

**Если сборка упала,** пришлите первую ошибку из лога целиком: следующие часто вызваны ей.

## 6. Частые ошибки

| Симптом | Причина |
|---|---|
| `Cannot open include file: 'Core/ZeroCoreTypes.h'` | `Build.cs` остался шаблонным |
| `'EnhancedInputComponent.h': No such file` | Плагин EnhancedInput выключен в `.uproject` |
| `unresolved external ... IMPLEMENT_MODULE` | Нет `ZeroAsh.cpp` |
| На экране два джойстика | Не задан `DefaultTouchInterface=None` |
| Вода звучит как бетон | `SurfaceProbe` не первый канал или у плоскости воды нет физического материала |
