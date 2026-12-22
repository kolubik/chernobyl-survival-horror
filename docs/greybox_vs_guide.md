# Сборка `L_VS_Greybox` в редакторе

Перед началом проект должен собираться: [pc_bootstrap_checklist.md](pc_bootstrap_checklist.md). Размеры и критерии приёмки взяты из [vs_architecture.md](vs_architecture.md).

Названия меню могут немного отличаться в вашей версии UE.

## 1. Физика и столкновения

- [ ] Project Settings → Physics → Physical Surface: `SurfaceType1` = `Water_Deep`, `SurfaceType2` = `Concrete_Dry`.
- [ ] Project Settings → Collision → Trace Channels: `SurfaceProbe`, Default Response = **Block**, единственный или первый в списке.
- [ ] Физические материалы: `PM_Water_Deep` (Surface Type `Water_Deep`) и `PM_Concrete_Dry`.

| Объект | Collision | `SurfaceProbe` | `Pawn` | `Visibility` | Phys Material Override |
|---|---|---|---|---|---|
| Пол, стены | `BlockAll` | Block | Block | Block | `PM_Concrete_Dry` |
| Плоскость воды | Custom, **Query Only** | **Block** | Ignore | Ignore | `PM_Water_Deep` |
| Полотно двери | `BlockAllDynamic` | Block | Block | Block | — |
| Триггеры и невидимые блокираторы | Любой | **Ignore** | По задаче | Ignore | — |
| Капсулы игрока и «Светляка» | Задано в C++ | Ignore | Block | — | — |

> У меша плоскости воды должно быть простое столкновение (Add Box Simplified Collision). Без него луч воду не найдёт.

## 2. Данные

- [ ] Папка `/Game/Data`. Импорт `docs/data/DT_NoiseProfiles.csv` как Data Table, Row Structure = `NoiseProfileRow`. Должно быть 10 строк без предупреждений.
- [ ] Папка `/Game/Localization`. Создать String Table с именем **`ST_UI`**, затем Import from CSV: `docs/data/ST_UI_keys.csv`. Путь и имя важны: код ищет `/Game/Localization/ST_UI`.
- [ ] Там же пустые `ST_Items` и `ST_Subtitles`.
- [ ] `DA_NoiseProfiles` (Data Asset, класс `NoiseProfileSet`): Noise Profile Table = `DT_NoiseProfiles`.
- [ ] `DA_FireflyProfile` (Data Asset, класс `CreatureProfile`): **ничего не менять**, значения по умолчанию уже от «Светляка». Transition Table оставить пустой.

Сверьте в `DA_FireflyProfile`: поиск 8,0 и 6,0 с, луч 600 и 1500 см, рывок 700 см/с до 800 см, охота 320 см/с, поимка 100 см.

## 3. Ввод

- [ ] Project Settings → Input: Default Player Input Class = `EnhancedPlayerInput`, Default Input Component Class = `EnhancedInputComponent`.
- [ ] Input Actions: `IA_Move` и `IA_Look` — **Axis2D**. `IA_Crouch`, `IA_Run`, `IA_HoldBreath`, `IA_Flashlight`, `IA_Dynamo`, `IA_Interact` — **Digital**. Триггеры не добавлять.
- [ ] `DA_Input` (Data Asset, класс `ZeroInputConfig`): заполнить Actions всеми восемью парами.
- [ ] Для проверки на ПК — `IMC_Editor`, указать его в `DA_Input`:

| Действие | Клавиша | Модификаторы |
|---|---|---|
| Move | W / S / A / D | W: Swizzle; S: Swizzle и Negate; A: Negate |
| Look | Mouse XY | Scalar 0,1. Значение — градусы за кадр |
| Crouch, Run | C, Left Shift | — |
| Flashlight, Dynamo | F, R | — |
| Interact, HoldBreath | E, Space | — |

> Касания мышью и обзор мышью вместе не работают. Для обзора мышью временно выключите `bUseMouseForTouch`.

## 4. Blueprints

- [ ] `BP_ZeroPlayer` от `ZeroPlayerCharacter`: Input Config = `DA_Input`, Noise Profiles = `DA_NoiseProfiles`.
- [ ] `BP_Firefly` от `FireflyCharacter`: временный меш высотой 1,8 м, StateMachine → Profile = `DA_FireflyProfile`.
- [ ] `BP_Door` от `NoiseDoor`: меш в `Panel`, петля в точке `Hinge`. У `Panel` выключить Can Ever Affect Navigation.
- [ ] `BP_Locker` и `BP_Table` от `ShelterSpot`: меш, `HidePoint` — центр капсулы игрока внутри укрытия, **не дальше 0,6 м** от места, куда может подойти тварь.
- [ ] `BP_ZeroGameMode`: Default Pawn = `BP_ZeroPlayer`, Player Controller = `BP_ZeroPlayerController`.

- [ ] Треск ДП-5В: в `BP_ZeroPlayer` у компонента `Dosimeter` подключить `On Geiger Rate Changed` (щелчков в секунду) к звуку.

Тварь двери не открывает: в ТЗ этого нет. Перед закрытой дверью она остановится и продолжит по таймерам.

## 5. Виджеты

### `WBP_HUD`

Canvas Panel на весь экран. Чем ниже строка, тем выше слой:

| Виджет | Родитель | Место | Настройка |
|---|---|---|---|
| `WBP_Overlay` | `DiegeticOverlayWidget` | Весь экран | Image `OverlayImage`, Progress Bar `BreathBar` |
| `WBP_Joystick` | `FloatingJoystickWidget` | Левая половина | Image `JoystickBase` и `JoystickKnob`: якорь слева сверху, Alignment 0,5, позиция 0 |
| `WBP_Look` | `LookSwipeWidget` | Правая половина | Дочерних элементов нет |
| `WBP_ActionButton` | `ContextInteractWidget` | Правый нижний угол | Image `IconImage`, Text `LabelText` |

Имена дочерних элементов должны совпадать точно. Текст в `LabelText` оставить пустым: его ставит код.

Шесть экземпляров `WBP_ActionButton`:

| Mode | Action | Static Text Key |
|---|---|---|
| Context Prompt | Interact | — (в Icons задать руку, глаз и шестерёнку) |
| Always Visible | Dynamo | `Action.Dynamo` |
| Always Visible | Flashlight | `Action.Flashlight` |
| Always Visible | Crouch | `Action.Crouch` |
| Always Visible | Run | `Action.Run` |
| Only In Shelter | HoldBreath | `Action.HoldBreath` |

### Материал `M_DiegeticOverlay`

- [ ] Domain = **User Interface**, Blend Mode = Translucent. Узел `SceneTexture` **не использовать**.
- [ ] Scalar Parameters: `FilmGrain`, `Vignette`, `WhiteDots`, `Redness`, `GlassDrops`, все по умолчанию 0.
- [ ] Не больше двух текстур: шум 256×256 (зерно и точки) и маска капель 512×512.
- [ ] Маска края: расстояние от центра UV. Умножать на неё `Vignette` (чёрный) и `Redness` (красный).
- [ ] Назначить материал в Brush картинки `OverlayImage`.

### Экран «Наденьте наушники» (ТЗ-45)

На стенде — только этот экран. [Интро и Главное меню](intro_chronology_spec.md) (ТЗ-73) собираются отдельно.

- [ ] `WBP_Headphones`: чёрный фон и Text, привязанный к `ST_UI` → `Headphones.Title`.
- [ ] `BP_ZeroPlayerController`, BeginPlay: Create Widget `WBP_Headphones` → Add to Viewport.
- [ ] По касанию: Remove from Parent → Create `WBP_HUD` → Add to Viewport → Set Input Mode Game And UI.
- [ ] После смерти сцена загружается заново. Чтобы экран показывался один раз за запуск, храните флаг в Game Instance.

## 6. Геометрия сцены

Стены толщиной 20 см, высота 2,8 м. Участки соединить проёмами 1,5 м.

| Участок | Размер | Что поставить |
|---|---|---|
| **С1. Сухой коридор** | 16 × 3 м | Пол `PM_Concrete_Dry`, Player Start в начале. Отметки на полу: 1, 1,5, 3, 6, 8, 10, 15 м |
| **С2. Вода с островками** | 12 × 6 м | Пол ниже на 0,45 м, плоскость воды на уровне пола С1. Три островка 1,5 × 1,5 м. Пандусы, а не ступени |
| **С3. Комната с укрытиями** | 10 × 10 м | `BP_Door` в проёме, `BP_Locker` и `BP_Table` у разных стен |
| **С4. Ниша с очагом** | 6 × 4 м | `RadiationSource` у дальней стены, `ContaminatedAirVolume` на половину ниши |
| **С5. Нагрузочный угол** | 12 × 8 м | Вода, 2 струи пара, экспоненциальный туман, `BP_Firefly`, 40–60 модульных мешей |

- [ ] `NavMeshBoundsVolume` на всю сцену. По `P` проверить, что зелёная сетка есть под водой и на пандусах.
- [ ] `BP_Firefly` в С1. Patrol Points — 3–4 Target Point в С1 и С3.
- [ ] Свет Static, Build Lighting. Динамический свет один — фонарик игрока.
- [ ] Volumetric Fog, Lumen и Nanite выключены.

## 7. Приёмка механик

Консоль: на ПК клавиша `~`, на телефоне касание четырьмя пальцами (сборка Development). `ZeroBolt` бросает отладочный болт по взгляду до 12 м.

| Проверка | Как | Ожидаем |
|---|---|---|
| Слух | Шаг по С1 на 4,5 и 5,5 м от твари, по 10 раз | 10 из 10 и 0 из 10 |
| Вода | Шаг по С2 на 10,5 и 11,5 м | Слышит и не слышит |
| Динамо | 9,5 и 10,5 м | `Hunt` и `Investigate` |
| Дверь | Динамо с 8 м, дверь закрыта | `Investigate`, а не `Hunt` |
| Болт в погоне | `ZeroBolt` в сторону во время `Hunt` | Погоня продолжается |
| Луч | 5 м, держать 0,5 с, 10 раз | Замирает на 1,5 с, один рывок |
| Луч в погоне | Светить непрерывно 20 с | Новых рывков нет |
| Луч через стену | 10 раз | 0 из 10 |
| Укрытие | Болт рядом со шкафом, задержать дыхание | Уходит через 6 с |
| Вдох | Тварь ищет ближе 3 м, отпустить дыхание | `Hunt` |
| Радиация | 60 с на 1 м от очага | 2,4 Зв ± 5% |
| Стрелка | Тварь ближе 12 м, очага нет | Стрелка растёт, доза нет |
| Мультитач | Ходить, смотреть и крутить динамо тремя пальцами | Ничего не залипает |
| Шторка уведомлений | Открыть её, удерживая динамо | Динамо остановилось |

Состояние твари видно, если в `BP_Firefly` вывести событие `OnStateChanged` через Print String.

## 8. Замеры

Устройства: Adreno 642L и Mali-G68 MC4. Сборка **Development** подходит для сравнений, итоговые цифры снимать в **Test**. Яркость 50%, зарядка отключена, телефон остыл.

### Команды

```
stat fps
stat unit
stat gpu
stat rhi
t.MaxFPS 0
csvprofile start
csvprofile stop
```

- `stat rhi` показывает Draw Calls, вместе с UI.
- `stat gpu` на части мобильных GPU ничего не выводит. Тогда сравнивайте общее время кадра.
- `csvprofile` пишет файл в `Saved/Profiling/CSV` на устройстве. Медиану и 95% считать по столбцу `FrameTime`.
- Вертикальная синхронизация мешает сравнению: если кадр упирается в 16,7 мс, поднимите нагрузку через `r.ScreenPercentage` одинаково для обоих вариантов.

### Draw Calls

Стоять в С5, фонарик включён, тварь и вода в кадре. `stat rhi` — **до 125**.

### UI-оверлей или Post-Process (ТЗ-37)

Один и тот же пролёт камеры (Level Sequence, 60 с), по 3 прогона:

1. Без эффектов.
2. `WBP_Overlay` с `FilmGrain` и `Vignette` = 1.
3. Оверлей скрыт, вместо него Post-Process материал с тем же зерном и виньеткой.

Цена варианта = его медиана минус медиана первого прогона.

- Оверлей укладывается в **0,5 мс на Mali-G68** — берём оверлей.
- Не укладывается или зерно выглядит плохо, а Post-Process укладывается — берём Post-Process.

Встроенный Film Grain на мобильных не работает, поэтому для третьего прогона нужен свой материал.

### Mobile Forward или Deferred

`r.Mobile.ShadingPath` на ходу не меняется: нужны **две сборки** с `0` и `1`. Тот же пролёт, по 3 прогона.

Deferred берём, только если он быстрее **на 1 мс и больше на обоих** устройствах. Иначе остаётся Forward.

### Нагрев, 10 минут

1. Камера по кругу в С5, `t.MaxFPS 30`, `csvprofile start`.
2. До и после записать температуру:

```bat
adb shell dumpsys battery | findstr temperature
adb shell dumpsys thermalservice
```

3. Через 10 минут `csvprofile stop`.

| Показатель | Порог |
|---|---|
| Медиана | До 27 мс |
| 95% кадров | До 33,3 мс |
| Медиана последней минуты к первой | Рост до 10% |

`t.MaxFPS 30` выравнивает `FrameTime` до 33 мс, поэтому для порога 27 мс смотрите наибольший из `GameThreadTime`, `RenderThreadTime` и `GPUTime`.

## 9. Таблица результатов

| Замер | Adreno 642L | Mali-G68 MC4 |
|---|---|---|
| Медиана, мс | | |
| 95%, мс | | |
| Draw Calls | | |
| Оверлей / Post-Process, мс | | |
| Forward / Deferred, мс | | |
| Рост за 10 минут, % | | |
