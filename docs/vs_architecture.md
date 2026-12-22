# Архитектура Vertical Slice

Статус: утверждена. Код проверяется на заглушках UE (`Tests/run_tests.sh`), **сборки в Unreal ещё не было**.

## 1. Структура

Один C++-модуль `ZeroAsh`, четыре логические папки:

| Папка | Содержит | Может подключать |
|---|---|---|
| `Source/ZeroAsh/Core/` | Интерфейсы, структуры, Data Assets | — |
| `Source/ZeroAsh/Gameplay/` | Ввод, шум, радиация, сохранения, компоненты игрока | Только `Core/` |
| `Source/ZeroAsh/AI/` | Автомат, сенсоры, передвижение | Только `Core/` |
| `Source/ZeroAsh/UI/` | Экранное управление, иконки, оверлей | Только `Core/` |

Gameplay, AI и UI общаются через интерфейсы `Core/`. На C++ — системы, расчёты и автомат. В Blueprints — анимация, звук, эффекты и расстановка на сцене. Числа лежат в Data Assets и таблицах.

### Интерфейсы Core

| Интерфейс | Кто реализует | Зачем |
|---|---|---|
| `ICreatureLocomotion` | Компоненты передвижения | Автомат не знает, как движется тварь |
| `ICreatureSense` | Сенсоры | Любой сигнал становится `FCreatureStimulus` |
| `INoiseBarrier` | Двери | Множитель радиуса: закрыта — 0,5 |
| `INoiseListener` | `UAIListenerComponent` | Gameplay передаёт шум в AI |
| `IBeamSource` | `UFlashlightComponent` | AI читает луч фонарика |
| `IShelterOccupant` | `UShelterComponent` | AI узнаёт об укрытии и дыхании |
| `IDosimeterTarget` | Твари | Реакция стрелки ДП-5В |
| `ISaveable` | Сохраняемые объекты | Снимок состояния |
| `IInputRouter` | `UInputManagerSubsystem` | UI передаёт касания, не подключая Gameplay |
| `IInteractable` | Двери, укрытия | Подсказка и действие |

### `UZeroCoreHub`

Game Instance Subsystem в `Core/`. Через него папки узнают друг о друге: события и слабые ссылки, без логики.

| Событие или список | От кого | Кому |
|---|---|---|
| `OnInteractPromptChanged`, `OnBreathChanged`, `OnPlayerConditionChanged`, `OnPlayerShelterChanged` | Gameplay | UI |
| `OnForcedInhale` | Gameplay | AI |
| `OnDosimeterDisableRequested` | AI (вопль, Alpha) | Gameplay |
| `OnPlayerLost` | AI или Gameplay | `SaveLoadManager` |
| Слушатели шума, цели дозиметра | AI | Gameplay |
| `GetInputRouter()` | Gameplay | UI |

## 2. Менеджеры

### `InputManager` — `UInputManagerSubsystem`

Local Player Subsystem поверх Enhanced Input.

| Элемент | Назначение |
|---|---|
| `UFloatingJoystickWidget` | Левая часть экрана, движение |
| `ULookSwipeWidget` | Правая часть экрана, обзор |
| `UGyroInputAdapter` | Поворот — наведение луча; крен зарезервирован под выглядывание (ТЗ-17, Alpha) |
| `FTouchPointerMap` | Роль (`Move`, `Look`, `Action`) закреплена за `PointerIndex` до отпускания пальца |
| `OnInputActionChanged` | Действие, фаза, значение |
| `OnInteractPromptChanged` | Тип иконки и ключ строки, а не готовый текст |

Тексты берутся из String Tables `ST_UI`, `ST_Items`, `ST_Subtitles`.

### `NoiseEmissionSystem` — `UNoiseEmissionSubsystem`

World Subsystem. Порядок обработки шума:

1. `USurfaceProbeComponent` лучом под ноги определяет `Water_Deep` или `Concrete_Dry`.
2. `DT_NoiseProfiles` даёт радиус и громкость.
3. Луч от источника к слушателю собирает множители `INoiseBarrier`.
4. `FNoiseEvent::ComputeDepthCm()` считает глубину слышимости.
5. `UCreatureProfile::ClassifyNoise()` решает, что это значит для твари.

Динамо шумит каждые 0,5 с удержания. Шаги приходят из анимации через `EmitFootstep`. Пока анимаций нет, `AZeroPlayerCharacter` считает шаг через каждые 75 см пути.

**Канал `SurfaceProbe`** (Project Settings → Collision → New Trace Channel, Default Response = **Block**):

| Объект | Настройка |
|---|---|
| Плоскость `Water_Deep` | Query Only, `SurfaceProbe` = Block, `Pawn` и `Visibility` = Ignore или Overlap |
| Сухой пол | Профиль `BlockAll` |
| Капсула персонажа, все триггеры и невидимые блокираторы | `SurfaceProbe` = Ignore |

`ECC_GameTraceChannel1` верен, только если канал создан первым. Сверить с `Config/DefaultEngine.ini`:

```ini
[/Script/Engine.CollisionProfile]
+DefaultChannelResponses=(Channel=ECC_GameTraceChannel1,DefaultResponse=ECR_Block,bTraceType=True,bStaticObject=False,Name="SurfaceProbe")
```

### `RadiationZoneSystem` — `URadiationZoneSubsystem`

World Subsystem, 10 раз в секунду.

| Элемент | Назначение |
|---|---|
| `ARadiationSource` | Мощность на 1 м, `r_min`, `r_max` |
| `AContaminatedAirVolume` | Доза без фильтра |
| `UDosimeterComponent` | Стрелка, треск, временное отключение |
| `OnDoseRateChanged`, `OnNeedleReadingChanged` | Два раздельных канала |

Стрелка реагирует и на фон, и на тварь (ТЗ-13), дозу даёт только излучение.

### `AIStateMachine` — `UAIStateMachineComponent`

| Элемент | Назначение |
|---|---|
| `UAIStateBase` | Контракт состояния: вход, обновление, выход |
| `UCreatureProfile` | Разрешённые состояния, скорости, пороги, правила |
| Таблица `FStateTransitionRow` | Связи состояний. Числовые пороги — только в профиле. Если таблица не задана, работают переходы «Светляка» из кода |
| `OnStateChanged` | Старое состояние, новое, причина |

| Тварь | Передвижение | Сенсоры | Состояния | Когда |
|---|---|---|---|---|
| «Светляк» | `UNavMeshLocomotionComponent` | Слух, луч | `Patrol`, `Investigate`, `Hunt`, `Stunned`, `Retreat` | Vertical Slice |
| «Эхо-Мать» | `USplineGraphLocomotion` | Слух | `Patrol`, `Stalk`, `Investigate`, `Hunt`, `Retreat` | Alpha |
| «Пустотник» | `UTeleportLocomotion` | `UGazeSensorComponent` | `Stalk`, `Retreat` | Alpha |

### `SaveLoadManager` — `USaveLoadSubsystem`

Game Instance Subsystem. Сейчас заготовка: `ISaveable`, `FSaveSnapshot` с номером версии и состоянием игрока (П-18), только в памяти, `OnSaveCompleted`, `OnLoadCompleted`. Запись JSON с шифрованием (ТЗ-61) — в Alpha. При смерти в Vertical Slice сцена перезапускается.

### Компоненты игрока

`UFlashlightComponent`, `UBreathComponent`, `UShelterComponent`, `UPlayerConditionComponent` (доза, HP, кровотечение, фильтр; пси-фон только хранится, расчёт — в Alpha).

`AZeroPlayerCharacter` соединяет их с вводом. `ANoiseDoor` и `AShelterSpot` — дверь и укрытие для сцены. Консольная команда `ZeroBolt` — отладочный удар болта.

### Виджеты

| Класс | Назначение |
|---|---|
| `UFloatingJoystickWidget` | Плавающий джойстик, левая часть экрана |
| `ULookSwipeWidget` | Обзор свайпом, правая часть экрана |
| `UContextInteractWidget` | Контекстная иконка и кнопки действий. «Задержать дыхание» видна только в укрытии |
| `UDiegeticOverlayWidget` | Зерно, виньетка, белые точки, краснота, капли на стекле и полоска дыхания |

Параметры оверлея считает `Core/ZeroOverlayRules.h`, виджет их только показывает.

## 3. Автомат «Светляка» (ТЗ-22)

```
Patrol ──шум──► Investigate ──глубокий шум──► Hunt
  │                 │                           ▲
  │ луч в упор      │ луч в упор                │ рывок
  └──────────► Stunned (1,5 с) ─────────────────┘
Hunt ──8 с без сигналов──► Retreat ──► Patrol
Investigate ──8 с без находок──► Patrol
```

Из `Retreat` шум и луч действуют так же, как из `Patrol`.

| Правило | Значение |
|---|---|
| Луч «в упор» | До 6 м, до 10° от оси, преград нет, от 0,3 с |
| Луч издалека | 6–15 м: `Investigate` к источнику света |
| `Stunned` | Замирает на 1,5 с |
| Рывок | Фаза внутри `Hunt`: 7 м/с, до 8 м, к точке игрока на момент старта |
| После рывка | Пауза 2 с, затем преследование 3,2 м/с |
| Откат ослепления | 8 с после выхода из `Stunned` |
| Глубокий шум | Глубина от 8 м или любой шум ближе 1,5 м, кроме болта |
| Болт | Отвлекает в `Patrol`, `Investigate` и `Retreat`. В `Hunt` игнорируется. Прямое попадание — `Hunt` |
| Скорости | `Patrol` 0,9 м/с, `Investigate` 1,8 м/с |
| Поиск | 8 с, у занятого укрытия — 6 с |
| Поимка | Ближе 1,0 м в `Hunt` |

**Защита от бесконечных рывков:**

- Рывок запускает только переход `Stunned → Hunt`.
- Луч во время отката переводит в `Hunt` без рывка из `Patrol`, `Investigate` и `Retreat`.
- В `Hunt` луч лишь обновляет цель и таймер охоты, даже когда откат закончился.

Одновременные сигналы: луч в упор важнее глубокого шума, глубокий — важнее обычного.

**Укрытие (П-17):**

- Во время поиска тварь ближе 3 м находит игрока в укрытии, если он не задержал дыхание.
- Принудительный вдох ближе 3 м вызывает `Hunt` из `Patrol`, `Investigate` и `Retreat`.
- Спрятанного игрока, который задержал дыхание, тварь не ловит даже вплотную.

**Для Alpha:** в расчёте окон З2 заложена реакция «Эхо-Матери» 0,5 с. В `UCreatureProfile` такого поля пока нет, «Светляк» реагирует сразу.

## 4. Контракты данных

| Структура | Поля |
|---|---|
| `FNoiseEvent` | Тег источника, действие, поверхность, громкость, точка, радиус до преград, прямое попадание, время |
| `FNoiseProfileRow` | Действие, поверхность, радиус, громкость |
| `FCreatureStimulus` | Тип, причина (`ECreatureTrigger`), точка, сила, время |
| `FBeamSample` | Начало, направление, угол, дальность, яркость |
| `FStateTransitionRow` | Откуда, куда, причина, порог, приоритет |
| `FInvestigateTimings` | `InvestigateDurationDefault` = 8,0 с, `InvestigateDurationShelter` = 6,0 с |
| `FGazeThresholds` | Пороги «Пустотника» (Alpha) |
| `FRadiationSample` | Мощность дозы, вклад твари в стрелку, заражён ли воздух |
| `FFlashlightState` | Включён, заряд, крутится ли динамо, мерцает ли |
| `FPlayerConditionState` | Доза, HP, пси-фон, кровотечение, фильтр |
| `FTouchPointerMap` | Роль каждого пальца по `PointerIndex` |
| `FSaveSnapshot` | Версия, уровень, позиция, инвентарь, двери, заряды, доза, HP, пси-фон, фильтр, кровотечение |

Главная цепочка: динамо → `FNoiseEvent` → преграды → `UAIListenerComponent` → `FCreatureStimulus` → `AIStateMachine` → `OnStateChanged`.

## 5. Тестовая сцена `L_VS_Greybox`

Это технический стенд, а не игровой уровень. Размеры игры — в [world_scale_and_streaming.md](world_scale_and_streaming.md) (ТЗ-74).

| Участок | Размер | Что проверяем |
|---|---|---|
| С1. Сухой коридор | 16 × 3 м | Шаги по `Concrete_Dry`, луч, рывок |
| С2. Вода с островками | 12 × 6 м | `Water_Deep`, смена поверхности |
| С3. Комната с укрытиями | 10 × 10 м | Шкаф, стол, дыхание, дверь-преграда |
| С4. Ниша с очагом | 6 × 4 м | Стрелка, треск, доза |
| С5. Нагрузочный угол | 12 × 8 м | Вода, 2 струи пара, туман, тень фонарика, тварь |

Болта как механики в сцене нет, есть отладочный источник шума с его параметрами.

### Приёмка механик

| Проверка | Критерий |
|---|---|
| Слух | На 0,5 м внутри радиуса слышно 10 из 10, на 0,5 м снаружи — 0 из 10 |
| Динамо | До 10 м — `Hunt`, 10–18 м — `Investigate` |
| Луч | Замирание и рывок 10 из 10. Через стену — 0 из 10 |
| Укрытие | С задержкой дыхания тварь уходит, при вдохе ближе 3 м — `Hunt` |
| Радиация | Доза совпадает с расчётом в пределах 5%, ближе 0,5 м не растёт |
| Мультитач | Движение, обзор и динамо работают одновременно |
| Локализация | В виджетах нет текста, вписанного вручную |

### Приёмка производительности

Adreno 642L и Mali-G68 MC4, участок С5.

| Показатель | Порог |
|---|---|
| Медианный кадр | До 27 мс |
| 95% кадров | До 33,3 мс |
| Draw Calls | До 125 |
| Прогон 10 минут | Медиана растёт не больше чем на 10% |
| Флагманы | Медиана 13–14 мс |

### Сравнительные замеры

Один и тот же пролёт камеры, по 3 прогона, ограничение FPS снято. Сравниваем общее время кадра.

| Сравнение | Правило выбора |
|---|---|
| UI-оверлей или Post-Process (ТЗ-37) | Оверлей, если он укладывается в 0,5 мс на Mali-G68. Post-Process — если оверлей не уложился или зерно выглядит плохо, а сам Post-Process в 0,5 мс укладывается |
| Mobile Forward или Deferred | Forward, если Deferred не быстрее хотя бы на 1 мс на обоих устройствах. На OpenGL ES 3.2 доступен только Forward |

## 6. Контракты будущей реализации (ТЗ-73, ТЗ-74)

Набросок. **Кода в `Source/` ещё нет, компилятором не проверялось.** Пишем после первого успешного `Build.bat`, существующие классы не меняем.

| Тип | Папка | Зависит от |
|---|---|---|
| `EIntroAct`, `FIntroTextCue`, `FIntroLayer`, `FIntroActData`, `UIntroSequenceData` | `Core/` | — |
| `UIntroSequenceWidget` | `UI/` | Только `Core/` |
| `EStreamingGateState` | `Core/` | — |
| `UStreamingGateComponent` | `Gameplay/` | Только `Core/` |

### Интро

```cpp
UENUM(BlueprintType)
enum class EIntroAct : uint8 { Before, During, After };

USTRUCT(BlueprintType)
struct FIntroTextCue
{
	FName Key;                  // Ключ ST_UI, не готовый текст
	float StartSeconds = 0.0f;  // От начала акта
	float EndSeconds = 0.0f;
	bool bIsDate = false;       // Дата над субтитром
};

USTRUCT(BlueprintType)
struct FIntroLayer
{
	TSoftObjectPtr<UTexture2D> Texture;
	float ParallaxShare = 0.0f; // Доля ширины экрана, до 0,02
};

USTRUCT(BlueprintType)
struct FIntroActData
{
	EIntroAct Act = EIntroAct::Before;
	float DurationSeconds = 0.0f;
	TArray<FIntroLayer> Layers;
	TArray<FIntroTextCue> Texts;
	TSoftObjectPtr<UMaterialInterface> Material;
	TSoftObjectPtr<USoundBase> Sound;
};
```

`UIntroSequenceData` — Primary Data Asset с массивом `FIntroActData`.

`UIntroSequenceWidget : UUserWidget`:

| Элемент | Контракт |
|---|---|
| `StartIntro(UIntroSequenceData*)` | Запускает Акт I. Повторный вызов начинает сначала |
| `SkipIntro()` | Работает с первого кадра и до загрузки слоёв. Повторный вызов ничего не делает |
| `GetCurrentAct()` | Текущий акт |
| `OnIntroActChanged(EIntroAct)` | Для звука и анимации в Blueprint |
| `OnIntroFinished(bool bSkipped)` | Ровно один раз. По нему открывается меню и ставится `bIntroSeen` |

Сценарий идёт по данным, а не по числам в коде. На паузе приложения время не идёт. Меню — Blueprint `WBP_MainMenu`, отдельный класс C++ ему не нужен.

### Шлюз

```cpp
UENUM(BlueprintType)
enum class EStreamingGateState : uint8 { Idle, Loading, Ready, Crossing };
```

`UStreamingGateComponent : UActorComponent`:

| Элемент | Контракт |
|---|---|
| `SectorA`, `SectorB` | Имена подуровней по обе стороны. Ровно два |
| `RequestSector(FName)` | Начинает фоновую загрузку. Повторный вызов безопасен |
| `CanOpenInnerDoor()` | `true`, только когда подуровень загружен **и виден** |
| `ReleaseSector(FName)` | Выгружает сектор за закрытой дверью. Сектор с игроком не выгружает |
| `OnGateStateChanged(EStreamingGateState)` | Двери, звук, автосохранение |

- Внешняя дверь компонент не спрашивает и открывается всегда.
- `ANoiseDoor` не меняется: в Blueprint гермодвери её открытие проверяет `CanOpenInnerDoor()`.
- Сектор игрока хранится в `FSaveSnapshot::LevelName`, открытые срезки — в `DoorStates`.

### Тесты к реализации

- Интро: длительности, «Пропустить» на каждом этапе, `OnIntroFinished` ровно один раз, все ключи есть в `ST_UI`.
- Шлюз: дверь закрыта до видимости сектора, в памяти не больше двух секторов, сектор с игроком не выгружается.
