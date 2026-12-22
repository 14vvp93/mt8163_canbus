# Mazda 3 BK — зведений звіт CANBUS та бортового комп'ютера
22.12.2026. Ціль: BK 2007 ZJ-VE 1.4 MTX, автоматичний клімат, MT8163 Android 9, Raise RZ-MZD05. Статус: фінальна консолідація поточного погодженого обсягу; не суцільне читання кожного файла. Перевірено дерева п'яти репозиторіїв, ключові документи та попередні результати. Схеми, PCB, сторонні BIN виключені. Не є OEM DBC.

## 1. Репозиторії
- [mt8163_canbus](https://github.com/14vvp93/mt8163_canbus): основна база; [архітектура](ARCHITECTURE.md), [статус](STATUS.md), [дослідження](research/README.md). 331 Markdown першоджерело у фінальній звірці, включно з нерелевантними.
- [public_worker](https://github.com/14vvp93/public_worker): 83 текстові матеріали у фінальній інвентаризації; історичний аналіз, міграція [MIGRATION](MIGRATION.md); [AutoCanUpgrade](https://github.com/14vvp93/public_worker/blob/main/artifacts/AutoCanUpgrade/reports/ANALYSIS_UK.md). Не дублювати перенесені дослідження.
- [mt8163_esp32](https://github.com/14vvp93/mt8163_esp32): пасивний сніфер, 125/500 кбіт/с, USB, CSV, маркери, лічильники втрат. README містить історичні Wi-Fi інструкції; актуальна USB-only версія має чергу 4096, старий опис 1024 не слід вважати актуальним. Маркер не дорівнює фізичній події, час хоста не дорівнює часу шини.
- mt8163_tools та mt8163_launcher і їх копії виключено за вказівкою власника.

## 2. Архітектура і стратегія
Зберігати штатний bootloader та функціональність Raise V0113, V0112 резервна копія. Нативний COBS/CRC16 UART 19200 — довгостроковий окремий кандидат, не штатний протокол. Не змішувати CAN ID та UART ID. Єдине володіння UART, обмежені черги, контроль свіжості, невідоме/застаріле не перетворювати на нуль. Стендові тести не дорівнюють фізичній перевірці.
MS-CAN 125 кбіт/с OBD 3/11; HS-CAN 500 кбіт/с OBD 6/14. Не передавати експериментальні кадри в HS-CAN. Не змішувати покоління BK/BL, комплектації та шини.

## 3. Каталог MS-CAN
D0 перший байт, U(i,j)=256*Di+Dj. Позначення: джерело = гіпотеза/зовнішня документація; спостереження = лог; статичне = код; фізичне = результат власника. Повна карта: [BK reference](research/can/MAZDA3_BK_2007_CAN_REFERENCE.md), [Dropbox XLSX](research/can/DROPBOX_MAZDA3_XLSX.md).

| ID | DLC | Дані та межі |
|---|---:|---|
|023|1|40 постійне, сенс невідомий|
|201|8|RPM U(0,1), швидкість U(4,5)/100, педаль D6/2 кандидат; калібрування на цільовому авто потрібне|
|265|2|D0&20 лівий, &40 правий, обидва аварійна фаза|
|285|3|D0&20 ON, &40 ключ/ACC кандидат; 00/40/60|
|28F|8|LCD, INFO/CLOCK, див. нижче|
|290|8|C0 + 7 символів|
|291|8|87 + 5 символів та padding у Raise; 85 у інших реалізаціях|
|292|8|0000000020000000 у порівнюваних логах; сенс невідомий|
|295|7|нульовий у логах, HVAC/defrost гіпотеза|
|2A0|4|клімат, BCD setpoint, AMB, вентилятор, напрямки|
|400|8|середня швидкість, миттєва/середня витрата, запас ходу|
|401|1|стан LCD/БК/годинника, не команда INFO|
|420|8|D0−40 ОЖ, D2 циклічний паливний лічильник, масштаб 0.1/0.2 мл спірний; D1 відстань 0.2м за XLSX не підтверджено|
|433|8|двері D0 bits7..4 двері, hatch08 кандидат; D3 ручник01/реверс02/high beam40; температура складніша|
|460|8|ремінь/стан систем кандидат, полярність невідома|
|4F0|6|конфігурація/ідентифікація кандидат|
|4F3/4F4|8|частини VIN, не показувати без потреби|
|4FA|3|1185C8 у зовнішньому логу, невідомий|
|501/511|3|живлення/пробудження, джерело не встановлено|
|50C|3|стан радіо, 110200 у SimpleSoft|
|581/583/58C/591/593|?|події за XLSX, не підтверджені для цільового BK|

HS-каталог окремо у BK reference: 082 кермо, 090 yaw/accelerations, 190/205 brake, 201 рух, 20F pressure/speed, 211 ABS, 218 ATX temp, 228 ATX, 231 gear, 250 load/TPS/IAT, 420 coolant, 424 load/pressure, 430 fuel level, 433 body, 4B0 wheel speeds, 4DA steering, 4EA/4EC cruise, 4F2 odometer candidate. Не переносити HS формули автоматично на MS. AiM XML/DBC має помилки DLC/endian; не імпортувати без перевірки.

## 4. 400/401 — БК
400: U(2,3)/10 миттєва, U(4,5)/10 середня витрата, U(6,7) запас ходу — кандидати; FFFE/FFFF службові. Середня швидкість D1 у Raise vs U(0,1) у зовнішніх джерелах; D0 може містити прапорці. Stock UART FC40 передає перетворені дані, не raw CAN і не миттєву швидкість. [Статичний розбір](research/can/RAISE_SPEED_RPM.md): маски D2/D4 3F у внутрішніх полях, D4 1F у UART, D6 07. Не декодувати UART як CAN без урахування масок.
401 XLSX: 00 БК,04 час,20/24 INFO,0C/08 clock adjust; це неповна гіпотеза. Логи SimpleSoft містять також 09,0D,28,2C,AC,64. Raise коротке INFO не змінює 401, довге змінює clock state. Не вважати 401 presence підтвердженням ACC або BC mode.
[Reset capture](research/display/N12_SIMPLESOFT_RESET_CAPTURE.md): 5397 кадрів/32с, 400 0000FFFE00480110 -> 0000FFFEFFFE0110 -> 00FEFFFEFFFE0110; 401 24->AC і 2C->64 приблизно за 23мс до змін 400. Підтримує reset після ~1.4–1.5с INFO, не точний поріг. SimpleSoft long NEXT; бажаний Raise long PREV — різні політики.

## 5. LCD і зовнішні реалізації
28F D0 80 базовий,40 CD IN,20 MD IN,10 ST,08 Dolby,04 RPT,02 RDM,01 AF. D1 80 PTY,40 TA,20 TP,10 AUTO-M. D3 20 colon,10 apostrophe,04/02 dots,01 radio (XLSX). D4 20 базовий,08 INFO,10 CLOCK,80 змінюється з контентом/кнопками, не універсальний DIS ON. D7 10/08 H/M кандидати,04/02 time format,01 базовий у XLSX. Повна карта та обмеження у Dropbox XLSX.
| Реалізація | idle / INFO / CLOCK D4 | період | особливість |
|---|---|---|---|
|Nano 2018|A0/A8/B0|250мс|D0=80, INFO2 D0=81|
|FREE|A0/A8/B0|250мс|D0=80/A0/C0, 290/291 перед 28F|
|STM32 2019–2024|A0/A8/B0|250мс|D1=10/20, INFO2 81, D1 різний за роками|
|MANYA|20 normal; A8/A0 pulse|250мс|один high для next, чотири для reset; 290/291/28F|
|chencaidy STM32|20/28|~102мс|негайний press/release UART, без 401 gate|
|NRoach/subnebula|20/28/30|100мс|один redraw, falling edge|
|SimpleSoft|A0 outside,20 menu,28/30|~212–215мс|D7=10/08, 292 групується|
|Raise|залежить від trial|~108–200мс|401 gate, stock UART і scheduler|
Джерела: [Dropbox source comparison](research/display/N12_DROPBOX_SUNREKAX_COMPARISON.md), [open implementations](research/display/N12_BK_INFO_OPEN_IMPLEMENTATIONS.md), [global research](research/display/MAZDA3_BK_LCD_GLOBAL_RESEARCH.md), [AVR](../research/avr/ANALYSIS.md). Не всі реалізації незалежні; не всі фізично перевірені. Окремий універсальний DIS ON не встановлений.

## 6. Raise vs SimpleSoft — фізичні результати
[Field result](research/display/N12_TRIPCOMPUTER_FIELD_RESULT.md): long MODE на release відкриває TripComputer, short MODE вихід, timeout 10с, NEXT не змінює музику. ON підтверджено, штатна сторінка БК не змінюється.
[Owner capture](research/display/N12_RAISE_OWNER_CAPTURE.md): 5098 кадрів, 29с, 19 ID; точні чотири SimpleSoft 28F відтворені. CLOCK працює, коротке INFO без 401 transition, 400 постійний. SimpleSoft 20 ID, додатковий 50C, 501/511 циклічні, 400 змінюється при reset. 292 ~98мс Raise vs ~216мс SimpleSoft; 295 ~198/199мс.
[Capture2](research/display/N12_SIMPLESOFT_CAPTURE2.md): 13961 кадрів/82.69с, 28F A0/20/28/30, 291 trailing zeros, 292 D4=20. Settings entry A0->20, exit 20->A0. Точні часові прив'язки фізичних кнопок не всюди є.
[Group trial](research/display/N12_BK_LCD_GROUP_TRIAL.md): 292 відстає ~58мс Raise vs 5–9мс SimpleSoft; групування перевірено, не вирішило БК за [cold start](research/display/N12_MARKED_COLD_START.md).

## 7. Журнал невдалих і незавершених експериментів
| Експеримент | Висновок |
|---|---|
|UART 06 02 80|MD IN, відхилено|
|06 00 80 long 2000ms|округлення годинника, INFO-consistent, не доказ BC|
|Зміна тривалості|не усунула проблему|
|Точні SimpleSoft 28F|відтворено, БК не працює|
|Групування 292|не допомогло|
|50C 110200 periodic|44 кадри ~623мс, 501/511 ближче до SimpleSoft, коротке INFO без 401 transition|
|Startup 20->A0, Hello clear, Settings pre-entry|не кваліфіковано фізично; історичний CI #141 перевищення Flash 236 байтів, актуальний стан потребує перевірки|
|50C startup 0C0100->010200 та 58C|гіпотеза з XLSX/BL, не підтверджено власними логами|
Див. [startup trial](research/display/N12_BK_LCD_STARTUP_TRIAL.md), [radio hypothesis](research/display/N12_RADIO_POWER_50C.md). Не повторювати відхилені варіанти як нові. Не змішувати кілька нових змін в одному фізичному тесті.

## 8. Клімат, температура та кузов
433 двері: XLSX 80 FL,40 FR,20 RL,10 RR,08 hatch; зовнішні джерела суперечать сторонам, цільові марковані записи мають пріоритет. Stock UART копіює high nibble, тому hatch08 може втрачатися. D3 ручник01, reverse02, high beam40 кандидати; dipped/parking невідомі.
Температура XLSX raw/4+4 не підтверджена; stock ambient C2=(((D5&3)*64)+(D6>>2)+40)&255, позитивний кандидат C2−100. PJCAN D1.0/D5.0 control, D2/D6 magnitude; знак/масштаб потребують перевірки. Не використовувати неперевірену cabin formula.
2A0 setpoint t=10*(D1>>4)+(D1&15); кандидат t+0.5 якщо D2&38, D3&78==0 special FE. D0 AMB bit1. Іконки, вентилятор, A/C, напрямки потребують фізичної звірки. [XLSX](research/can/DROPBOX_MAZDA3_XLSX.md), [CAN reference](research/can/MAZDA3_BK_2007_CAN_REFERENCE.md), [PJCAN](../research/pjcan/CAPABILITIES.md).

## 9. Android та UART
Stock Raise recovered RX dispatch 15 IDs: 086,285,2A0,39E,3F3,400,401,433,43E,445,470,482,48B,79D,7FF. 201 відсутній у цій таблиці; stock миттєва швидкість/RPM не підтверджені. FC40 — БК, не speed/RPM. Mode1 2E ID LEN DATA complement sum; mode2 FC LEN+3 ID DATA additive sum, 8 data -> 0B. [UART](research/protocol/RAISE_UART_COMMANDS.md), [speed](research/can/RAISE_SPEED_RPM.md).
Android тестер і dashboard — окремий шлях; показувати raw, decoded, unavailable, freshness. [Stable dashboard](research/android/BK_STABLE_DASHBOARD.md). Не видавати demo launcher за live CAN. AutoCANUpgrade MT8163 /dev/ttyS2, fallback baud 38400; це шлях updater, не доказ усіх runtime налаштувань. Updater може видаляти /mnt/sdcard/raise перед пошуком. Не змішувати IAP D9/69 з runtime FC/FD.

## 10. План без повторів
1. Врахувати вже отриманий результат [розширеного startup audit](https://github.com/14vvp93/mt8163_canbus/actions/runs/51123191053), перевірити 58C та перехідні 50C, перші 401/28F, 400, маркери і втрати. Відсутність у неповному записі не доводить відсутність на шині.
2. Перевірити актуальний CI startup trial, точний deployed commit та фізичний результат; не повторювати steady-state 50C.
3. Порівняти початковий стан DIS і повний press/release, 401/400 feedback. Підтвердити джерело кадрів, не вводити 501/511/58C без доказів.
4. Пасивний декодер: розширити перевіреними 201/265/285/400/420/433/2A0, invalid/stale, raw unknown. Калібрувати спірні поля.
5. Зберігати таблицю фізичних результатів і CI окремо; один новий фактор на тест.
6. Не повторювати архівний аудит без конкретної нової гіпотези. Власник погодив припинення аналізу 12 великих залишкових файлів public_worker.

## 11. Висновок
Найсильніший доказ: Raise вже відтворював чотири 28F SimpleSoft, але дисплей залишався в іншому стані. Це підтримує пошук передумов/ініціалізації, не доводить конкретну відсутню команду. XLSX корисний як каталог, а не незалежне підтвердження BL-подібних startup повідомлень. 400 дає альтернативний пасивний шлях відображення БК в Android. Прошивка та апаратні налаштування цим звітом не змінені.

## 12. Перевірений результат розширеного аудиту записів
[CI 51123191053](https://github.com/14vvp93/mt8163_canbus/actions/runs/51123191053) success. Вісім записів, з них чотири дуже короткі (7/35/19/11 кадрів). Три довгі SimpleSoft: 13961/7583/5397 кадрів, 50C відповідно134/71/51, медіани619.68/619.45/618.39мс. Усі256 payload110200; 0C0100/010200 відсутні. 58C відсутній у всіх восьми записах. Raise latest5098 кадрів без50C. Це не доводить відсутність при електричному startup поза записом. Clock capture132/134 найближчих501 мають110200, не доказ спільного передавача. Не повторювати ізольований steady-state50C як нову гіпотезу.

## 13. Доповнення після ревізії
- ADC selector4 bins112–379 VOL-,380–751 VOL+,752–1218 scan,1219–1822 preset,1823–2463 MODE,2464–3086 mute,3087–4095 idle. Модель1кОм не фізичне вимірювання BK. CAN470 тільки00/30/31/08, не MODE/PREV/NEXT.
- SimpleSoft Mazda14 UART16 speed/RPM candidate,20 keys,24 doors with D0 bit0 gate; Raise Old12 keys,40 doors/trip depending framing,21 climate,27 ambient. Не змішувати профілі. Door gate не доведена причина відсутності дверей.
- PJCAN scanner06 337B,16 records,500ms poll, not lossless. D1 API temperature not CAN ID. No confirmed BK cabin DID; BL formula raw/4+3.5 not calibrated.
- Stock code classification100%, candidate code93.01%,300 unknown-only contexts. CAN buffers512 each UART RX512 TX256. No semantic closure or guaranteed malformed-input safety.
- Migration178 files includes code/JSON,20 excluded; pinned source dedup only, current hashes not rechecked. Ten excluded CAN/EATC/PJCAN archive documents reviewed separately.
- public_worker five mixed documents screened by relevant terms, not full reads; MANIFEST-SUMMARY спочатку повернув404, згодом прочитаний за правильним шляхом; CONTROL_CAR_CLIMATE permission не доказ CAN реалізації. No new firmware or hardware work.

## 14. Індекс пакетних звітів (33)
- [MASTER_REVIEW_ARCHITECTURE_UK.md](research/MASTER_REVIEW_ARCHITECTURE_UK.md)
- [MASTER_REVIEW_ARCHIVED_CAN_UK.md](research/MASTER_REVIEW_ARCHIVED_CAN_UK.md)
- [MASTER_REVIEW_ESP32_SCOPE_UK.md](research/MASTER_REVIEW_ESP32_SCOPE_UK.md)
- [MASTER_REVIEW_MIGRATION_UK.md](research/MASTER_REVIEW_MIGRATION_UK.md)
- [MASTER_REVIEW_PUBLIC_WORKER_UK.md](research/MASTER_REVIEW_PUBLIC_WORKER_UK.md)
- [MASTER_REVIEW_STATUS_UK.md](research/MASTER_REVIEW_STATUS_UK.md)
- [MASTER_REVIEW_ANDROID_BRIDGE_UK.md](research/android/MASTER_REVIEW_ANDROID_BRIDGE_UK.md)
- [MASTER_REVIEW_ANDROID_FIELD_UK.md](research/android/MASTER_REVIEW_ANDROID_FIELD_UK.md)
- [MASTER_REVIEW_BK_REFERENCE_UK.md](research/can/MASTER_REVIEW_BK_REFERENCE_UK.md)
- [MASTER_REVIEW_CAN_HANDLERS_UK.md](research/can/MASTER_REVIEW_CAN_HANDLERS_UK.md)
- [MASTER_REVIEW_CAN_TRANSPORT_UK.md](research/can/MASTER_REVIEW_CAN_TRANSPORT_UK.md)
- [MASTER_REVIEW_TELEMETRY_UK.md](research/can/MASTER_REVIEW_TELEMETRY_UK.md)
- [MASTER_REVIEW_CLIMATE_SPI_UK.md](research/display/MASTER_REVIEW_CLIMATE_SPI_UK.md)
- [MASTER_REVIEW_HVAC_COMPOSITION_UK.md](research/display/MASTER_REVIEW_HVAC_COMPOSITION_UK.md)
- [MASTER_REVIEW_LCD_ADDENDUM_UK.md](research/display/MASTER_REVIEW_LCD_ADDENDUM_UK.md)
- [MASTER_REVIEW_LCD_SOURCES_UK.md](research/display/MASTER_REVIEW_LCD_SOURCES_UK.md)
- [MASTER_REVIEW_NATIVE_BC_UK.md](research/display/MASTER_REVIEW_NATIVE_BC_UK.md)
- [MASTER_REVIEW_PJCAN_UK.md](research/display/MASTER_REVIEW_PJCAN_UK.md)
- [MASTER_REVIEW_STARTUP_UK.md](research/display/MASTER_REVIEW_STARTUP_UK.md)
- [MASTER_REVIEW_STOCK_RENDER_UK.md](research/display/MASTER_REVIEW_STOCK_RENDER_UK.md)
- [MASTER_REVIEW_CAN_CLOCK_IRQ_UK.md](research/hardware/MASTER_REVIEW_CAN_CLOCK_IRQ_UK.md)
- [MASTER_REVIEW_SERVICE_AVR_UK.md](research/protocol/MASTER_REVIEW_SERVICE_AVR_UK.md)
- [MASTER_REVIEW_UART_UK.md](research/protocol/MASTER_REVIEW_UART_UK.md)
- [MASTER_REVIEW_IAP_UK.md](research/recovery/MASTER_REVIEW_IAP_UK.md)
- [MASTER_REVIEW_KEY_TRANSPORT_UK.md](research/recovery/MASTER_REVIEW_KEY_TRANSPORT_UK.md)
- [MASTER_REVIEW_RELIABILITY_UK.md](research/recovery/MASTER_REVIEW_RELIABILITY_UK.md)
- [MASTER_REVIEW_RESIDUAL_REFERENCE_UK.md](research/recovery/MASTER_REVIEW_RESIDUAL_REFERENCE_UK.md)
- [MASTER_REVIEW_RUNTIME_UK.md](research/recovery/MASTER_REVIEW_RUNTIME_UK.md)
- [MASTER_REVIEW_STATIC_RUNS_UK.md](research/recovery/MASTER_REVIEW_STATIC_RUNS_UK.md)
- [MASTER_REVIEW_UPDATER_BOUNDARY_UK.md](research/recovery/MASTER_REVIEW_UPDATER_BOUNDARY_UK.md)
- [MASTER_REVIEW_V0113_FOUNDATIONS_UK.md](research/recovery/MASTER_REVIEW_V0113_FOUNDATIONS_UK.md)
- [MASTER_REVIEW_V0113_INTEGRATION_UK.md](research/recovery/MASTER_REVIEW_V0113_INTEGRATION_UK.md)
- [MASTER_REVIEW_UK.md](../research/pjcan/MASTER_REVIEW_UK.md)

Індекс перевірено за поточним деревом main. Це кількість звітів, не унікальних першоджерел. Реєстри нижче визначають межі завершеної консолідації; точна кількість повністю прочитаних унікальних першоджерел не встановлена.

## 15. Остаточна звірка обсягу
- [Основний реєстр](research/AUDIT_LEDGER_RECONCILIATION.md): 331 Markdown, 304 згадки за назвами, 27 без збігів. [Рішення щодо 27](research/AUDIT_LEDGER_RESIDUAL_SCOPE.md): 3 повністю, 3 частково, 21 виключено за тематикою назви. Збіги не доказ читання.
- [public_worker](research/AUDIT_LEDGER_PUBLIC_WORKER.md): 83 текстові файли, 12 повністю, 5 частково, 11 SHA-дублікатів, 43 виключено, 12 відкладено за погодженням власника. Не вважати останні прочитаними.
- [ESP32](research/MASTER_REVIEW_ESP32_SCOPE_UK.md): 3 релевантні документи, 5 виключено. Архівна міграція 178 файлів не дорівнює 178 документам.

## 16. Доповнення до каталогу та межі доказів
| ID | Відоме зі штатного Raise або зовнішнього джерела | Межа |
|---|---|---|
|086|арифметика modulo65536(7744−10*raw), selector1 correction8192|фізичні одиниці невідомі|
|39E|D2 bit7 fallback reverse до433|не переносити GH автоматично|
|3F0|штатний запит service, запис200004F0|не INFO|
|3F3|UART31 staging|семантика часткова|
|43E|D4 bits4/5/2/3 -> flags7/6/5/4; bit3 OR D4.0/D5.7; bit2 D4.1|не всі фізичні назви відомі|
|445|UART33/32, F(0)=FF else x−1|не БК команда|
|470|00/30/31/08, UART12|не MODE/PREV/NEXT|
|482/48B|маски налаштувань|фізичні назви не встановлені|
|480/489/49A|UART83 породжує CAN DLC8|не LCD|
|79D|D0 bit2 reverse candidate, PC13 gate|фізична полярність невідома|
|7FF|зареєстрований no-op|не телеметрія|
|423|Mazda6 GH speed/RPM/coolant|не BK|
|38A/3BA|PJCAN registered / shared climate|не підтверджено для BK|

400: FFFE unavailable; 270F у Raise capture не трактувати як достовірну витрату. 433 D2/D6 cabin/ambient кандидати, D2=08 постійний у BK evidence; не підміняти cabin значенням ambient. 420 D1 distance і D2 fuel scale не калібровані. 460 belt flags PJCAN D1 bits5/6 лише кандидати. 28F D4.7 change/content, не доведений DIS enable. 292 constant не команда з установленою семантикою.

## 17. Матриця доказів та стратегія Raise
| Факт | Статус |
|---|---|
|SimpleSoft перемикає штатний БК на цільовому авто|фізичний результат власника|
|Raise відтворює чотири 28F SimpleSoft, CLOCK працює|лог + фізичний результат|
|Короткий INFO Raise не перемикає БК при ON|фізичний результат|
|Окремий 50C і групування 292 вирішують проблему|спростовано для випробуваних варіантів|
|DIS ON окрема команда|не встановлено|
|PJCAN локальний mapper без401 gate|статичний доказ, перенесення не допомогло|
|ADC selector4 відповідає ladder BK|статична модель, не wiring proof|
|V0112 backup дві однакові копії|документована перевірка, restore не доведено|

Рішення: залишити V0113 stock-preserving базою; не починати з нуля. Розділити штатний DIS і Android пасивний БК. Для DIS пріоритет — зіставлення повного стану від wake до першого успішного короткого INFO, з точним deployed commit, 401/400 feedback та встановленням джерела кадрів. Не додавати невідомі CAN ID і не повторювати вже невдалі варіанти. Для Android — пасивні 201/400/420/433/265/285/2A0, raw + freshness, окремі профілі UART. Фізичний тест тільки після перевірки CI та одного визначеного нового фактора. Ця стратегія є рекомендацією, не новим фізичним результатом.

## 18. Повний корпус пакетних звітів
Історичні результати нижче збережено без втрати деталей; актуальні висновки у розділах 1–17 мають пріоритет. Повтори збережені для простежуваності. 

---

## 18.1. docs/research/MASTER_REVIEW_ARCHITECTURE_UK.md

Джерело blob: `df85decd6457a774c698b84890bd3a3500d3c31c`

## Ревізія архітектури та правил — 6 документів
- [AGENTS](../../AGENTS.md): current stock-preserving V0113, V0112 recovery, main only, GitHub Actions, preserve qualified functionality, isolate diagnostics, Java17 API28, no unapproved physical operations.
- [README](../../README.md): standalone Raise research, firmware/arm_probe, android/core, host, uart, tools/reverse; pinned public_worker8794b5e evidence. Historical no APK statement superseded by test APK.
- [Android README](../../android/README.md): nine raw groups201/420/265/433/285/400/460/2A0/295; 3s host timeout plus firmware freshness; no competing ttyS2 reader. Historical offline-only transport superseded by bridge field tests.
- [Architecture](../ARCHITECTURE.md): current V0113 stock preserving, native COBS CRC16 19200 8N1 future only; canonical n12_app/core/runtime/telemetry/protocol, native_session.mjs, n12_lcd.h. Core-only profile excludes exploratory gesture/local numeric routes, retains freshness and transport. No offline qualification implies physical delivery.
- [Roadmap](../ROADMAP.md): staged recovery, passive telemetry, foreground owner, TX queue, placement, functional integration. Actual V0112 backup obtained; physical restore not verified in this document. INFO short ON, preserve MODE and 10s timeout, NEXT advance PREV-long reset, no guessed DIS enable; PJCAN/292/startup trials listed, later field evidence supersedes proposals. Historical Android deferral not current prohibition on existing test APK. 116KiB numerical loader limit not permission. 
- [Reverse tools](../../tools/reverse/README.md): read-only UPG codec, sparse disassembly, SHA-pinned inventory and two 128KiB backup comparison. Codec roundtrip not flashability. No new computation or firmware changes.
Six documents reviewed, remaining STATUS/MIGRATION large documents require separate passes. Cross-repository review incomplete.

---

## 18.2. docs/research/MASTER_REVIEW_ARCHIVED_CAN_UK.md

Джерело blob: `bc43fe454d1a78921ba0a93d04887e897333085c`

## Архівний CAN/EATC/PJCAN — 10 документів
Source pinned public_worker 8794b5ec1453aa452e69715e7d7fa41903d7782c, artifacts/AutoCan/research. All ten fetched fully.
- MAZDA_PROTOCOL_COMPARISON: AutoCAN41.0.1.20260427 Mazda14 IDs37,12326–12329,14011–14012; Raise mixed1870/1871/1873/1874/1891/1921/1979/1980/6481/6482/6756; old1876/1877. UART16 LE speed/100 and RPM inferred, signed aget-byte DEX confirmed multiply256 not unsigned. UART24 D0 bit0 gate, bits2..7 hood/trunk/RL/RR/FL/FR. MODE key11->285->314 not INFO. SimpleSoft default2E/38400 not measured. FD40 doors distinct FC40 trip.
- RAISE_BK_CABIN_SENSOR_DIAGNOSTIC_EVIDENCE: B1251 open/B1253 short, U0140/U0155/U0184/U0516. No numeric BK DID.
- RAISE_BK_EATC_DIAGNOSTIC_COVERAGE: Autel2.22 p27 EATC live data EU/general ZJ2003–06 and Z6/LF2007 other market; CanDo11.30 p124 2006 LF no live data. FORScan discovery not sensor support. No exact target request.
- RAISE_PJCAN_ALTERNATIVE_CABIN_SOURCE: BL433 D2/D6 raw/4+3.5 tentative; BK D2=08 constant gives5.5 without reference; Raise ignores D2. Later decoded archive supersedes early no plaintext statement.
- RAISE_PJCAN_BK_TEMPERATURE_GATING: BK/BL/CX7_REST UI, independent isIn/isOut, bitset order not independently validated.
- RAISE_PJCAN_BINARY_AUDIT: 4.1.7.243 1187840B SHA c1746c63f749211308bd57d024724b187781ebfe9885c34294567584101446e6 entropy7.999833, not cipher identification.
- RAISE_PJCAN_COMPARISON: API91 engine25B, B1 movement9B, C1 sensors1B, D1 temperature; these not CAN. Manuals unavailable in historical review. Later old gzip firmware decoded separately.
- RAISE_PJCAN_CORPUS_AUDIT: five protected-looking images1134592–1187840B entropy7.999826–7.999865 no repeated aligned16B blocks. Not proof of cipher.
- RAISE_PJCAN_SCANNER_AND_BK_DIAGNOSTIC_MAP: API06 count+16*21=337B, API07 enabled/shutdown default5 unknown unit. Poll500ms nominal32 records/s not lossless. UI treats timestamp ms but actual device units unknown, export omits DLC/direction, cloud batches30. IC DataLogger ODO COUNT/TACH/SPEEDOMETER/ECT_GAUGE/CCNT_HE/NUMKEYS not passive IDs. Generic EATC733 configuration candidate not verified request address. No guessed requests.
- RAISE_PJCAN_TEMPERATURE_PROTOCOL: API D1 new3B flags+signed int8 in/out for major>=4 AND minor>=1 AND build>=2; old4B signed int16, outside/10 valid, inside not marked valid. D3 view. IV and encrypted chunks<=496, device decrypt suggested not proven cipher.
Conclusion: archive adds UART profile distinctions, door gate and diagnostic coverage; no new verified native BC switching or cabin PID. No new firmware/APK changes or live tests. Global audit count remains provisional.

---

## 18.3. docs/research/MASTER_REVIEW_ESP32_SCOPE_UK.md

Джерело blob: `6016434eeb310a981fe59c3c50d22fe6b1208e88`

## Уточнений обсяг аудиту та ESP32
Owner-approved scope: mt8163_canbus, public_worker (CAN-related only), mt8163_esp32. Exclude mt8163_launcher, mt8163_tools and their mirrored documentation. External Mazda CAN sources retained.
ESP32 tree has eight text paths. Three CAN documents fully read:
- [README](https://github.com/14vvp93/mt8163_esp32/blob/main/README.md): current USB-only, queue4096, RX/USB separate cores; GPIO4 disconnected CTX pulled high, GPIO6 unwired. Historical WiFi/1024 USB queue text superseded. Device receive timestamps microseconds since boot, host receipt not wire time; sequence and loss counters, marker ACK processing time. Stable-bit wizard 17 two-second windows, five reverse cycles, two negative controls, >=3 samples per state; numeric three training points + holdout, 8/16-bit signed/unsigned endian affine candidates. No automatic physical validation.
- [FLASH](https://github.com/14vvp93/mt8163_esp32/blob/main/docs/FLASH.md): provisional ESP32-S3 4MiB profile, historical WiFi instructions superseded, no new flash.
- [Strategy](https://github.com/14vvp93/mt8163_esp32/blob/main/docs/RESEARCH_STRATEGY.md): MS125/HS500 distinct; 201 RPM BE0..1 speed BE4..5 /100 candidate; 420 D0-40 and D2 counter uncalibrated; 433 D0 bit7 door and D3 bit6 high beam candidates;265 D0 bit5 left indicator candidate. Historical confidence superseded by later target captures where available. Separate passive CAN, diagnostic PID and UART. Evidence status unknown/candidate/observed/verified_on_target/rejected. Five reverse cycles across two clean sessions, three numeric training points plus independent holdout. No cross-bus latency inference from sequential captures. Retain original CSV, hashes, boot boundaries and loss counters. TWAI listen-only erratum requires hardware isolation. CI50306874920 historical software pass.
Remaining five ESP32 text paths are two CMakeLists, requirements and two SWD readmes; excluded from CAN signal/BC semantic scope, not marked read. No new hardware tests. Prior 417 denominator obsolete after scope change; exact global audit ledger reconciliation pending. No firmware modifications.

---

## 18.4. docs/research/MASTER_REVIEW_MIGRATION_UK.md

Джерело blob: `57afcca38b7b3cd9390966568d9716707d80ec4f`

## MIGRATION — аудит маніфесту
[Manifest](../MIGRATION.md): 65500 characters, 178 mapping rows, 20 excluded entries. Import #1 publication failed due workflow permission; #2 succeeded. Pinned archive 8794b5ec1453aa452e69715e7d7fa41903d7782c. Manifest declares byte-identical imports at migration time; current HEAD equality not independently rehashed. Avoid rereading same pinned source where destination already reviewed. 178 includes code and JSON, not 178 documentation files.
Important excluded source documents still require scope review: MAZDA_PROTOCOL_COMPARISON, RAISE_BK_CABIN_SENSOR_DIAGNOSTIC_EVIDENCE, RAISE_BK_EATC_DIAGNOSTIC_COVERAGE, RAISE_PJCAN_ALTERNATIVE_CABIN_SOURCE, RAISE_PJCAN_BINARY_AUDIT, RAISE_PJCAN_BK_TEMPERATURE_GATING, RAISE_PJCAN_COMPARISON, RAISE_PJCAN_CORPUS_AUDIT, RAISE_PJCAN_SCANNER_AND_BK_DIAGNOSTIC_MAP, RAISE_PJCAN_TEMPERATURE_PROTOCOL. Source archive links in manifest. NEXT_CHAT_HANDOFF and RESEARCH_STATUS/INDEX historical; external bootloader/Toyota/VW only relevant if CAN-specific. Four excluded code/JSON files not documentation.
Manifest inspected structurally, mapping names and exclusions; no claim of independent hash validation or complete semantic review of mapped files. No firmware changes. Prior global count not reconciled.

---

## 18.5. docs/research/MASTER_REVIEW_PUBLIC_WORKER_UK.md

Джерело blob: `f5de15c134241f167c696386b8c53e2ebcd37954`

## public_worker — пакет 1
Inventory: 79 md/txt/rst paths. Six files read completely, eleven exact SHA duplicates identified (temp/mt8163_tools-development/docs/ mirrors docs/): ARCHITECTURE, BLUETOOTH_BINDER_CONTRACTS, PROJECT_COMPREHENSIVE_SUMMARY, SOURCE_INFO_FIRMWARE_ANALYSIS, hooks/LSPOSED, modules/accessory/ANALYSIS and BLUETOOTH_SERVICE, modules/events/ANALYSIS, modules/voltage/ANALYSIS, LSPOSED and SYSTEM_SERVER. Duplicate content still requires canonical review where relevant.
### Read
- artifacts/AutoCanUpgrade/README.md: static JADX/APKtool, smali authoritative.
- artifacts/AutoCanUpgrade/reports/ANALYSIS_UK.md: MT8163 ttyS2, fallback38400 not runtime19200, RX512/ring1024; Raise folder raise (not rise), SimpleSoft simpplesoft .UPDE. Startup deletes /mnt/sdcard/raise before scan; first matching filename substring, no model validation. Handler4 idle1000ms not error. D9/69 complement checksum, report selector02 conflicts with earlier archived DEX08, retain version distinction; block BE24, no Android signature validation. Later loader audit resolves additive integrity. No new live update.
- artifacts/AutoCanUpgrade/reports/APK_CONTENTS.txt: 20 archive entries, classes.dex633216 bytes.
- artifacts/AutoCanUpgrade/reports/HANDLER_INDEX.txt: generated index of queue idle/send paths, not independent evidence.
- docs/hooks/LSPOSED.md: system_server McuService.onBattery subCmd3 unsigned param0/10; after-hook preserves stock low voltage logic, offset applied to field. MCU packet not proven CAN voltage.
- artifacts/framework/README.md: generated report run44771655098, no semantic findings.
### Remaining
Large framework MCU report (5.45MB), raw strings (20.14MB), VDEX dependencies (4.40MB), logcats and generated indexes require targeted CAN extraction; not marked read. Bluetooth/media/audio excluded from report scope, but mixed documents need relevant-section review. No firmware changes. Six read + eleven duplicate paths identified, not seventeen new unique reads. Full audit incomplete.

---

## 18.6. docs/research/MASTER_REVIEW_STATUS_UK.md

Джерело blob: `9fdadced448b624be3cefd56b89d8e75aa4bc07e`

## STATUS.md — повна ревізія журналу
Source [STATUS](../STATUS.md), read in three contiguous character ranges 0–18000,18000–36000,36000–end.
- Historical migration 8794b5e / import48806013077. Correct 28F source bit5->D4.4/D7.2, bit6->D4.3/D7.4. ADC selectors4/10, 39 callbacks not43. Candidate byte coverage93.01%, not semantic closure.
- Offline #40–47 stock UART/CAN/state/service/ADC models; #62–109 source arbitration, bounded transport, lifecycle, loss, freshness and stack optimization. BSS1232 historical, UART batch frame144->56, scheduler step256->176 then104. No measured hardware throughput.
- #110–120 passive motion, body arbitration, ambient, typed snapshots and public replay14292 MS frames,7 sessions,29088 identical UART bytes. Short401 DLC1..8 zero fill, presence distinct from D3 flag.
- #120 onward INFO pulse/gesture/local LCD experiments isolated; no native reset qualification. Core profile CI49780737700/49780737665 identical synthetic/public traces267033/338670 bytes; full/core BSS1408/1344, text12242/10782. Later stock-preserving V0113 selected.
- Actual owner V0112 two131072-byte reads,256 CRC blocks, loader identical reference, 15 dispatch IDs and08002D26 observer confirmed. Restore not demonstrated. Historical loader absent statements superseded.
- V0113 package4 dry-run3320 flash/142 RAM, package9 active5612/232; later optimization documented separately. No blanket flash approval from CI.
- INFO long press clock rounding is OEM-consistent; short page switching failed. Persistent UART06 LEN04 missing P1 reads stale20000D0C confirmed static, causality unproven. Center label independent of left trip values; short MODE exits,10s idle timeout.
- PJCAN trial #121 failed native switching despite accepted queue. Independent sender, A0/20 release variants, grouped100-tick scheduling explored. Owner ON capture matches four SS28F payloads, 400 unchanged. SS extra50C and different501/511/401,292 cadence mismatch; 295 matches. Group and startup trials documented separately; later physical failure supersedes pending notes.
- STATUS ends at integration #141 active link236B over6144; offline368/public98 passed. GC change proposed, not current HEAD status. Do not treat historical CI pending as present failure.
No firmware changes. One complete document added to review count; global ledger reconciliation pending.

---

## 18.7. docs/research/android/MASTER_REVIEW_ANDROID_BRIDGE_UK.md

Джерело blob: `839af9fa6da3b764c8f7200f3ccb68069430a37c`

## Ревізія Android CAN bridge, LCD та клімату
20 документів прочитано повністю; частина загальної ревізії.
- [Binder contract](AUTOCAN_CUSTOM_BINDER_CONTRACT.md): pinned public_worker 8794b5e, CanService DATA_CTRL_SERVICE, ICustomDataServices transactions1 String,2 byte[],3 register,4 unregister; callbacks1/2. Stock TX logging only. LSPosed bridge required, single UART owner.
- [Cabin temperature](BK_CABIN_TEMPERATURE.md): OEM actual cabin sensor distinct from setpoint; DTC B1251/B1253, ignition fault substitutes25C, running fault holds last. OEM MS chart lists ambient and AC but not cabin. 295/2A0 no verified actual cabin mapping. FORScan Lite EATC PID selection unavailable per owner; Autel coverage claims vs XTOOL absent live data, no validated diagnostic address/PID. Read-only validation needed.
- [Data render fix](BK_DATA_RENDER_FIX.md): overescaped regex and literal newline caused blank DATA candidate; fix delimiter, physical pending.
- [Stable dashboard](BK_STABLE_DASHBOARD.md): fixed26dp rows, two columns, unavailable dash, no new decoding.
- [Basic tester](N12_ANDROID_BASIC_TESTER.md): standalone APK, LSPosed com.hcn.autocan, bench firmware required for BK reports; raw groups, candidate door mask, engine/coolant/fuel, LCD and export.
- [Binder client](N12_ANDROID_BINDER_CLIENT.md): explicit binding, transactions2/3/4, generation guard, unregister/unbind, synchronous latency concern.
- [Bridge boundary](N12_ANDROID_BRIDGE_BOUNDARY.md): validate exact BK control, strip FD/checksum for stock packer, validate complete FC report; no arbitrary UART.
- [Bridge RX](N12_ANDROID_BRIDGE_RX.md): authorized callback separate from stock map, profile/update guard, one pending delivery, one-way transaction2, drops on backpressure.
- [Bridge TX](N12_ANDROID_BRIDGE_TX.md): exclusive UID/package, mixed packet type3, exact Mazda decoder, update guard, synchronized stock sendData; historical package-only authorization superseded.
- [LCD body](N12_ANDROID_LCD_BODY.md): LEN15 CMD07 12 printable ASCII padded spaces, stock packer adds FD/checksum.
- [LCD live](N12_ANDROID_LCD_LIVE.md): valid BK session and captured successful stock source required, one write, 5s restore attempt, next stock write wins; manual restore/STOP/unregister attempt restoration. Binder string1 BK_LCD_SET:/BK_LCD_RESTORE only, signed client. Host write not LCD ACK; link loss may prevent restoration.
- [LCD overlay](N12_ANDROID_LCD_OVERLAY.md): pure Java state, latest original, commit only successful writes; historical model not live hook.
- [Live UI](N12_ANDROID_LIVE_UI.md): explicit foreground session, connect/RX timeout3s, keepalive1s, manual HEX disabled.
- [Reconnect](N12_ANDROID_RECONNECT.md): distinct ServiceConnection/callback generation, reject late events, no auto restart.
- [Signature](N12_ANDROID_SIGNATURE.md): SHA256 single signer module archive path from LSPosed initZygote vs installed client, exclusive UID/package, fail closed; no fixed release cert, Android9 validation pending.
- [State wiring](N12_ANDROID_STATE_WIRING.md): same live/replay state, expiry500/2000ms, duplicates do not renew contact, reject counters, snapshot watchdog cannot cancel blocked Binder.
- [Stock RAW](N12_ANDROID_STOCK_RAW.md): private callback5, non-BK unpacked vendor buffers not raw CAN/wire UART,2..256 bytes,100ms throttle,64 cache, lossy; BK session required.
- [Tester handoff](N12_ANDROID_TESTER_HANDOFF.md): CI50683705185/50683705197 passed, history32KiB, diagnostics retained, raw500ms sampling may miss events.
- [Test markers](N12_ANDROID_TEST_MARKERS.md): manual HEX removed, timestamped user markers in bounded log, no new adapter commands.
- [Transport thread](N12_ANDROID_TRANSPORT_THREAD.md): HandlerThread single owner, immutable UI snapshot, queued STOP, no hard Binder timeout, firmware watchdog fallback.
### Conclusions
Distinguish stock unpacked data, raw CAN, host UART write and physical LCD response. No validated cabin temperature formula. All CI historical; no new physical tests or firmware changes. Full cross-repository review incomplete.


---

## 18.8. docs/research/android/MASTER_REVIEW_ANDROID_FIELD_UK.md

Джерело blob: `12acf619e3474d3c6219f0cb0334eac049409ffd`

## Ревізія Android: польові тести, INFO, заміна AutoCAN
31 документ прочитано повністю. Історичні результати, не нові випробування.
### CAN, INFO, state
- [Vehicle state](N12_ANDROID_VEHICLE_STATE.md): nine slots, expiry500/2000ms, duplicate rejection, modulo256 gaps not proven UART loss, full wrap ambiguous.
- [Dashboard](N12_DASHBOARD.md): engine/trip/body/climate, diagnostics separate, calibration asterisk.
- [Decoded APK](N12_DECODED_TEST_APK.md): native INFO 05060080/05060000, nine slots, orientation and physical scaling provisional.
- [Second vehicle test](N12_SECOND_VEHICLE_TEST.md): owner FL433 D0=80, FR40 candidate, hatch08 candidate, rear unverified; ACC201 words8000 unavailable,420 D0 FF unavailable, ON zero valid; nine INFO requests no change.
- [INFO counters](N12_INFO_COUNTERS.md): eight u32 SWD counters, marker1 events MODE/PREV/NEXT, blocked, installed, attempts, accepted, rejected; no bus ACK.
- [Gate trial](N12_INFO_GATE_FIELD_TRIAL.md): remove recurring401 freshness only, retain initial CF and guards; owner no change.
- [Idle return](N12_INFO_IDLE_RETURN.md): 20/A8/A0/20, preserve record byte19; all256 D4 values, MANYA inspired not SS proof.
- [Independent payload](N12_INFO_INDEPENDENT_PAYLOAD.md): full 28F template, 200/1500 ticks, CF retained. 2026-12-21 ON no switch; valid2070 invalid0 gaps611 stale9 rejected0, six INFO pages null. 400=0024FFFE00480112 avg7.2 range274 avg speed36. B1 stock FD vs expected FC explains missing diagnostic path, not BC failure; exact flashed image unverified.
- [TX snapshot](N12_INFO_TX_SNAPSHOT.md): slots13/14 latest accepted low/high28F, not chronological or physical TX.
- [UART diag](N12_INFO_UART_DIAG.md): B1 slots9..12 pairs LE u32, rotate500 ticks, queue headroom, independent sequence; historical actual send test absent.
- [UART field test](N12_INFO_UART_FIELD_TEST.md): 100/200/2000ms blocked before TX by baseline/busy; replace baseline with documented native bodies; no physical proof.
- [Java keys](N12_JAVA_KEYS.md): Java17 core, API28 target,1200 hold/5000 idle/stuck, release-triggered long action, duplicate suppression, cancellation, typed disabled-by-default action router,20008 boundaries; no platform execution.
- [SimpleSoft10501](N12_SIMPLESOFT_10501_UART.md): M3_XP02 OpelGeneral packet2, CLOCK FD0506150020, SET FD0506160021, release FD050600000B, ACC ON FD0504000009 OFF FD050401000A, BE SUM16, 200ms repeat. Owner confirms switch/reset, SET candidate INFO equivalent, threshold unknown, UART not CAN. OwnerAutoCan3fffa8c matches.
### Host protocol and migration
- [Replacement audit](RAISE_AUTOCAN_REPLACEMENT_AUDIT.md): MT8163 ttyS2 direct, primary ring3072/read2048, boot restart, update request/release coordination, mixed type3/old type1 19200. Preserve system keys/media/ACC/reverse/climate, no concurrent reader, DAC/SELinux/native lifecycle unverified.
- [DEX branch](RAISE_FC_DEX_BRANCH_VERIFIED.md): original classes9.dex ParseData unknown FC returns, only12/29/32/40 handled. Supersedes JADX uncertainty, auxiliary decoders still unverified. FYT79/589903 same callback,65827 different38400 protocol, not MT8163 compatibility proof.
- [FC boundary](RAISE_FC_EXTENSION_HOST_BOUNDARY.md): mixed callback ack0 no ACK write; 15360 synthetic FC frames lengths1..60, zero payload fails inferred stock parser. Unknown FC main decoder uncertainty superseded by DEX; aux dispatch remains. DE test only, not allocated.
- [Independent parser](RAISE_INDEPENDENT_UART_PARSER.md): explicit standard/mixed,64-byte bound,28681 assertions, empty payload mathematically accepted not stock parity, corrupted length recovery needs reset policy.
- [MT8163 integration](RAISE_MT8163_INTEGRATION_AUDIT.md): three archived logs1660 chunks35209 bytes817 standard frames all FD090000000000000009, zero mixed, no semantic Raise proof; one SS profile, two logs retrieval failed. MCU service key injection API permission unverified. Outdoor broadcast hcn.air.outdoor_temp extra hcn.air.extra.outdoor_temp.
- [Stock decoder](RAISE_STOCK_HOST_DECODER.md): mixed FC40 four doors+trip, old FD40 six doors no trip; FD21 climate, FD27 raw/2-40 ambient, mixed AMB provisional,29/31 unresolved fixed FD; key12 values12/13 reversed old vs mixed; steering raw LE center7744 not degrees.3119 synthetic assertions, no actual cabin/speed/RPM proof.
### Updater transport: adjacent scope, not BC algorithms
- [Bench service](N12_BENCH_SERVICE.md): foreground,10min wakelock, explicit confirmation, disconnect barrier, no automatic AutoCAN stop/restart.
- [Fault regression](N12_FAULT_REGRESSION.md):11 fake scenarios, corrected mode6 expectation.
- [Final bench audit](N12_FINAL_BENCH_AUDIT.md): three sizes21920/27740/28800, PTY RPC/termios tests, physical UART/root/SELinux/power loss unverified.
- [Firmware panel](N12_FIRMWARE_PANEL.md): SAF UPG/SHA, integrity not authenticity, no UART.
- [Frame parity](N12_FRAME_PARITY.md):800 deterministic vectors vs Python, not physical timing.
- [Native audit](N12_NATIVE_AUDIT.md): partial writes/EAGAIN POLLOUT, tcdrain before baud switch, exclusive ownership, kernel stall unverified.
- [Package guard](N12_PACKAGE_GUARD.md): owner no fixed size allowlist, bounds/alignment/SHA retained.
- [Python parity](N12_PYTHON_PARITY_AUDIT.md): buffered parse before read, progress1s, transfer300s, helper exit/restore checks.
- [Recovery](N12_RECOVERY.md): pending SHA, explicit same-image recovery, clear only success+close,10s RPC watchdog, physical recovery unproven.
- [Session parity](N12_SESSION_PARITY.md): virtual fragmented loader27740 bytes, identical TX/baud normal path only.
- [UART probe](N12_UART_PROBE.md): root/exclusive/termios read-only, no baud change/write.
- [Update guards](N12_UPDATE_GUARDS.md): deadlines30/5/3s, su destruction not proven root cleanup, no auto resume.
### Boundary
Android directory original 51 documents now reviewed in two batches (20+31). No firmware change. Full cross-repository review remains incomplete; other directories and repositories still need inventory reconciliation.


---

## 18.9. docs/research/can/MASTER_REVIEW_BK_REFERENCE_UK.md

Джерело blob: `e3e57c87d1b0d06b24187dc24c80fb23b9de7d81`

## Mazda BK — завершення ревізії основних CAN довідників
- [Dropbox XLSX](DROPBOX_MAZDA3_XLSX.md): 23 IDs, 023/201/265/285/28F/290/291/295/2A0/400/401/420/433/460/4F0/501/50C/511/581/583/58C/591/593. Source periods not target measurement. 50C300ms source vs ~620ms actual SS; 29185 vs87; 292 absent sheet but observed. D4 bit80 not proven DIS enable. 420 D1 0.2m source only, D2 fuel scale unknown. 433 temperature raw/4+4 disputed. 581..593 attribution unknown. Synthetic TXL not measurements. No new transmission.
- [Speed RPM](RAISE_SPEED_RPM.md): 15 stock dispatch entries, no201, 7FF later confirmed no-op. 400 local masks3F/3F/07 vs UART40 D4 mask1F; average speed D1 plus D0 bit0, not instantaneous. UART FC0B40 checksum excludes FC, mode1 2E complement. No confirmed stock16 output.
- [BK reference](MAZDA3_BK_2007_CAN_REFERENCE.md): MS19 source IDs, HS distinct. 201 BE RPM D0..1 speed D4..5 /100 pedal D6/2; 8000 unavailable candidate. 26520/40 indicators,28520 ignition/40 key,400 trip,420 D0-40 coolant, D2 delta modulo256 fuel scale disputed. 433 doors side conflicts resolved only where later owner observations exist; D3 masks01 handbrake02 reverse40 high beam candidates. Ambient C2=((D5&3)*64+(D6>>2)+40)&255, C2-100 candidate not calibrated. 2A0 BCD setpoint plus half-degree candidate. HS430 D0*.5% AiM only, 4B0 wheel speeds /100-100,4DA steering (BE-32768)/10, 250 load/timing/TPS/IAT, 205 brake/torque, 20F pressure/speed, 090 yaw/accel; variant caveats. AiM XML39 channels includes7E8 diagnostics, converted DBC invalid DLC9 and endian/multiplex discrepancies; not import-ready. OBD PID0C RPM /4 differs passive201. No target complete DBC.
- [Research index](../README.md): historical archive pinned8794b5e; links not current qualification, generated listings not semantic closure.
Four documents reviewed, some previously partially read. No firmware changes. Original CAN directory review complete against prior inventory; global audit remains incomplete. Scope excludes tools/launcher and unrelated modules.

---

## 18.10. docs/research/can/MASTER_REVIEW_CAN_HANDLERS_UK.md

Джерело blob: `8dc361b79f55b7aa9a9805c4abf6563f2d3c4c5f`

## Ревізія штатних CAN-обробників Raise
7 документів прочитано повністю.
- [086/39E/3F3/482](RAISE_CAN_086_39E_3F3_482.md): 086 raw=((D3<<12)+(D4<<4)+(D5>>4))&FFFF; model!=1 converted=(1E40-10*raw)&FFFF, model1 masks D3&7, updates only raw>2000 then subtract2000; UART29 LE on change, units unverified. 39E D2 bit7 fallback status until433 latch; 3F3 buffer [D4,D3,8+(D6>>4),8+(D6&15),D2,D0&1], EQ31 candidate only. 482 updates settings41 b0 bits3/4 from D1 bits4..5 values2/3, bit2 from D1&0C==8, bits0..1 from ((D1&3)<<1)+(D2>>7) minus1 if1..4; b1 bit7 from D1&C0==80.
- [2A0/79D](RAISE_CAN_2A0_79D.md): early partial BCD recovery, two buffers not independent cabin sensor; later N12_CLIMATE_SOURCE supersedes incomplete formula. 79D status flags, later service97 report resolves GPIO candidate.
- [433/43E/445](RAISE_CAN_433_43E_445.md): 433 high nibble UART40, latch, D3 bit1 status. 43E D4 bits4/5/2/3 -> output7/6/5/4; D4 bit0 OR D5 bit7 ->3; D4 bit1 ->2. 445 UART33=[0,0,f((D1>>5)&3),f((D0>>3)&7),f((D0>>3)&7),f(D0&3)], UART32=[0,0,f((D2>>4)&3),f((D1>>2)&7),f((D1>>2)&7),f(((D1&1)<<1)+(D2>>7))], f(0)=FF otherwise x-1. Duplicated middle channels retained, physical calibration absent.
- [433 dependency](RAISE_CAN_433_FIELD_DEPENDENCY.md): x=(D5&3)*64,y=D6>>2,A=(x+y+40)&255,B=(x+2*y-40)&255. z=(A-40)&255, B=(z+(z&63)-40)&255. 65536 combinations,256 A,128 B, zero conflicting B for A. Not independent cabin sensor.
- [433 trace](RAISE_CAN_433_NUMERIC_TRACE.md): early literal/offset searches no verified reader, incomplete alias analysis; later ambient renderer documents C2 reader. Display text buffer replaces zeros with spaces; not new sensor.
- [470/clock](RAISE_CAN_470_CLOCK.md): (D6>>1)&3 maps0/1/2/3 to00/30/31/08, UART12 change-triggered, voice/BT, not MODE/PREV/NEXT. Early RCC partial evidence superseded by later verified timing.
- [48B settings](RAISE_CAN_48B_SETTINGS.md): UART41 ten-byte staging; D1 high3 -> b0 bits5..7 mapping0:5,1:0,2:1,3:2,4:3,5:4; D1 bits1..3 -> b3 bits4..5 mapping1:1,2:0,3:2,4:3; D1 bit0+D2 bit7 -> b3 bits6..7 mapping1:1,2:2; D2 bits4..6 -> b4 bits5..7 values1..5 minus1; D2 bits2..3 -> b2 bit7 if2; D2 low2 -> b5 bit7 if2; D3 high3 -> b4 bits2..4 values1..5 minus1; D3 bits3..4 -> b7 bit0 1:0,2:1 otherwise retain; D4 bits4..6 -> b7 bits4..6 values1..5 minus1; D4 bits2..3 -> b7 bit7 if2; D5 bits3..5 -> b8 bits6..7 values1..4 minus1. Unmapped fields cleared except retained flag. Physical setting names unknown.
### Boundary
Static historical findings, no new hardware tests or firmware changes. Full cross-repository review incomplete.


---

## 18.11. docs/research/can/MASTER_REVIEW_CAN_TRANSPORT_UK.md

Джерело blob: `9790767d02a0fb77eee9ece1084022f3d82abdcb`

## Ревізія CAN RX/TX та публічних логів
6 документів прочитано повністю.
- [Filter timing](RAISE_CAN_FILTER_TIMING.md): boot selector125, CAN_BTR write2040; nominal selectors500/250/125/100/83/33; early candidate zero ID/mask bank0 FIFO0 32bit enabled, accepts IDE/RTR too; runtime filter and physical rate not measured. Later clock audit supersedes partial timing.
- [RX driver](RAISE_CAN_RX_DRIVER.md): bxCAN mailbox reader and separate 15-entry software dispatcher, standard/extended ID selection, zero ID+handler sentinel, unmatched IDs not forwarded by this routine.
- [RX pipeline](RAISE_CAN_RX_PIPELINE.md): 20-byte record stdID+0 extID+4 IDE+8 RTR+9 DLC+10 data+11 FMI+19. IRQ FIFO0 producer, queue20000810, foreground consumer560 zero fills beyond DLC, dispatch52C, one record per call. No raw UART forwarding. RX FMI not padding.
- [TX driver](RAISE_CAN_TX_DRIVER.md): custom20-byte TX record DLC+8 IDE+9 RTR+10 data+11, conversion246C, queue2000081C, hardware mailbox2324 writes TIR/TDTR/TDLR/TDHR and TXRQ, finite status polling. Stock selector290/291/292/28F at2/4/6/8. Static path not physical delivery or BC response.
- [Full public capture](RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md): 2005 BK manual hatchback, SHA256 3a6f10964c2c6b4917e55f68ebae2179921946ea6669605f7d960b635ddee448, runs47582930640/47583105862, 43438 lines=43311 frames+85 nonframe+42 blank. HS29019 MS14292. MS counts:023/1=544,201/8=1086,265/2=2186,285/3=1087,400/8=1085,401/1=3535,420/8=1086,433/8=1084,460/8=1087,4F3/8=108,4F4/8=108,4FA/3=108,501/3=593,511/3=595. Only201/265/420/433 vary. Seven sessions4441/1453/1331/1665/748/3469/1185, first two unlabeled. RPM raw636..1946, second word15124..19804, speed zero, pedal raw0..57. 265 mask20 and433 mask80 vary; no lighting mapping. 420 coolant raw136..141, D1=9E, D2 cyclic counter:920 zero/158 one/1 two deltas, one wrap. 400 constant0122FFFE0079FFFE. 430 HS only334 frames. No timestamps/loss accounting or exact target calibration.
- [Public evidence](RAISE_BK_PUBLIC_CAPTURE_EVIDENCE.md): earlier selected windows superseded for census by full audit. Independent 2006 StarLine source supports BE RPM, speed/100, 265 20/40/60, 400 avg/10 and range raw; TEMP_OIL label conflicts OEM coolant, 433 D7 temperature formula unverified. 295 DLC7 and2A0 DLC4 absent in 2005 capture, not proof absent on target. Madox torque offset tentative conflicts baseline4000. BL distance/cabin hypotheses not BK validation.
### Boundary
No new physical tests, firmware changes or CAN transmissions. Historical evidence only. Full cross-repository review incomplete.

